// The bundled v64 schedules sub-millisecond HLT sleeps via MessageChannel.
// Coalesce only halted turns after a quiet period. Never delay runnable cores,
// the boot sequence, or an explicit interrupt wakeup (next_tick outside do_tick).
export function idleScheduler(machine,now=()=>performance.now()){
    if(!machine?.cpu?.in_hlt||typeof machine.yield!=='function'||typeof machine.do_tick!=='function')
        return {wake(){},dispose(){}}
    const schedule=machine.yield,tick=machine.do_tick
    let activeUntil=now()+500,inTick=false,delayed=false
    machine.do_tick=function(){
        delayed=false
        inTick=true
        try{return tick.call(this)}finally{inTick=false}
    }
    machine.yield=function(ms,id){
        delayed=inTick&&ms<3&&this.cpu.in_hlt[0]&&!this.stopping&&now()>=activeUntil
        return schedule.call(this,delayed?3:ms,id)
    }
    function wake(){
        activeUntil=now()+250
        if(delayed&&machine.running&&machine.idle)machine.next_tick(0)
    }
    return {wake,dispose(){
        machine.yield=schedule
        machine.do_tick=tick
        wake()
    }}
}
