// Keep the actual E1000 connections with the VM. Each open gets a private
// ordered channel, so a late event cannot reach a reused guest socket ID.
import {ports} from './network.js'

export function attachNIC(adapter,control,activity,log){
    const active=new Set()
    control.onmessage=({data:{target,port}})=>{
        if(!ports.includes(target)){port.postMessage({type:'close'});port.close();return}
        activity()
        let c
        try{c=adapter.connect(target)}
        catch(e){log(String(e));port.postMessage({type:'close'});port.close();return}
        let timer,pending=0
        function close(){
            if(!active.delete(close))return
            clearTimeout(timer)
            port.close()
            c.close()
        }
        active.add(close)
        function acknowledge(){
            timer=null
            const left=c.send_buffer.length
            if(left<pending){
                port.postMessage({type:'credit',count:pending-left})
                pending=left
            }
            if(pending&&active.has(close))timer=setTimeout(acknowledge,16)
        }
        for(const type of ['connect','shutdown','close'])c.on(type,()=>{
            if(!active.has(close))return
            port.postMessage({type})
            if(type==='close')close()
        })
        c.on('data',chunk=>{
            if(!active.has(close))return
            activity()
            const bytes=chunk.slice()
            port.postMessage({type:'data',bytes},[bytes.buffer])
        })
        port.onmessage=({data})=>{
            if(data===null)return close()
            activity()
            try{
                pending+=data.length
                c.write(data)
                if(!timer)acknowledge()
            }catch(e){log(String(e));port.postMessage({type:'close'});close()}
        }
    }
    return ()=>{
        control.close()
        for(const close of active)close()
    }
}

export function remoteNIC(control){
    return {connect(target){
        const {port1,port2}=new MessageChannel()
        const listeners=new Map(),send_buffer={length:0}
        port1.onmessage=({data:{type,count,bytes}})=>{
            if(type==='credit')send_buffer.length-=count
            listeners.get(type)?.(bytes)
        }
        control.postMessage({target,port:port2},[port2])
        return {
            send_buffer,
            on(type,fn){listeners.set(type,fn)},
            write(view){
                const bytes=view.slice()
                send_buffer.length+=bytes.length
                port1.postMessage(bytes,[bytes.buffer])
            },
            close(){port1.postMessage(null);port1.close()}
        }
    }}
}
