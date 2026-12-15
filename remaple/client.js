import {monitor} from './performance.js'
export async function play(server,compiled,context,signal,log){
    const {run}=await import('./client/page.js')
    if(signal.aborted)return
    const {port1,port2}=new MessageChannel()
    const {port1:control,port2:nic}=new MessageChannel()
    const sockets=new Worker(new URL('./socket-worker.js',import.meta.url),{type:'module'})
    server.postMessage({port:nic},[nic])
    sockets.postMessage({control,client:port1},[control,port1])
    sockets.onmessage=({data})=>log(data.line)
    const controller=new AbortController()
    let result
    try{
        const lifetime=AbortSignal.any([signal,controller.signal])
        const failed=new Promise((_,reject)=>{sockets.onerror=e=>reject(Error(e.message))})
        result=await Promise.race([failed,run({compiled,port:port2,context,signal:lifetime,...monitor(lifetime)})])
    }finally{controller.abort();sockets.terminate()}
    if(result.error)throw Error(result.error)
    if(result.passes?.[0]?.exit)throw Error('Game exited with code '+result.passes[0].exit)
}
