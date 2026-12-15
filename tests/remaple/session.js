// Manual Chrome acceptance helper. Use only on the dedicated loopback origin.
const pause=ms=>new Promise(resolve=>setTimeout(resolve,ms))
const el=id=>document.getElementById(id)
function check(ok,message){if(!ok)throw Error(message)}
async function until(predicate,seconds){
    const end=performance.now()+seconds*1000
    while(!predicate()){
        if(performance.now()>=end)throw Error('Timed out at '+el('phase').textContent)
        await pause(250)
    }
}

export async function run({retry=false,warm=false}={}){
    check(location.origin==='http://127.0.0.1:8917','Use the isolated test origin')
    const {world}=await import('/remaple/storage.js')
    const dir=await world()
    if(!warm){
        for await(const key of dir.keys())throw Error('Existing world file: '+key)
    }else await dir.getFileHandle('resume.json')
    const canvas=document.querySelector('canvas')
    const WorkerClass=window.Worker
    let starts=0,clients=0,peak=0
    const sample=async()=>{peak=Math.max(peak,(await navigator.storage.estimate()).usage)}
    const timer=setInterval(sample,500)
    const confirm=window.confirm
    let download
    const checkInput=active=>{
        const event=new KeyboardEvent('keydown',{key:'a',code:'KeyA',cancelable:true})
        canvas.dispatchEvent(event)
        check(event.defaultPrevented===active,'Unexpected input binding')
    }
    window.confirm=message=>{
        if(!message.startsWith('Download '))return false
        download=message
        return true
    }
    window.Worker=class extends WorkerClass{
        constructor(url,options){
            if(String(url).endsWith('/server.js'))starts++
            if(String(url).endsWith('/client/worker.js')&&++clients===1&&retry)
                throw Error('Injected client failure')
            super(url,options)
        }
    }
    const start=performance.now()
    const elapsed=()=>Math.round(performance.now()-start)
    try{
        checkInput(false)
        el('source').value='fixture'
        el('source').onchange()
        el('start').click()
        if(retry){
            await until(()=>!el('run').hidden,240)
            check(el('phase').textContent.includes('Injected client failure'),'Wrong failure')
            checkInput(false)
            el('run').click()
        }
        await until(()=>el('phase').textContent.startsWith('Local world online'),240)
        const firstFrameMs=elapsed()
        const log=el('log').textContent
        check(log.includes((warm?'Local':'Public')+' snapshot verified'),'Wrong snapshot')
        check([8484,7575,7576,7577].every(p=>log.includes('v083 handshake '+p)),'Missing greeting')
        check(starts===1&&clients===(retry?2:1),'Unexpected restart')
        check(!warm||!download,'Unexpected warm download')
        checkInput(true)
        return {download,firstFrameMs,starts,clients,peak,log}
    }finally{
        clearInterval(timer)
        window.Worker=WorkerClass
        window.confirm=confirm
    }
}

export async function stop(){
    check(location.origin==='http://127.0.0.1:8917','Use the isolated test origin')
    el('stop').click()
    await until(()=>!el('start').disabled,250)
    check(el('phase').textContent.startsWith('Snapshot saved'),'No snapshot')
    const event=new KeyboardEvent('keydown',{key:'a',code:'KeyA',cancelable:true})
    document.querySelector('canvas').dispatchEvent(event)
    check(!event.defaultPrevented,'Input remained bound')
    return el('phase').textContent
}
