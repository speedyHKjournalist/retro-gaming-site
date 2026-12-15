import test from 'node:test'
import assert from 'node:assert/strict'
import {EventEmitter} from 'node:events'
import {Worker} from 'node:worker_threads'
import {broker,greeting} from '../../remaple/network.js'

function fixture(){
    const calls=[]
    const adapter={connect(port){
        const c=new EventEmitter()
        c.send_buffer={length:0}
        c.close=()=>c.closed=true
        c.write=data=>c.sent=data.slice()
        calls.push({port,c})
        return c
    }}
    const port={close(){}}
    const dispose=broker(adapter,port)
    const slot=new SharedArrayBuffer(65544)
    const state=new Int32Array(slot,0,2),bytes=new Uint8Array(slot,8)
    function request(op,length=0,target=8484){
        state.fill(0)
        port.onmessage({data:{id:1,op,length,target,slot}})
        assert.equal(state[0],1)
        return state[1]
    }
    return {calls,adapter,request,dispose,bytes}
}
test('complete segmented v083 greeting, bad version, timeout and allowlist',async()=>{
    const {calls,adapter}=fixture()
    const task=greeting(adapter,8484)
    const c=calls[0].c
    c.emit('data',Uint8Array.of(14,0,83))
    assert.ok(!c.closed)
    c.emit('data',new Uint8Array(13))
    assert.equal(await task,8484)
    assert.ok(c.closed)
    const bad=greeting(adapter,7576)
    calls[1].c.emit('data',new Uint8Array(16))
    await assert.rejects(bad,/invalid/)
    await assert.rejects(greeting(adapter,7577,5),/timeout/)
    await assert.rejects(greeting(adapter,3306),/Unknown/)
    assert.equal(calls.length,3)
})
test('peek, partial reads, half-close, send pressure, reconnect and reset',()=>{
    const {calls,request,dispose,bytes}=fixture()
    assert.equal(request('open',0,3306),-10051)
    assert.equal(request('open'),0)
    assert.equal(request('poll'),0)
    const c=calls[0].c
    c.emit('connect')
    assert.equal(request('poll'),1)
    assert.equal(request('recv',10),-10035)
    const data=Uint8Array.of(1,2)
    c.emit('data',data);data.fill(0)
    c.emit('data',Uint8Array.of(3,4))
    c.emit('shutdown')
    assert.equal(request('peek',3),3)
    assert.deepEqual([...bytes.slice(0,3)],[1,2,3])
    assert.equal(request('poll'),5)
    assert.equal(request('recv',3),3)
    assert.equal(request('recv',3),1)
    assert.equal(bytes[0],4)
    assert.equal(request('recv',3),0)
    c.send_buffer.length=262143
    assert.equal(request('send',4),1)
    c.send_buffer.length++
    assert.equal(request('write'),0)
    assert.equal(request('close'),0)
    assert.ok(c.closed)
    assert.equal(request('open',0,7575),0)
    calls[1].c.emit('close')
    assert.equal(request('poll'),-10054)
    dispose()
})
test('blocking client worker leaves broker free to progress',async()=>{
    const {adapter,calls}=fixture()
    const {port1,port2}=new MessageChannel()
    const close=broker(adapter,port1)
    const src=`import {workerData,parentPort} from 'node:worker_threads'
    import {transport} from '${new URL('../../remaple/network.js',import.meta.url)}'
    const send=transport(workerData), view=new Uint8Array(16)
    const results=['open','poll','close'].map(op=>send(op,1,'192.168.86.100',8484,view))
    parentPort.postMessage(results)`
    const worker=new Worker(new URL('data:text/javascript,'+encodeURIComponent(src)),{workerData:port2,transferList:[port2]})
    try{
        const results=await new Promise((resolve,reject)=>{worker.once('message',resolve);worker.once('error',reject)})
        assert.deepEqual(results,[0,0,0])
        assert.ok(calls[0].c.closed)
    }finally{close();await worker.terminate()}
})
test('silent login times out, slow login survives and reconnect clears deadline',t=>{
    let now=0
    t.mock.method(performance,'now',()=>now)
    const {request,calls,dispose}=fixture()
    function login(){
        assert.equal(request('open'),0)
        const {c}=calls.at(-1)
        c.emit('connect')
        c.emit('data',new Uint8Array(16))
        assert.equal(request('recv',16),16)
        assert.equal(request('send',8),8)
        return c
    }
    const silent=login()
    now+=89999
    assert.equal(request('recv',8),-10035)
    now++
    assert.equal(request('poll'),-10060)
    assert.ok(silent.closed)
    assert.equal(request('close'),0)
    const slow=login()
    now+=45000
    slow.emit('data',Uint8Array.of(1))
    now+=180000
    assert.equal(request('recv',1),1)
    assert.equal(request('poll'),1)
    dispose()
    assert.ok(slow.closed)
})

test('shared status handles empty reads and polling without RPC across the NIC bridge',async()=>{
    const {remoteNIC,attachNIC}=await import('../../remaple/nic.js')
    const {adapter,calls}=fixture()
    const control=new MessageChannel(),client=new MessageChannel()
    const dispose=attachNIC(adapter,control.port1,()=>{},assert.fail)
    const close=broker(remoteNIC(control.port2),client.port1)
    const src=`import {workerData,parentPort} from 'node:worker_threads'
    import {transport} from '${new URL('../../remaple/network.js',import.meta.url)}'
    const stats=new Int32Array(new SharedArrayBuffer(16))
    const rpc=transport(workerData,stats),view=new Uint8Array(4)
    const call=op=>rpc(op,1,'192.168.86.100',8484,view)
    call('open')
    for(let i=0;i<1000;i++){
        if(call('poll')!==0||call('write')!==0||call('recv')!==-10035)throw Error('initial state')
    }
    parentPort.postMessage([...stats])
    const until=performance.now()+3000
    while(call('poll')!==5&&performance.now()<until){}
    const result=[call('peek'),call('recv'),...view,call('write'),call('send'),call('close')]
    parentPort.postMessage(result)`
    const worker=new Worker(new URL('data:text/javascript,'+encodeURIComponent(src)),{workerData:client.port2,transferList:[client.port2]})
    try{
        await new Promise((resolve,reject)=>{
            worker.on('error',reject)
            worker.on('message',async msg=>{
                try{
                    if(msg.length===4){
                        assert.equal(msg[1],1)
                        assert.equal(msg[2],3000)
                        for(let i=0;!calls.length&&i<100;i++)await new Promise(r=>setTimeout(r,2))
                        calls[0].c.emit('connect')
                        calls[0].c.emit('data',Uint8Array.of(1,2,3,4))
                    }else{
                        assert.deepEqual(msg,[4,4,1,2,3,4,1,4,0])
                        resolve()
                    }
                }catch(e){reject(e)}
            })
        })
        for(let i=0;!calls[0].c.closed&&i<100;i++)await new Promise(r=>setTimeout(r,2))
        assert.deepEqual([...calls[0].c.sent],[1,2,3,4])
        assert.ok(calls[0].c.closed)
    }finally{close();dispose();control.port2.close();await worker.terminate()}
})
