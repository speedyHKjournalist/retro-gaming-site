import {savedBase} from './disk.js'
import {directory,identity,chunkId,sha,saveFile} from './storage.js'
import {checkWz,prepare} from './client/resources.mjs'
import decoder from './client/zstd.mjs'

const report=(name,done,total,packed,index,count)=>postMessage({progress:{name,done,total,packed,index,count}})
const block=4<<20
const client=name=>new URL('./client/'+name,import.meta.url)
async function response(url,options={}){
    const r=await fetch(url,{signal:AbortSignal.timeout(900000),...options})
    if(!r.ok)throw Error(url+' HTTP '+r.status)
    return r
}
function validate(meta,path){
    if(meta?.path!==path||!Number.isSafeInteger(meta.bytes)||meta.bytes<1||meta.bytes>4*1024**3||
       !/^[a-f0-9]{64}$/.test(meta.sha256)||meta.chunks.length!==Math.ceil(meta.bytes/block))
        throw Error('Invalid manifest: '+path)
    let packed=0
    for(const [i,[count,raw,hash]] of meta.chunks.entries()){
        if(!Number.isInteger(count)||count<1||count>block+65536||raw!==Math.min(block,meta.bytes-i*block)||
           !/^[a-f0-9]{64}$/.test(hash))throw Error('Invalid chunk: '+path)
        packed+=count
    }
    if(packed!==meta.packed)throw Error('Invalid size: '+path)
}
async function remote(root){
    const manifest=await (await response(new URL('manifest.json?release=s116',root),{cache:'no-cache'})).json()
    const build=await (await response(client('build.json'))).json()
    const {image,wasm,glue,wz}=manifest
    if(manifest.version!==1||wasm.sha256!==build.wasm||glue.sha256!==build.glue)
        throw Error('Client release mismatch')
    validate(image,'server/v1/alpine-x86-64-Cosmic.img.zst')
    validate(wasm,'client/v1/v083-startup.wasm.zst')
    if(await chunkId(wasm.chunks.map(c=>c[2]))!==build.wasmFrames)
        throw Error('Wasm frame manifest mismatch')
    validate(glue,'client/v1/v083-startup.js')
    const names=Object.keys((await (await response(client('index.json'))).json()).files).filter(n=>n.endsWith('.wz'))
    if(names.length!==17||Object.keys(wz).length!==17)throw Error('Expected 17 WZ')
    for(const name of names)validate(wz[name],'wz/v083/'+name+'.zst')
    // JS executes only from the matched same-origin deployment.
    if(await sha(await (await response(client('v083-startup.js'))).arrayBuffer())!==build.glue)
        throw Error('Local JS mismatch')
    const saved=await savedBase()
    const baseId=await chunkId(image.chunks.map(c=>c[2]))
    if(saved&&saved!==baseId)throw Error('This world needs its original base image. Open developer mode with ?debug=1 to select it.')
    const base=await directory('remaple','bases',baseId)
    const assets=await directory('remaple','assets',build.wasm)
    const cache=await directory('v083')
    const markers=await directory('remaple','staging')
    const jobs=[]
    for(const [dir,name,meta] of [[base,'base.img',image],[assets,'game.wasm',wasm],...names.map(n=>[cache,n,wz[n]])]){
        const handle=await dir.getFileHandle(name,{create:true})
        const file=await handle.getFile()
        const marker=await markers.getFileHandle(name+'.json',{create:true})
        const stamp=await (await marker.getFile()).text()
        const hit=file.size===meta.bytes&&stamp===meta.sha256+':'+file.lastModified
        jobs.push({name,meta,marker,handle,hit})
    }
    let seedJob
    if(!saved&&manifest.seed){
        validate(manifest.seed,'server/v1/state.bin.zst')
        const handle=await base.getFileHandle('state.bin',{create:true})
        const marker=await base.getFileHandle('state.json',{create:true})
        const file=await handle.getFile()
        const hit=file.size===manifest.seed.bytes&&(await (await marker.getFile()).text())===manifest.seed.sha256+':'+file.lastModified
        seedJob={name:'state.bin',meta:manifest.seed,handle,marker,hit}
    }
    const missing=[...jobs,seedJob].filter(j=>j&&!j.hit)
    const {quota,usage}=await navigator.storage.estimate()
    const needed=missing.reduce((sum,j)=>sum+j.meta.bytes,0)
    if(needed>quota-usage)throw Error('Not enough free browser storage')
    if(needed){
        postMessage({confirm:missing.reduce((sum,j)=>sum+j.meta.packed,0),needed})
        await new Promise((resolve,reject)=>{self.onmessage=e=>e.data.accept?resolve():reject(Error('Cancelled'))})
    }
    const z=needed?await decoder():null
    const src=z?z._malloc(block+65536):0,dst=z?z._malloc(block):0
    let index=0
    async function download({name,meta,handle,marker,hit}){
        if(hit)return handle.getFile()
        index++
        report(name,0,meta.bytes,0,index,missing.length)
        for(let attempt=0;;attempt++){
            const writer=await handle.createWritable()
            try{
                // R2 may still serve the previous object for a reused path.
                const url=new URL(meta.path,root)
                if(url.origin!==location.origin)url.searchParams.set('v',meta.sha256)
                const res=await response(url,{cache:'no-store'})
                const reader=res.body.getReader()
                let pending=new Uint8Array(),offset=0,done=0,packed=0
                try{
                    for(const [length,raw,hash] of meta.chunks){
                        let filled=0
                        while(filled<length){
                            if(offset===pending.length){
                                const part=await reader.read()
                                if(part.done)throw Error('Truncated download')
                                pending=part.value;offset=0
                            }
                            const count=Math.min(length-filled,pending.length-offset)
                            z.HEAPU8.set(pending.subarray(offset,offset+count),src+filled)
                            offset+=count;filled+=count
                        }
                        if(z._ZSTD_decompress(dst,raw,src,length)!==raw)throw Error('Zstd decode failed')
                        const data=z.HEAPU8.slice(dst,dst+raw)
                        if(await sha(data)!==hash)throw Error('SHA-256 mismatch')
                        await writer.write(data)
                        done+=raw;packed+=length
                        report(name,done,meta.bytes,packed,index,missing.length)
                    }
                    if(offset!==pending.length||!(await reader.read()).done)throw Error('Excess download data')
                }finally{await reader.cancel().catch(()=>{})}
                await writer.close()
                const file=await handle.getFile()
                if(name.endsWith('.wz'))await checkWz(name,file)
                await saveFile(marker,meta.sha256+':'+file.lastModified)
                return file
            }catch(e){
                await writer.abort().catch(()=>{})
                if(attempt>=2)throw Error(name+': '+e.message)
                await new Promise(r=>setTimeout(r,1000<<attempt))
            }
        }
    }
    const disk=await download(jobs.shift())
    let seed
    if(seedJob){
        try{seed=await download(seedJob)}
        catch(e){postMessage({notice:'Snapshot unavailable. Booting disk. '+e.message})}
    }
    postMessage({image:disk,baseId,seed})
    const wasmFile=await download(jobs.shift())
    const compiled=WebAssembly.compileStreaming(new Response(wasmFile,{headers:{'Content-Type':'application/wasm'}}))
    compiled.catch(()=>{})
    // One decoder workspace bounds peak memory even for the largest map.
    for(const job of jobs)await download(job)
    await prepare({files:[]})
    return compiled
}

self.onmessage=async({data})=>{
    try{
        if(data.restore){
            await (await import('./disk.js')).restore(data.restore)
            return postMessage({restored:true})
        }
        if(data.root)return postMessage({compiled:await remote(new URL(data.root))})
        const {image,files,serverOnly}=data
        const baseId=await identity(image,(done,total)=>report('Image',done,total))
        postMessage({image,baseId,seed:data.seed})
        if(!serverOnly){
            const [compiled]=await Promise.all([WebAssembly.compileStreaming(response(client('v083-startup.wasm'))),prepare({files})])
            postMessage({compiled})
        }
    }catch(e){postMessage({error:e.message})}
}
