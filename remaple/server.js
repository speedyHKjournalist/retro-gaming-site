importScripts('../libv86.js')
const url=name=>new URL('../'+name,self.location.href).href
const log=line=>postMessage({line})
const fail=error=>postMessage({error:String(error?.message||error)})
self.onunhandledrejection=e=>fail(e.reason)
const delay=ms=>new Promise(resolve=>setTimeout(resolve,ms))
let vm,idle,detach,disk,closing=false,halted=false,online=false,adminOnly=false,synced=false

async function boot({image,baseId,seed}){
    let state
    if(baseId){
        const snapshots=await import('./snapshot.js')
        await snapshots.runtimeVersion()
        state=await snapshots.resume(baseId,seed,log)
    }
    try{
        await start(image,baseId,state)
    }catch(e){
        if(!state||closing||online)throw e
        log('Snapshot recovery failed. Cold booting disk: '+e.message)
        await vm?.destroy().catch(()=>{})
        disk?.close()
        disk=null
        if(!closing)await start(image,baseId,null)
    }
}
async function start(image,baseId,state){
    const {greeting,ports}=await import('./network.js')
    if(baseId){
        const {openDisk}=await import('./disk.js')
        disk=await openDisk(image,baseId)
    }
    vm=new V86({
        machine_type:'q35',cpu_type:'x86_64',memory_size:2047*1024*1024,
        wasm_path:url('v86.wasm'),bios:{url:url('bios/seabios.bin')},vga_bios:{url:url('bios/vgabios.bin')},
        hda:disk||{buffer:image,async:true},
        graphics_adapter:'bochs_vga',graphics_adapter_path:url('v86-bochs-vga.js'),
        audio_device:'none',disable_speaker:true,
        net_device:{type:'e1000',plugin_path:url('v86-e1000.js'),relay_url:'fetch',masquerade:false},
        initial_state:state?{buffer:state}:undefined,
        preserve_mac_from_state_image:true,autostart:true
    })
    const loading=Promise.withResolvers()
    const machine=vm
    let loaded=false
    const onError=e=>{
        if(vm!==machine)return
        if(loaded)fail(e)
        else loading.reject(e)
    }
    vm.add_listener('emulator-error',onError)
    vm.add_listener('download-error',()=>onError(Error('v64 download failed')))
    vm.add_listener('emulator-loaded',()=>{loaded=true;loading.resolve()})
    let line='',services=false,retryServices=false
    vm.add_listener('serial0-output-byte',b=>{
        if(b===10){
            const text=line.replace(/\x1b\[[0-9;?]*[A-Za-z]/g,'').trim().slice(-350)
            line=''
            if(/ERROR: (cannot start cosmic|mariadb failed)/.test(text))retryServices=true
            if(text&&!text.startsWith('alpine:~#'))log(text.replace(/jdbc:[^ ]+.*$/,'[local database]').replace(/(?:[\da-f]{2}:){5}[\da-f]{2}/ig,'[NIC]'))
            if(text==='SEED_ADMIN_OK')adminOnly=true
            if(text==='DISK_SYNCED')synced=true
            if(text.includes('Read startup progress'))services=true
            if(/^REM_SAVED$|Power down|System halted|reboot: Power/.test(text))halted=true
        }else if(b!==13)line+=String.fromCharCode(b)
    })
    vm.add_listener('emulator-ready',()=>{
        vm.network_adapter.fetch=()=>Promise.reject(Error('Offline'))
        log('Q35 / E1000 ready')
    })
    const start=performance.now()
    const deadline=setTimeout(()=>loading.reject(Error('VM load timeout')),90000)
    try{await loading.promise}finally{clearTimeout(deadline)}
    if(state){
        log('Snapshot restored. Checking virtual TCP.')
        const timestamp=new Date().toISOString().slice(0,19).replace('T',' ')
        vm.serial0_send("date -u -s '"+timestamp+"' >/dev/null\n")
    }else{
        while(!services){
            if(closing)return
            if(performance.now()-start>300000)throw Error('Linux startup timeout')
            await delay(1000)
        }
        await delay(2500)
        if(closing)return
        // Older images have a ten second OpenRC socket deadline even when
        // mariadbd continues to start. Cosmic's own start_pre checks SQL.
        if(retryServices)vm.serial0_send('rc-service -D cosmic start\n')
        vm.serial0_send("dmesg | grep -Ei 'ahci|sda1|e1000' | tail -12; java -version; echo REM_READY\n")
    }
    const pending=new Set(ports)
    let attempt=0
    while(pending.size&&!closing){
        if(performance.now()-start>(state?120000:2700000))throw Error('Cosmic timeout '+[...pending])
        if(attempt++%5===0&&!state)vm.serial0_send("tail -2 /var/log/cosmic.log; free -m\n")
        // Cosmic binds channel ports before its login service. During
        // that interval a channel can still reject an early connection.
        for(const port of pending){
            if(port!==8484 && pending.has(8484))break
            try{
                await greeting(vm.network_adapter,port)
                log('v083 handshake '+port)
                pending.delete(port)
            }catch(e){if(attempt%5===1)log(e.message)}
        }
        if(pending.size)await delay(Math.min(10000,attempt*2000))
    }
    if(!closing){
        const {idleScheduler}=await import('./idle.js')
        idle=idleScheduler(vm.v86)
        online=true
        postMessage({ready:true})
    }
}

self.onmessage=async({data})=>{
    if(data.image)return boot(data)
    if(data.disconnect){detach?.();detach=null}
    if(data.port&&!closing){
        detach?.()
        detach=(await import('./nic.js')).attachNIC(vm.network_adapter,data.port,idle.wake,log)
    }
    if(data.stop){
        closing=true
        idle?.dispose()
        detach?.()
        if(disk&&online&&!data.cold){
            if(data.seed){
                if(!['localhost','127.0.0.1'].includes(location.hostname))throw Error('Local seed builder only')
                vm.serial0_send(`mariadb -BN cosmic -e "select 'SEED_ADMIN_OK' from accounts a where a.name='admin' and a.password=sha1('admin') and a.loggedin=0 and (select count(*) from accounts)=1 and (select count(*) from characters)=1 and exists(select 1 from characters c where c.accountid=a.id and c.gm=6 and c.level=1 and c.job=0)"\n`)
                for(let n=0;!adminOnly&&n<60;n++)await delay(500)
                if(!adminOnly)throw Error('Expected the offline public admin account and one level 1 GM beginner')
            }
            // Wait for the disconnect to be reflected by Cosmic before
            // freezing MariaDB and the JVM together.
            vm.serial0_send(`for i in $(seq 1 30); do if [ "$(mariadb -BN cosmic -e 'SELECT COUNT(*) FROM accounts WHERE loggedin<>0')" = 0 ]; then sync; echo DISK_SYNCED; break; fi; sleep 1; done\n`)
            for(let n=0;!synced&&n<100;n++)await delay(500)
            if(synced){
                await vm.stop()
                try{
                    disk.flush()
                    const {capture}=await import('./snapshot.js')
                    const info=await capture(vm,disk,Boolean(data.seed))
                    disk.close()
                    postMessage({stopped:true,saved:info})
                    return
                }catch(e){
                    if(data.seed)throw e
                    log('Snapshot skipped: '+e.message)
                    await vm.run()
                }
            }
        }
        vm?.serial0_send('rc-service cosmic stop; rc-service mariadb stop; sync; echo REM_SAVED; poweroff\n')
        for(let i=0;vm&&!halted&&i<120;i++)await delay(1000)
        await vm?.stop()
        disk?.close()
        postMessage({stopped:true,halted})
    }
}
