import {strict as A} from 'node:assert'
import {readFileSync} from 'node:fs'
import {pathToFileURL} from 'node:url'
import {join} from 'node:path'
const root=process.argv[2]??new URL("..",import.meta.url).pathname
const {LiquidLightDisplayClock, LiquidLightDriver}=await import(pathToFileURL(join(root,'driver/liquidlight-driver.mjs')))
const mod=await WebAssembly.compile(readFileSync(join(root,'wasm/liquidlight_core.wasm')))
const host=()=>{
 let id=0,f
 const env={window:{innerWidth:128,innerHeight:128},devicePixelRatio:()=>1,
  requestAnimationFrame(fn){A.equal(f,undefined);f=fn;return id++},
  cancelAnimationFrame(k){A.equal(k,id-1);f=undefined}}
 const canvas={width:128,height:128,getBoundingClientRect:()=>({left:0,top:0,right:128,bottom:128,width:128,height:128})}
 return {canvas,env,step(t){const a=f;f=undefined;A.ok(a);a(t)},idle(){A.equal(f,undefined)}}
}
{
 const {canvas,env,step,idle}=host()
 const clock=new LiquidLightDisplayClock({env}),out=[]
 const f=(t,v)=>{out.push([t,v.interval]);if(out.length===1)clock.write(canvas,f)}
 const h=clock.write(canvas,f)
 A.equal(clock.write(canvas,()=>A.fail('duplicate writer')),h)
 clock.request(canvas,(t,v)=>{A.equal(v.serial,1);A.equal(v.interval,0)})
 step(1);step(1);step(5);idle();clock.rest(canvas)
 clock.write(canvas,f);step(501);idle()
 A.deepEqual(out,[[1,0],[5,4],[501,0]])
 A.deepEqual(clock.stats,{opportunities:3,callbacks:4,requests:4})
 clock.cancel(clock.write(canvas,f));idle()
}
const {canvas,env,step,idle}=host()
let moving=false
const world={active(){return moving},mount(c){A.ok(c.sceneGlass(100,81n)>=0)},input(e,c){c.fracture();moving=true},options:{maxEntities:4096}}
const d=new LiquidLightDriver({canvas,wasm:mod,world,env,presenter:{present(){}},tickPeriodMs:10,maxTicksPerFrame:2})
await d.start()
step(0);step(20);idle()
const start=d.core.header().worldTick
d.input({type:'down'})
const counts=[],intervals=[]
for(const t of [10020,10085,10086,10092,10096,10100]){
 d.display.request(canvas,(t,v)=>intervals.push(v.interval))
 step(t)
 counts.push(Number(d.core.header().worldTick-start))
}
A.deepEqual(counts,[0,2,4,6,7,8])
A.deepEqual(intervals,[0,65,1,6,4,4])
A.equal(d.core.sealAudit(),true)
d.destroy();idle()
console.log(JSON.stringify({counts,intervals,seal:true}))
