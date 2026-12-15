import {world,saveFile} from './storage.js'

// Append complete sector ranges. The index is rebuilt from committed records.
// Never write guest data to the supplied file or the downloaded base.
const headerSize=128, sector=512, magic=0x314c564f
const table=Uint32Array.from({length:256},(_,v)=>{
    for(let i=0;i<8;i++)v=v&1?(v>>>1)^0xedb88320:v>>>1
    return v
})
function checksum(bytes){
    let crc=-1
    for(let i=0;i<bytes.length;i++)crc=table[(crc^bytes[i])&255]^(crc>>>8)
    return ~crc>>>0
}
function header(baseId,size){
    const bytes=new Uint8Array(headerSize)
    bytes.set(new TextEncoder().encode('ReMaple-1 '+baseId+' '+size))
    return bytes
}
// An existing journal must stay on its exact base, even after a release.
export async function savedBase(){
    const dir=await world()
    let file
    try{file=await (await dir.getFileHandle('overlay')).getFile()}
    catch(e){if(e.name==='NotFoundError')return null;throw e}
    const text=await file.slice(0,headerSize).text()
    const match=/^ReMaple-1 ([a-f0-9]{64}) [0-9]+\0+$/.exec(text)
    if(text.length!==headerSize||!match)throw Error('Invalid world header. Export a backup before recovery.')
    return match[1]
}
function bounds(offset,len,size){
    if(!len||offset%sector||len%sector||offset<0||offset+len>size)throw Error('Invalid disk range')
}
function scan(file,expected,size,repair){
    const index=new Map(),end=file.getSize()
    const read=(buf,at)=>{
        if(file.read(buf,{at})!==buf.length)throw Error('Short overlay read')
    }
    const h=new Uint8Array(headerSize)
    read(h,0)
    if(!h.every((b,i)=>b===expected[i]))throw Error('Different base image or save version. Export the world before changing images.')
    let pos=headerSize
    const info=new Uint8Array(16),fields=new DataView(info.buffer)
    while(pos+16<=end){
        read(info,pos)
        const offset=fields.getUint32(4),len=fields.getUint32(8)
        if(fields.getUint32(0)!==magic||len>16<<20)throw Error('Invalid overlay record')
        bounds(offset,len,size)
        if(pos+16+len>end)break
        const data=new Uint8Array(len)
        read(data,pos+16)
        if(checksum(data)!==fields.getUint32(12))throw Error('Overlay checksum mismatch')
        for(let i=0;i<len;i+=sector)index.set(offset+i,pos+16+i)
        pos+=16+len
    }
    if(pos!==end){
        if(!repair)throw Error('Incomplete save file')
        file.truncate(pos)
        file.flush()
    }
    return index
}
export async function restore(blob){
    const h=new Uint8Array(await blob.slice(0,headerSize).arrayBuffer())
    const match=/^ReMaple-1 ([a-f0-9]{64}) (\d+)/.exec(new TextDecoder().decode(h))
    if(!match)throw Error('Invalid save')
    const dir=await world()
    const temp=await dir.getFileHandle('import.tmp',{create:true})
    try{
        await saveFile(temp,blob)
        const file=await temp.createSyncAccessHandle()
        try{scan(file,header(match[1],Number(match[2])),Number(match[2]),false)}
        finally{file.close()}
        await saveFile(await dir.getFileHandle('overlay',{create:true}),await temp.getFile())
    }finally{await dir.removeEntry('import.tmp')}
}
export async function openDisk(image,baseId){
    const dir=await world()
    const file=await (await dir.getFileHandle('overlay',{create:true})).createSyncAccessHandle()
    const reader=new FileReaderSync()
    const size=image.size,h=header(baseId,size)
    let dirty=false,index
    function write(bytes,at){
        if(file.write(bytes,{at})!==bytes.length)throw Error('Short overlay write. Check free storage.')
        dirty=true
    }
    function flush(){if(dirty){file.flush();dirty=false}}
    try{
        if(!file.getSize()){write(h,0);flush()}
        index=scan(file,h,size,true)
    }catch(e){file.close();throw e}
    const timer=setInterval(flush,2000)
    function get(start,len,callback){
        bounds(start,len,size)
        const out=new Uint8Array(reader.readAsArrayBuffer(image.slice(start,start+len)))
        if(out.length!==len)throw Error('Short base image read')
        for(let i=0;i<len;){
            const at=index.get(start+i)
            if(at===undefined){i+=sector;continue}
            let n=sector
            while(i+n<len&&index.get(start+i+n)===at+n)n+=sector
            if(file.read(out.subarray(i,i+n),{at})!==n)throw Error('Short overlay read')
            i+=n
        }
        callback(out)
    }
    return {
        get_state(){return ['world-1',baseId,file.getSize()]},
        set_state(state){
            if(JSON.stringify(state)!==JSON.stringify(this.get_state()))throw Error('Snapshot disk mismatch')
        },
        byteLength:size,load(){this.onload({})},get,get_and_cache:get,
        get_from_cache(start,len){let result;get(start,len,b=>result=b);return result},
        set(start,data,callback){
            bounds(start,data.length,size)
            const pos=file.getSize()
            const record=new Uint8Array(16+data.length),view=new DataView(record.buffer)
            view.setUint32(0,magic)
            view.setUint32(4,start)
            view.setUint32(8,data.length)
            view.setUint32(12,checksum(data))
            record.set(data,16)
            write(record,pos)
            for(let i=0;i<data.length;i+=sector)index.set(start+i,pos+16+i)
            callback()
        },
        flush,close(){clearInterval(timer);try{flush()}finally{file.close()}}
    }
}
