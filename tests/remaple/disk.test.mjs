import test from 'node:test'
import assert from 'node:assert/strict'
import {openDisk,restore,savedBase} from '../../remaple/disk.js'
import {exclusive} from '../../remaple/storage.js'

const files=new Map()
let quota=Infinity
class Handle {
    bytes=new Uint8Array()
    async getFile(){return new Blob([this.bytes])}
    async createWritable(){
        let temp
        return {
            write:async blob=>{temp=new Uint8Array(await new Blob([blob]).arrayBuffer())},
            close:()=>{this.bytes=temp}, abort:async()=>{}
        }
    }
    async createSyncAccessHandle(){
        return {
            truncate:n=>{this.bytes=this.bytes.slice(0,n)},
            read:(buf,{at})=>{
                const data=this.bytes.slice(at,at+buf.length)
                buf.set(data)
                return data.length
            },
            getSize:()=>this.bytes.length,
            write:(buf,{at})=>{
                if(at+buf.length>quota)throw Error('Quota exhausted')
                const next=new Uint8Array(at+buf.length)
                next.set(this.bytes);next.set(buf,at);this.bytes=next
                return buf.length
            },
            flush(){}, close(){}
        }
    }
}
const dir={
    getDirectoryHandle:()=>dir,
    getFileHandle:(name,{create=false}={})=>{
        if(!create&&!files.has(name))throw new DOMException(name,'NotFoundError')
        if(!files.has(name))files.set(name,new Handle())
        return files.get(name)
    },
    removeEntry:name=>files.delete(name)
}
Object.defineProperty(globalThis,'navigator',{value:{
    storage:{getDirectory:async()=>dir},locks:{request:(name,opts,cb)=>Promise.resolve().then(()=>cb(null))}
}})
globalThis.FileReaderSync=class{readAsArrayBuffer(bytes){return bytes.buffer}}
const original=new Uint8Array(4096).fill(5)
const image={size:original.length,slice:(a,b)=>original.slice(a,b)}
const base='1'.repeat(64)
const write=(disk,start,value)=>disk.set(start,new Uint8Array(1024).fill(value),()=>{})
function read(disk){
    let data
    disk.get(0,4096,result=>data=result)
    return Array.from({length:8},(_,i)=>data[512*i])
}
test('overlap, replay, torn tail, bad save, version guard, rollback and quota',async()=>{
    let disk=await openDisk(image,base)
    try{
        write(disk,512,7)
        write(disk,1024,8)
        assert.deepEqual(read(disk),[5,7,8,8,5,5,5,5])
        assert.ok(original.every(v=>v===5))
    }finally{disk.close()}
    const file=files.get('overlay')
    const backup=await file.getFile()
    const broken=new Uint8Array(await backup.arrayBuffer())
    broken[broken.length-1]^=1
    await assert.rejects(restore(new Blob([broken])),/checksum/)
    await assert.rejects(restore(backup.slice(0,-7)),/Incomplete/)
    await assert.rejects(openDisk(image,'2'.repeat(64)),/Different base/)
    file.bytes=file.bytes.slice(0,-4)
    disk=await openDisk(image,base)
    try{
        assert.deepEqual(read(disk),[5,7,7,5,5,5,5,5])
        quota=1
        assert.throws(()=>write(disk,1024,3),/Quota/)
        quota=Infinity
    }finally{disk.close()}
    await restore(backup)
    disk=await openDisk(image,base)
    try{assert.deepEqual(read(disk),[5,7,8,8,5,5,5,5])}finally{disk.close()}
    await assert.rejects(exclusive(()=>assert.fail()),/Another tab/)
})

test('public seed once, private resume once, then cold boot on crash, mismatch or corruption',async t=>{
    const {capture,exportSeed,resume}=await import('../../remaple/snapshot.js')
    t.mock.method(globalThis,'fetch',async()=>new Response('runtime'))
    const vm={save_state_stream:write=>write(new Blob(['vm state']))}
    const log=()=>{}
    files.clear()
    let disk=await openDisk(image,base)
    try{await capture(vm,disk,true)}finally{disk.close()}
    const seed=await exportSeed()
    files.clear()
    assert.equal(await resume('2'.repeat(64),seed,log),null)
    assert.equal(files.has('overlay'),false)
    assert.equal(await (await resume(base,seed,log)).text(),'vm state')
    assert.equal(await resume(base,seed,log),null)
    disk=await openDisk(image,base)
    try{
        write(disk,0,9)
        await capture(vm,disk,false)
        await assert.rejects(exportSeed(),/No verified/)
        assert.equal(await (await resume(base,seed,log)).text(),'vm state')
        assert.equal(await resume(base,seed,log),null)
        await capture(vm,disk,false)
        assert.equal(await resume('2'.repeat(64),seed,log),null)
        await capture(vm,disk,false)
        files.get('state.bin').bytes[0]^=1
        assert.equal(await resume(base,seed,log),null)
        await capture(vm,disk,false)
        write(disk,1024,7)
        assert.equal(await resume(base,seed,log),null)
        assert.deepEqual(read(disk),[9,9,7,7,5,5,5,5])
    }finally{disk.close()}
})

test('retry a failed BIOS download without changing runtime fingerprint',async t=>{
    const snapshots=await import('../../remaple/snapshot.js?retry-test')
    let requests=0
    t.mock.method(globalThis,'fetch',async url=>{
        if(url.pathname.endsWith('vgabios.bin')&&++requests===1)throw TypeError('Failed to fetch')
        return new Response('runtime')
    })
    assert.equal(await snapshots.runtimeVersion(),await (await import('../../remaple/snapshot.js')).runtimeVersion())
    assert.equal(requests,2)
})

test('failed snapshot does not commit a marker or discard the journal',async()=>{
    const {capture,resume}=await import('../../remaple/snapshot.js')
    files.clear()
    const disk=await openDisk(image,base)
    try{
        write(disk,512,4)
        const vm={async save_state_stream(write){
            await write(new Blob(['partial']))
            throw new DOMException('No space','QuotaExceededError')
        }}
        await assert.rejects(capture(vm,disk,false),{name:'QuotaExceededError'})
        assert.equal(files.has('resume.json'),false)
        assert.equal(await resume(base,null,()=>{}),null)
        assert.equal(read(disk)[1],4)
    }finally{disk.close()}
})

test('identify the base of an existing world before downloading',async()=>{
    files.clear()
    assert.equal(await savedBase(),null)
    const id='a'.repeat(64)
    const disk=await openDisk(image,id)
    disk.close()
    assert.equal(await savedBase(),id)
    files.get('overlay').bytes[0]=0
    await assert.rejects(savedBase(),/Invalid world header/)
})
