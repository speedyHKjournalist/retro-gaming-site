// Exercise actual OPFS and the production decoder, only on an isolated test origin.
import {directory,world,saveFile,identity} from '/remaple/storage.js'

const check=(ok,message)=>{if(!ok)throw Error(message)}
async function load(){
    const w=new Worker('/remaple/loader.js',{type:'module'})
    try{
        return await new Promise((resolve,reject)=>{
            const downloaded=new Set()
            let confirmed=0,base,total=0
            w.onerror=e=>reject(Error(e.message))
            w.onmessage=({data})=>{
                if(data.error)reject(Error(data.error))
                if(data.baseId)base=data.baseId
                if(data.confirm){confirmed=data.confirm;w.postMessage({accept:true})}
                if(data.progress)try{
                    const {name,index,count}=data.progress
                    downloaded.add(name)
                    check(index===downloaded.size&&index<=count,'Invalid file number or retry')
                    total ||= count
                    check(count===total,'Download total changed')
                }catch(e){return reject(e)}
                if(data.compiled){
                    if(total!==downloaded.size)return reject(Error('Incorrect download total'))
                    resolve({base,confirmed,downloaded:[...downloaded]})
                }
            }
            w.postMessage({root:location.origin+'/remaple/local/'})
        })
    }finally{w.terminate()}
}
export async function run(){
    if(location.origin!=='http://127.0.0.1:8917')throw Error('Use the dedicated fault-test origin')
    const log=text=>document.getElementById('log').textContent+=text+'\n'
    for await(const name of (await world()).keys()){
        throw Error('Use a fresh test profile. Existing world file: '+name)
    }
    const first=await load()
    check(first.downloaded.length===20,'Expected disk, seed, Wasm and 17 WZ')
    log('Cold load after 503 and truncated frame: '+first.downloaded.length)
    const cache=await directory('v083')
    const handle=await cache.getFileHandle('Base.wz')
    await saveFile(handle,new Blob(['broken']))
    const next=await load()
    check(next.downloaded.join()==='Base.wz','Single file repair failed')
    log('Repaired Base.wz only')
    const hot=await load()
    check(!hot.confirmed&&!hot.downloaded.length,'Cache miss')
    log('Warm load without resource requests')
    const base=await directory('remaple','bases',first.base)
    const file=await (await base.getFileHandle('base.img')).getFile()
    check(await identity(file)===first.base,'Local and downloaded image IDs differ')
    log('Base identity verified')
    const save=await (await world()).getFileHandle('overlay',{create:true})
    check(!(await save.getFile()).size,'Expected a fresh profile')
    const workerCode=`
        import {openDisk,restore} from '${location.origin}/remaple/disk.js'
        self.onmessage=async({data:{file,base,save}})=>{
            try{
                let disk=await openDisk(file,base)
                const before=disk.get_from_cache(512,512)
                const changed=before.slice()
                changed[7]^=1
                disk.set(512,changed,()=>{})
                disk.close()
                const backup=await (await save.getFile()).arrayBuffer()
                disk=await openDisk(file,base)
                disk.set(512,before,()=>{})
                disk.close()
                await restore(new Blob([backup]))
                disk=await openDisk(file,base)
                const result=disk.get_from_cache(512,512)[7]===changed[7]
                disk.close()
                postMessage({result})
            }catch(e){postMessage({error:String(e)})}
        }`
    const url=URL.createObjectURL(new Blob([workerCode],{type:'text/javascript'}))
    const w=new Worker(url,{type:'module'})
    try{
        await new Promise((resolve,reject)=>{
            w.onmessage=({data})=>data.result?resolve():reject(Error(data.error||'Restore failed'))
            w.onerror=e=>reject(Error(e.message))
            w.postMessage({file,base:first.base,save})
        })
        await (await world()).removeEntry('overlay')
    }finally{w.terminate();URL.revokeObjectURL(url)}
    log('OPFS replay and import passed')
}
