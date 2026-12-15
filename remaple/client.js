export async function play(server,compiled,context,signal){
    const {run}=await import('./client/page.js')
    if(signal.aborted)return
    const {port1,port2}=new MessageChannel()
    server.postMessage({port:port1},[port1])
    const result=await run({compiled,port:port2,context,signal})
    if(result.error)throw Error(result.error)
    if(result.passes?.[0]?.exit)throw Error('Game exited with code '+result.passes[0].exit)
}
