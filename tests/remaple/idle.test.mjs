import test from 'node:test'
import assert from 'node:assert/strict'
import {idleScheduler} from '../../remaple/idle.js'

test('only coalesce halted idle turns and wake promptly for traffic',()=>{
    let now=0
    const delays=[]
    const machine={
        running:true,idle:true,cpu:{in_hlt:[1]},
        yield(ms){delays.push(ms)},
        do_tick(){this.next_tick(.25)},
        next_tick(ms){this.yield(ms,1)}
    }
    const original=machine.yield
    const idle=idleScheduler(machine,()=>now)
    machine.do_tick()
    now=510
    machine.do_tick()
    idle.wake()
    machine.do_tick()
    now+=300
    machine.cpu.in_hlt[0]=0
    machine.do_tick()
    machine.cpu.in_hlt[0]=1
    machine.stopping=true
    machine.do_tick()
    idle.dispose()
    assert.deepEqual(delays,[.25,3,0,.25,.25,.25])
    assert.equal(machine.yield,original)
})
