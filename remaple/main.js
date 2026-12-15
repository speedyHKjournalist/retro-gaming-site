import {exclusive,world} from './storage.js'
import {play} from './client.js'
const $=id=>document.getElementById(id)
const phase=text=>{$('phase').textContent=text}
const mb=n=>(n/1048576).toFixed(1)+' MiB'
const localTest=['localhost','127.0.0.1'].includes(location.hostname)
const builder=localTest&&location.search==='?seed'
const debug=builder||new URLSearchParams(location.search).get('debug')==='1'
$('source').hidden=!debug
if(debug&&localTest)$('source').add(new Option('Local R2 rehearsal','fixture'))
$('source').onchange=()=>{
    $('local').hidden=!['local','server'].includes($('source').value)
    $('wz').hidden=$('source').value==='server'
    phase($('local').hidden?'Check the manifest before downloading.':'Choose an image to start your local server.')
}
function busy(value){
    for(const id of ['source','start','disk','seed','files','backup','restore','remove','clearCache','exportSeed'])$(id).disabled=value
}
const canvas=document.querySelector('canvas')
const display=$('display')
$('fullscreen').hidden=!document.fullscreenEnabled
$('fullscreen').onclick=async()=>{
    try{await display.requestFullscreen();canvas.focus()}
    catch(e){phase('Fullscreen unavailable. '+e.message)}
}
document.addEventListener('fullscreenchange',()=>canvas.focus())
function playCount(increment=0){
    try{
        const key='retro-gaming-site:play-counts:v1'
        const counts=JSON.parse(localStorage.getItem(key)||'{}')
        counts.maplestory=(Number(counts.maplestory)||0)+increment
        $('play_count').textContent=counts.maplestory
        if(increment)localStorage.setItem(key,JSON.stringify(counts))
    }catch{}
}
playCount()
const worker=()=>new Worker(new URL('./loader.js',import.meta.url),{type:'module'})
async function session(context){
    const start=performance.now(),mode=$('source').value
    const elapsed=()=>Math.round((performance.now()-start)/1000)+'s'
    const log=text=>{
        const box=$('log')
        box.textContent=(box.textContent+elapsed()+'  '+text+'\n').slice(-24000)
        box.scrollTop=box.scrollHeight
    }
    $('log').textContent=$('status').textContent=$('transfer').textContent=''
    $('progress').value=0
    const loader=worker(),server=new Worker(new URL('./server.js',import.meta.url))
    const controller=new AbortController()
    let counted=false
    canvas.addEventListener('playing',()=>{
        if(!counted){playCount(1);counted=true}
        $('fullscreen').disabled=false
        phase('Local world online · '+elapsed())
    },{signal:controller.signal})
    const {promise,resolve,reject}=Promise.withResolvers()
    let ready=false,booted=false,compiled,playing=false,stopping=false,timeout,vmStart
    async function launch(){
        if(!ready||!compiled||playing||stopping)return
        playing=true
        $('run').hidden=true
        phase('Starting ReMaple · '+elapsed())
        try{
            await play(server,compiled,context,controller.signal,log)
            if(!stopping)phase('Game closed. The server is still running.')
        }catch(e){if(!stopping){phase(e.message);log(e.message)}}
        finally{
            $('fullscreen').disabled=true
            if(document.fullscreenElement===display)document.exitFullscreen().catch(()=>{})
            server.postMessage({disconnect:true})
            playing=false
            $('run').hidden=stopping
            $('run').disabled=false
        }
    }
    $('run').onclick=()=>{
        context=new AudioContext({sampleRate:48000})
        context.resume()
        launch()
    }
    const stop=()=>{
        stopping=true
        controller.abort()
        loader.terminate()
        $('stop').disabled=true
        phase(ready?'Saving local snapshot…':'Shutting down the local world…')
        if(!booted)return resolve('Stopped.')
        server.postMessage({stop:true,seed:builder&&mode==='server',cold:!!loadFailure})
        timeout=setTimeout(()=>reject(Error('Shutdown timed out. Check the save before continuing.')),240000)
    }
    $('stop').disabled=false
    $('stop').onclick=stop
    const tick=setInterval(()=>{
        if(booted&&!ready&&!stopping)$('phase').textContent=$('phase').textContent.split(' · ')[0]+' · '+elapsed()
    },1000)
    const totals=new Map()
    let loadFailure
    const failLoad=message=>{
        if(!booted)return reject(Error(message))
        log(message)
        loadFailure=message
        stop()
    }
    loader.onerror=e=>failLoad(e.message)
    server.onerror=e=>reject(Error(e.message))
    loader.onmessage=({data})=>{
        if(data.error)return failLoad(data.error)
        if(data.notice)log(data.notice)
        if(data.confirm){
            loader.postMessage({accept:confirm('Download '+mb(data.confirm)+' and store '+mb(data.needed)+' locally?')})
        }
        if(data.progress){
            const {name,done,total,packed,index,count}=data.progress
            totals.set(name,packed||0)
            const prefix=count?index+'/'+count+' · ':''
            $('transfer').textContent=prefix+name+' · '+mb(done)+' / '+mb(total)+' · downloaded '+mb([...totals.values()].reduce((a,b)=>a+b,0))
            $('progress').value=done/total
        }
        if(data.image){
            phase('Booting Alpine Linux…')
            vmStart=performance.now()
            booted=true
            server.postMessage(data)
            if(mode==='server')loader.terminate()
        }
        if(data.compiled){
            $('progress').value=1
            compiled=data.compiled
            loader.terminate()
            log('WZ ready · Wasm compiled')
            launch()
        }
    }
    server.onmessage=({data})=>{
        if(data.error)return reject(Error(data.error))
        if(data.stopped&&loadFailure)return reject(Error(loadFailure))
        if(data.saved?.seed)$('exportSeed').hidden=false
        if(data.saved)return resolve('Snapshot saved · '+mb(data.saved.size))
        if(data.stopped)return resolve(data.halted?'Stopped and saved.':'Disk flushed. Guest shutdown was not confirmed.')
        if(stopping)return
        if(data.line){
            if(/snapshot verified/i.test(data.line))phase('Restoring Cosmic…')
            log(data.line)
            if(/Starting mariadb/.test(data.line))phase('Starting MariaDB…')
            if(/Starting cosmic/.test(data.line))phase('Starting Cosmic…')
            if(/Starting world|[Cc]hannel .*online|v083 handshake/.test(data.line))phase(data.line+' · '+elapsed())
        }
        if(data.ready){
            ready=true
            if(mode==='server')$('progress').value=1
            phase('All four ports ready · '+elapsed())
            log('All four ports ready in '+Math.round((performance.now()-vmStart)/1000)+'s from VM launch')
            launch()
        }
    }
    try{
        phase('Checking browser and storage…')
        if(!crossOriginIsolated||!globalThis.SharedArrayBuffer||!navigator.storage?.getDirectory)
            throw Error('Use an isolated HTTPS or localhost page with OPFS.')
        if(mode!=='server'&&!await navigator.gpu?.requestAdapter())throw Error('WebGPU unavailable')
        if(stopping)return await promise
        const root=mode==='fixture'&&localTest?new URL('./local/',import.meta.url).href:
            mode==='r2'?'https://resource2.19930724.xyz/game/maplestory/':null
        const image=$('disk').files[0]
        if(builder){
            if(mode!=='server'||$('seed').files.length)throw Error('Build a seed from the base image alone.')
            for await(const name of (await world()).keys()){
                if(['overlay','resume.json','state.bin'].includes(name))
                    throw Error('Build the public snapshot in a fresh, isolated profile.')
            }
        }
        if(!root&&!image)throw Error('Choose a Linux image.')
        if(!root&&mode==='local'&&$('files').files.length&&$('files').files.length!==17)
            throw Error('Select all 17 WZ files or reuse the cache.')
        loader.postMessage({root,image,seed:$('seed').files[0],files:[...$('files').files],serverOnly:mode==='server'})
        return await promise
    }finally{
        clearTimeout(timeout)
        clearInterval(tick)
        stopping=true
        controller.abort()
        $('run').onclick=$('stop').onclick=null
        server.terminate()
        loader.terminate()
        $('stop').disabled=true
        $('run').hidden=true
        document.querySelector('canvas').style.display='none'
        if(context && context.state!=='closed')await context.close()
    }
}
$('start').onclick=async()=>{
    busy(true)
    let context
    try{
        if($('source').value!=='server'){
            context=new AudioContext({sampleRate:48000})
            context.resume()
        }
        phase(await exclusive(()=>session(context)))
    }catch(e){phase(e.message);if(context?.state==='running')await context.close()}
    finally{busy(false)}
}
async function manage(task){
    busy(true)
    try{await exclusive(task)}catch(e){phase(e.message)}finally{busy(false)}
}
$('backup').onclick=()=>manage(async()=>{
    const file=await (await (await world()).getFileHandle('overlay')).getFile()
    const a=document.createElement('a')
    a.href=URL.createObjectURL(file)
    a.download='ReMaple-'+Date.now()+'.rmsave'
    a.click()
    setTimeout(()=>URL.revokeObjectURL(a.href),60000)
})
$('clearCache').onclick=()=>manage(async()=>{
    if(!confirm('Remove downloaded disks, Wasm and starter files? Keep your world and WZ files. You will need the same base image to play again.'))return
    const {clearDownloads}=await import('./storage.js')
    await clearDownloads()
    phase('Downloads cleared. World and WZ files kept.')
})
$('remove').onclick=()=>manage(async()=>{
    if(confirm('Delete this local world and all its characters?')){
        const dir=await world()
        await (await import('./snapshot.js')).discardState(dir)
        await dir.removeEntry('overlay')
        phase('World deleted. Cached assets kept.')
    }
})
$('restore').onclick=()=>$('save').click()
$('save').onchange=()=>manage(async()=>{
    const restore=$('save').files[0]
    $('save').value=''
    if(!restore||!confirm('Replace the current world with this save?'))return
    const w=worker()
    try{
        await new Promise((resolve,reject)=>{
            w.onerror=e=>reject(Error(e.message))
            w.onmessage=({data})=>data.restored?resolve():reject(Error(data.error))
            w.postMessage({restore})
        })
        await (await import('./snapshot.js')).discardState(await world())
        phase('Save restored. Select its original base image.')
    }finally{w.terminate()}
})

$('copy').onclick=async()=>{
    // Use an allowlist. Never copy raw guest logs, SQL, addresses or game text.
    const lines=$('log').textContent.split('\n').filter(line=>
        /^\d+s  (Q35 \/ E1000 ready|WZ ready|v083 handshake \d+$|All four ports ready|(?:8484|757[567]) (?:first response|greeting|reset|EOF|timeout))/.test(line))
    try{
        await navigator.clipboard.writeText(lines.join('\n'))
        $('copy').textContent='Copied'
    }catch{$('copy').textContent='Clipboard unavailable'}
}

if(builder){
    $('source').value='server'
    $('source').onchange()
    $('exportSeed').hidden=false
}
$('exportSeed').onclick=()=>manage(async()=>{
    if(!builder)return
    const blob=await (await import('./snapshot.js')).exportSeed()
    const link=document.createElement('a')
    link.href=URL.createObjectURL(blob)
    link.download='state.bin'
    link.click()
    setTimeout(()=>URL.revokeObjectURL(link.href),60000)
})
