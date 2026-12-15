import {world,saveFile,identity,sha} from './storage.js'
import {restore} from './disk.js'

const prefix=4096
const hardware='remaple/1:x86_64:q35:2047:bochs_vga:e1000:ahci0'
const binaries=['libv86.js','v86.wasm','v86-e1000.js','v86-bochs-vga.js','bios/seabios.bin','bios/vgabios.bin']
let version
export function runtimeVersion(){
    return version??=(async()=>{
        const list=[]
        for(const name of binaries){
            for(let attempt=0;;attempt++){
                try{
                    const response=await fetch(new URL('../'+name,import.meta.url))
                    if(!response.ok)throw Error('HTTP '+response.status)
                    list.push(await sha(await response.arrayBuffer()))
                    break
                }catch(e){
                    if(attempt===2)throw Error('Unavailable VM component '+name+' ('+e.message+')')
                    await new Promise(resolve=>setTimeout(resolve,500<<attempt))
                }
            }
        }
        return sha(new TextEncoder().encode([hardware,...list].join('|')))
    })().catch(e=>{version=null;throw e})
}
async function getFile(dir,name){
    try{return await (await dir.getFileHandle(name)).getFile()}
    catch(e){if(e.name!=='NotFoundError')throw e;return null}
}
export async function discardState(dir){
    for(const key of ['resume.json','state.bin']){
        try{await dir.removeEntry(key)}catch(e){if(e.name!=='NotFoundError')throw e}
    }
}

export function compatible(meta,baseId,runtime){
    return meta?.version===1 && meta.baseId===baseId && meta.runtime===runtime &&
        Number.isSafeInteger(meta.overlaySize)&&meta.overlaySize>=128 &&
        Number.isSafeInteger(meta.size)&&meta.size>0 &&
        /^[0-9a-f]{64}$/.test(meta.overlayHash)&&/^[0-9a-f]{64}$/.test(meta.stateHash)
}
async function checkPair(meta,overlay,state){
    if(state?.size!==meta.size||overlay?.size!==meta.overlaySize||
       await identity(overlay)!==meta.overlayHash||await identity(state)!==meta.stateHash)
        throw Error('Snapshot or overlay changed')
}

// Consume the commit marker before opening a writable world. A browser kill
// after this point can only cold-boot the latest journal on the next run.
export async function resume(baseId,seed,log){
    const dir=await world()
    const overlay=await getFile(dir,'overlay')
    const marker=await getFile(dir,'resume.json')
    if(marker){
        const record=await marker.text()
        await dir.removeEntry('resume.json')
        try{
            const meta=JSON.parse(record)
            if(!compatible(meta,baseId,await runtimeVersion()))throw Error('Snapshot version mismatch')
            const state=await getFile(dir,'state.bin')
            await checkPair(meta,overlay,state)
            log('Local snapshot verified')
            return state
        }catch(e){log('Cold boot: '+e.message)}
    }
    if(overlay||!seed)return null
    try{
        const bytes=await seed.slice(0,prefix).text()
        const meta=JSON.parse(bytes.trim())
        if(!meta.seed||!compatible(meta,baseId,await runtimeVersion()))throw Error('Seed version mismatch')
        const end=prefix+meta.overlaySize
        const saved=seed.slice(prefix,end),state=seed.slice(end)
        await checkPair(meta,saved,state)
        await restore(saved)
        log('Public snapshot verified')
        return state
    }catch(e){log('Ignoring unusable seed: '+e.message);return null}
}

// The VM is paused. v64 writes compressed records to OPFS without making a
// second multi-gigabyte heap allocation. Commit metadata last.
export async function capture(vm,disk,seed){
    const dir=await world()
    const handle=await dir.getFileHandle('state.bin',{create:true})
    const output=await handle.createWritable()
    try{
        await vm.save_state_stream(chunk=>output.write(chunk))
        await output.close()
    }catch(e){await output.abort().catch(()=>{});throw e}
    disk.flush()
    const state=await handle.getFile()
    const [,baseId,overlaySize]=disk.get_state()
    const meta={version:1,baseId,runtime:await runtimeVersion(),seed,
        overlaySize,overlayHash:await identity(await getFile(dir,'overlay')),
        size:state.size,stateHash:await identity(state)}
    await saveFile(await dir.getFileHandle('resume.json',{create:true}),JSON.stringify(meta))
    return meta
}

// Only the local builder can produce this marker. Player snapshots remain
// private. The seed is independent of the game client and contains no WZ.
export async function exportSeed(){
    const dir=await world()
    const meta=JSON.parse(await (await getFile(dir,'resume.json')).text())
    if(!meta.seed||!compatible(meta,meta.baseId,await runtimeVersion()))throw Error('No verified admin seed')
    const overlay=await getFile(dir,'overlay'),state=await getFile(dir,'state.bin')
    await checkPair(meta,overlay,state)
    return new Blob([JSON.stringify(meta).padEnd(prefix,' '),overlay,state],{type:'application/octet-stream'})
}
