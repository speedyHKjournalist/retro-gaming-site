export async function directory(...names){
    let dir=await navigator.storage.getDirectory()
    for(const name of names)dir=await dir.getDirectoryHandle(name,{create:true})
    return dir
}
export const world=()=>directory('remaple','worlds','default')
export const lockName='remaple:world:default'
export function exclusive(task){
    return navigator.locks.request(lockName,{ifAvailable:true},lock=>{
        if(!lock)throw Error('Another tab is using this world.')
        return task()
    })
}
export async function saveFile(handle,blob){
    const out=await handle.createWritable()
    try{await out.write(blob);await out.close()}
    catch(e){await out.abort().catch(()=>{});throw e}
}
export async function sha(bytes){
    const digest=await crypto.subtle.digest('SHA-256',bytes)
    return Array.from(new Uint8Array(digest),v=>v.toString(16).padStart(2,'0')).join('')
}
export async function identity(file,progress=()=>{}){
    const hashes=[]
    for(let pos=0;pos<file.size;pos+=4<<20){
        const chunk=await file.slice(pos,pos+(4<<20)).arrayBuffer()
        hashes.push(await sha(chunk))
        progress(pos+chunk.byteLength,file.size)
    }
    return chunkId(hashes)
}
export const chunkId=hashes=>sha(new TextEncoder().encode(hashes.join('')))

// WZ files can be local customizations. Leave the shared v083 cache and
// its stamps alone. Missing base and Wasm files always invalidate their stamps.
export async function clearDownloads(){
    const root=await directory('remaple')
    for(const name of ['bases','assets']){
        try{await root.removeEntry(name,{recursive:true})}
        catch(e){if(e.name!=='NotFoundError')throw e}
    }
}
