// Runs beside the emulated NIC. No waits on the VM or UI threads.
export const ports = [8484,7575,7576,7577]
export function greeting(adapter,port,timeout=15000){
    return new Promise((resolve,reject)=>{
        if(!ports.includes(port)) throw Error('Unknown port')
        const c=adapter.connect(port), hello=new Uint8Array(16)
        let used=0,done=false
        const timer=setTimeout(()=>finish('timeout'),timeout)
        function finish(reason){
            if(done)return
            done=true
            clearTimeout(timer)
            c.close()
            if(reason)reject(Error(port+' '+reason))
            else resolve(port)
        }
        c.on('close',()=>finish('reset'))
        c.on('shutdown',()=>finish('EOF'))
        c.on('data',chunk=>{
            const n=Math.min(chunk.length,16-used)
            hello.set(chunk.subarray(0,n),used)
            used+=n
            if(used===16)finish(hello[0]===14&&!hello[1]&&hello[2]===83&&!hello[3]?null:'invalid greeting')
        })
    })
}

const limit=262144
function open(adapter,port,log,status){
    const c=adapter.connect(port)
    const s={c,queue:[],size:0,connected:false,eof:false,failed:false}
    const started=performance.now()
    let received=0,sent=null,timer
    // The broker is the sole status writer. Publish after updating the queue.
    s.poll=()=>s.size?1+s.size:s.failed?-10054:s.eof?-1:Number(s.connected)
    s.writable=()=>s.failed?-10054:Number(s.connected&&c.send_buffer.length<limit)
    s.publish=()=>{
        if(!status)return
        Atomics.store(status,1,s.timeout?-10060:s.writable())
        Atomics.store(status,0,s.timeout?-10060:s.poll())
    }
    s.close=()=>{clearTimeout(timer);c.close()}
    c.on('credit',s.publish)
    // First login can take tens of seconds during guest JVM warm-up.
    // Never apply this deadline to an idle logged-in session.
    s.expired=()=>{
        if(sent!==null&&!s.failed&&!s.eof&&performance.now()-sent>=90000){
            s.timeout=true
            s.failed=true
            log(port+' timeout waiting for first response')
            s.close()
            s.publish()
        }
        return s.timeout
    }
    c.on('connect',()=>{s.connected=true;s.publish()})
    c.on('shutdown',()=>{s.eof=true;clearTimeout(timer);s.publish()})
    c.on('close',()=>{s.failed=true;clearTimeout(timer);s.publish()})
    c.on('data',chunk=>{
        if(!chunk.length)return
        if(s.size+chunk.length>8*1024*1024){s.failed=true;s.close();s.publish();return}
        s.queue.push(chunk.slice())
        s.size+=chunk.length
        if(received<16 && received+chunk.length>=16)log(port+' greeting '+Math.round(performance.now()-started)+' ms')
        if(sent!==null){log(port+' first response '+Math.round(performance.now()-sent)+' ms');sent=null}
        clearTimeout(timer)
        received+=chunk.length
        s.publish()
    })
    s.send=bytes=>{
        if(!s.connected||s.failed)return -10054
        const n=Math.min(bytes.length,Math.max(0,limit-c.send_buffer.length))
        if(n){
            if(!s.didSend){sent=performance.now();s.didSend=true;timer=setTimeout(s.expired,90001)}
            c.write(bytes.subarray(0,n))
        }
        return n
    }
    return s
}

function read(s,bytes,peek){
    if(!s.size)return s.failed?-10054:s.eof?0:-10035
    let n=0
    for(const part of s.queue){
        const count=Math.min(bytes.length-n,part.length)
        bytes.set(part.subarray(0,count),n)
        n+=count
        if(n===bytes.length)break
    }
    if(!peek){
        s.size-=n
        for(let left=n;left;){
            const head=s.queue[0]
            if(left<head.length){s.queue[0]=head.subarray(left);break}
            left-=head.length
            s.queue.shift()
        }
    }
    return n
}

export function broker(adapter,port,log=()=>{}){
    const streams=new Map()
    function handle({id,op,target,status},bytes){
        const s=streams.get(id)
        if(op==='open'){
            if(!ports.includes(target))return -10051
            if(s)return -10056
            streams.set(id,open(adapter,target,log,status))
            return 0
        }
        if(!s)return -10038
        if(op!=='close'&&s.expired())return -10060
        switch(op){
            case 'close': streams.delete(id);s.close();return 0
            case 'write': return s.writable()
            case 'poll': return s.poll()
            case 'send': return s.send(bytes)
            case 'recv': case 'peek': return read(s,bytes,op==='peek')
            default: return -10045
        }
    }
    port.onmessage=({data})=>{
        const state=new Int32Array(data.slot,0,2)
        let result=-10050
        try{result=handle(data,new Uint8Array(data.slot,8,data.length))}catch(e){log(String(e))}
        streams.get(data.id)?.publish()
        Atomics.store(state,1,result)
        Atomics.store(state,0,1)
        Atomics.notify(state,0)
    }
    return ()=>{
        port.close()
        for(const s of streams.values())s.close()
        streams.clear()
    }
}

// Called only by the ReMaple worker.
export function transport(port,metrics){
    const slot=new SharedArrayBuffer(65544),state=new Int32Array(slot,0,2),bytes=new Uint8Array(slot,8)
    const sockets=new Map()
    let dead=false
    return (op,id,ip,target,view)=>{
        if(dead)return -10050
        if(op==='open'&&!ports.includes(target))return -10051
        if(op==='open'&&typeof self!=='undefined'){
            const route=target===8484?'login':'channel/'+(target-7574)
            self.postMessage({log:'TCP endpoint local:'+target+' -> '+route})
        }
        let status=sockets.get(id)
        if(op==='open'){
            if(status)return -10056
            status=new Int32Array(new SharedArrayBuffer(8))
        }else if(!status)return -10038
        else if(op==='poll'||op==='write'||op==='recv'||op==='peek'){
            const ready=Atomics.load(status,op==='write'?1:0)
            if(metrics)Atomics.add(metrics,2,1)
            if(op==='poll'||op==='write')return ready
            if(ready<=1)return ready===-1?0:ready<0?ready:-10035
        }
        const length=Math.min(bytes.length,view.length)
        if(op==='send')bytes.set(view.subarray(0,length))
        const before=performance.now()
        Atomics.store(state,0,0)
        port.postMessage({op,id,target,slot,length,status:op==='open'?status:undefined})
        const waited=Atomics.wait(state,0,0,10000)
        if(metrics){
            Atomics.add(metrics,0,Math.round((performance.now()-before)*1000))
            Atomics.add(metrics,1,1)
        }
        if(waited==='timed-out'){
            dead=true
            port.close()
            return -10060
        }
        const result=Atomics.load(state,1)
        if(op==='open'&&result===0)sockets.set(id,status)
        if(op==='close')sockets.delete(id)
        if(result>0&&(op==='peek'||op==='recv'))view.set(bytes.subarray(0,result))
        return result
    }
}
