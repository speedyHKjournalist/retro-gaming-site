import {broker} from './network.js'
import {remoteNIC} from './nic.js'

self.onmessage=({data:{control,client}})=>{
    broker(remoteNIC(control),client,line=>postMessage({line}))
}
