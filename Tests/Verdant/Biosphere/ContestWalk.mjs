// Pure diagnostics after all winners are fixed. Never feeds placement.
// Costs are hypothetical all-L1 geometry. Heights refer to local terrain.
const triangles={
 Pennon:6685,Drape:7197,Saddle:7086,Gale:5983,Break:5298,Whip:4283,
 Switch:1287,Vault:7561,Bower:7561,HighFork:6329,Reach:6525,Fan:6217,
 Lantern:5128,Pillar:4442,Arch:4957
}
const budget=t=>t.mesh==='SM_Bankwood_Gale'?6040:triangles[t.mesh.split('_').at(-1)]
function holdouts(grid,ground){
 // Fixed before winner inspection. One lattice phase for each quadrant.
 // Retain ineligible stations as explicit failures without replacement.
 const keep=[],skipped=[]
 for(const x of [-168,-72,72,168])for(const y of [-168,-72,72,168]){
    const z=ground(grid,x,y),name='H'+x+'_'+y
    if(!(z>=3&&z<=89)){skipped.push(name);continue}
    keep.push([name,x,y])
 }
 return {keep,skipped}
}

function readWalk({grid,ground,ray,summary,requireThat,poses,station,trees}){
 const rad=Math.PI/180
 // Mark all 101 in this diagnostic solely to reuse the potential-hit code.
 const stock={get:()=>({why:'retained'})}
 const sourceL1=trees.reduce((n,t)=>n+budget(t),0)
 requireThat(Number.isSafeInteger(sourceL1)&&sourceL1>0,'unpriced model')
 const {keep,skipped}=holdouts(grid,ground)
 const eyes=[...station,['Up04',24.802833,-.013759,11.641111],
     ['Up09',47.847916,-.055346,8.746777],...poses.slice(2),...keep].map(([name,x,y,native])=>{
   const g=ground(grid,x,y),eye=native??g+1.60
   const local=trees.filter(t=>Math.hypot(x-t.x,y-t.y)<=60+t.r)
   const ring=(angle,z)=>Array.from({length:72},(_,i)=>ray(grid,local,stock,x,y,z,i*5*rad,angle))
   const zenith=Array.from({length:4},(_,j)=>ring(Math.asin(1-(1-Math.cos(25*rad))*(j+.5)/4),eye)).flat()
   const up=summary(zenith)
   const levels=[.45,1.60,3].map(h=>{
     const z=summary(ring(0,g+h))
     return {reach:z.reaches5,tree:z.parentBandsOnly,body:z.straightProxyOnly,
        near:72-z.reaches5,first:z.counts,middle:z.middle,after5:z.conditional}
   })
   const reach=local.filter(t=>Math.hypot(t.x-x,t.y-y)<=20+t.r)
   const sun=ray(grid,local,stock,x,y,eye,-48*rad,24*rad)
   const L1=reach.reduce((n,t)=>n+budget(t),0)
   return {name,miss:up.counts.outside?.[3]??0,levels,nearby:reach.length,L1,sun:sun.hit}
 })
 return {sourceL1,eyes,skipped}
}

function counts(eyes){
 return {
   stops:eyes.length,
   skyOutside:eyes.reduce((s,e)=>s+e.miss,0),
   sourceL1Sum:eyes.reduce((s,e)=>s+e.L1,0),
   levels:[0,1,2].map(h=>eyes.reduce(([reach,woody,soil,body],e)=>{
      const q=e.levels[h]
      return [reach+q.reach,woody+(q.first.adultEnvelope?.[1]??0)+(q.first.sapling?.[1]??0),
         soil+(q.first.terrain?.[1]??0),body+q.body[1]]
   },[0,0,0,0]))
 }
}

export function screen({grid,ground,ray,summary,requireThat,poses,station,rows,verbose}){
 const results={}
 const report=(arm,trees)=>{
    if(!['all','disc','height','direction','both'].includes(arm))return
    results[arm]=diagnostic({grid,ground,ray,summary,requireThat,poses,station,trees},verbose)
    requireThat(results[arm].skipped.join()==='H168_-72','changed land control')
 }
 report('all',rows.trees)
 const paired=()=>{
   requireThat(results.all.sourceL1===59019426&&results.direction.sourceL1===19798034,'source cost')
   requireThat(results.height.hold.skyOutside===2741&&results.direction.hold.skyOutside===2335,'holdout')
   requireThat(results.direction.cross.skyOutside===950&&results.direction.pines.skyOutside===657,'walk')
   requireThat(results.both.hold.levels[1].join()==='708,201,214,25','soft controls')
   return results
 }
 return {report,paired}
}

// Fresh wildwood masks are measured on exactly the same poses as the
// detached controls. A blocked route remains a negative measurement.
export function diagnostic(data,verbose){
 const {sourceL1,eyes,skipped}=readWalk(data)
 const sum={sourceL1,skipped,pines:counts(eyes.slice(0,5)),cross:counts(eyes.slice(5,10)),
     probe:counts(eyes.slice(10,15)),hold:counts(eyes.slice(15)),eyes:verbose?eyes:undefined}
 return sum
}
