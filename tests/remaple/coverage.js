// Run in isolated Chrome. Test the production compute pipeline across tile
// boundaries with contrasting pixels that expose holes and double coverage.
export async function coverage(){
    const {tileRenderer,checkTiles}=await import('/remaple/client/tiles.mjs')
    const device=await (await navigator.gpu.requestAdapter()).requestDevice()
    try{
        const draw=await tileRenderer(device)
        await checkTiles(draw)
        const tris=960000,bins=tris+256,bn=(1901+3800)*4,atlas=bins+bn
        const heap=new SharedArrayBuffer(atlas+4)
        const pixels=new Uint16Array(heap,0,480000)
        const offsets=new Uint32Array(heap,bins,bn/4)
        for(let i=0;i<=1900;i++)offsets[i]=1901+2*i
        for(let i=1901;i<offsets.length;i++)offsets[i]=(i-1901)%2
        new Uint8Array(heap,atlas,4).set([255,0,0,128])
        for(const delta of [.01,.1,.33,.4999,.75]){
            const a=[-delta,-delta],b=[800+delta,-delta],c=[800+delta,800+delta],d=[-delta,800+delta]
            for(const pair of [[[a,b,c],[a,c,d]],[[a,b,d],[b,c,d]]]){
                pixels.fill(31)
                pair.forEach((points,i)=>{
                    const floats=new Float32Array(heap,tris+128*i,24)
                    points.forEach(([x,y],j)=>floats.set([x,y,.5,.5],j*4))
                    floats.fill(1,12)
                    new Uint32Array(heap,tris+128*i+96,8).set([0,0,799,599,0,1,1,i])
                })
                await draw({heap,dest:0,tris,tn:256,bins,bn,atlas,an:4,offset:0})
                const bad=pixels.findIndex(x=>x!==((16<<11)|15))
                if(bad!==-1)throw Error('Coverage error at pixel '+bad+' offset '+delta)
            }
        }
        return '10 fractional quads passed'
    }finally{device.destroy()}
}
