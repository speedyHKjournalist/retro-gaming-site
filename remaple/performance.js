// Page completion intervals and browser refresh callbacks are different clocks.
export function monitor(signal){
    if(new URLSearchParams(location.search).get('debug')!=='1')return {frame(){}}
    const metrics=new Int32Array(new SharedArrayBuffer(16))
    const output=document.getElementById('metrics')
    let start=0,last=0,refreshes=0,raf,intervals=[]
    function tick(){refreshes++;raf=requestAnimationFrame(tick)}
    function report(){
        if(!start)return
        const now=performance.now(),seconds=(now-start)/1000
        const n=intervals.length
        const fps=n/seconds
        const p95=intervals.sort((a,b)=>a-b)[Math.ceil(n*.95)-1]||0
        const wait=Atomics.exchange(metrics,0,0)/1000
        const calls=Atomics.exchange(metrics,1,0)
        const polls=Atomics.exchange(metrics,2,0)
        output.textContent=n?fps.toFixed(1)+' FPS · '+(1000/fps).toFixed(2)+' ms/frame · p95 '+p95.toFixed(2)+
            ' ms · network wait '+(wait/n).toFixed(2)+' ms/frame · rAF '+(refreshes/seconds).toFixed(0)+' Hz':'Waiting for frames…'
        output.hidden=false
        output.dispatchEvent(new CustomEvent('sample',{detail:{seconds,n,p95,wait,calls,polls,refreshes,max:intervals.at(-1)||0}}))
        start=now
        refreshes=0
        intervals=[]
    }
    const timer=setInterval(report,1000)
    signal.addEventListener('abort',()=>{
        clearInterval(timer)
        cancelAnimationFrame(raf)
        output.hidden=true
    },{once:true})
    return {metrics,frame(){
        const now=performance.now()
        if(last)intervals.push(now-last)
        else{start=now;raf=requestAnimationFrame(tick)}
        last=now
    }}
}
