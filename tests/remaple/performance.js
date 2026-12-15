// Observe an already running client. No input, gameplay or storage changes.
export async function measure(seconds=60){
    if(!Number.isInteger(seconds)||seconds<1||seconds>600)throw Error('Expected 1–600 seconds')
    const metrics=document.getElementById('metrics')
    if(metrics.hidden||document.hidden)throw Error('Start the game and keep its tab visible')
    const samples=[]
    await new Promise((resolve,reject)=>{
        const controller=new AbortController()
        const finish=error=>{
            controller.abort()
            clearTimeout(timeout)
            if(error)reject(error)
            else resolve()
        }
        const timeout=setTimeout(()=>finish(Error('No performance samples')),(seconds+6)*1000)
        let armed=false
        metrics.addEventListener('sample',({detail})=>{
            if(!armed){armed=true;return}
            samples.push(detail)
            if(samples.length===seconds)finish()
        },{signal:controller.signal})
        document.addEventListener('visibilitychange',()=>finish(Error('Visibility changed')),{signal:controller.signal})
    })
    const sum=key=>samples.reduce((total,s)=>total+s[key],0)
    const duration=sum('seconds'),frames=sum('n')
    const rates=samples.map(s=>s.n/s.seconds)
    return {duration,frames,fps:frames/duration,minFPS:Math.min(...rates),
        windowsAbove120:rates.filter(f=>f>120).length,refreshHz:sum('refreshes')/duration,
        networkMsPerFrame:sum('wait')/frames,maxMs:Math.max(...samples.map(s=>s.max)),samples}
}
