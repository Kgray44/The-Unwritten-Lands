// The floor receipt contains real discs, but height is available on
// just this independently cross-matched, tangent-mounted subset.
export function lowTest({rows,grid,prior,wood,clusters,footprint,ground,ray,recorded,hash,requireThat}){
 const {min,max,hypot,abs,sqrt,PI,cos,sin}=Math
 const DEG=PI/180
 const floorClaims=new Map(prior.trim().split(/\r?\n/).map(s=>{
    const [x,y,r]=s.split(',').map(Number)
    return [x+','+y,r]
 }))
 const low={
    441:[.35,.62,.85,.064],442:[.41,.59,.57,.064],443:[.39,.64,.86,.064],444:[.42,.61,.61,.064],
    521:[.58,.70,.57,0],522:[.71,.89,.90,0],523:[.66,.86,.90,0],524:[.87,1.16,1.28,0]
 }
 const lower=wood.trim().split(/\r?\n/).slice(1).map(line=>{
   const [id,parent,f,x,y,z,yaw,s,r,e,n]=line.split(',').map(Number)
   const [width,tilted,h,d]=low[f]
   const g=hypot(e,n),nz=1/sqrt(1+g*g)
   requireThat(abs(floorClaims.get(x+','+y)-r-.075)<1e-9&&abs(r-s*tilted)<1e-9&&
      g<=(f<500?.48:.32)+1e-9&&abs(z-ground(grid,x,y))<1e-5,'wood contact '+id)
   // Tangent cylinder, projected on world Z. Ignore underground stem
   // extensions. The entire authored tilted radius remains reserved.
   return {id,parent,f,x,y,z,s,r,yaw,juvenile:true,
      bands:[[-nz*(d+width*g),nz*(h+width*g),tilted]]}
 })
 requireThat(lower.length===2617&&floorClaims.size===97690,'floor membership')
 const edges=[-.23,0,.25,.50,.75,1,1.25,1.5,1.75,2,2.15]
 const added=[],veto={}
 for(const family of clusters.accepted){
    const f=family.f===111?113:314
    const shape=f===113?[.07,.07,.14,.47,.48,.52,.55,.55,.55,.52]:
                         [.07,.07,.16,.42,.47,.50,.53,.57,.57,.52]
    const bands=shape.map((r,i)=>[edges[i],edges[i+1],r])
    let loss
    const pair=family.shoots.map(({x,y,s,edge},j)=>{
       const z=ground(grid,x,y)
       const id=204*4294967296+0xc6000000+2*(8*family.i+family.k)+j
       const a={id,f,x,y,z,s,r:.60*s,juvenile:true,bands}
       const support=footprint(grid,a,.34*s+.002),whole=footprint(grid,a,edge)
       if(z<3||z>79)loss??='elevation'
       else if(whole.grade>.52)loss??='grade'
       else if(max(support.above,support.below)+.002>=.1768*s)loss??='support'
       else if(whole.above+.022>=.46*s)loss??='branch'
       return a
    })
    if(loss)veto[loss]=(veto[loss]??0)+1
    else added.push(...pair)
 }
 // No re-ranking after ground refusals. Kept identical earlier holds.
 const stock={get:()=>({why:'retained'})}
 const levels=[.45,1.6,3]
 const groups=[rows.trees.concat(rows.young),lower,added]
 const contrast=sites=>levels.map(h=>{
   const ret=groups.map(()=>({near:0,reach:0,botanical:0,soil:0,extra:0,body:0,hit:0,gained:0,far:0,open:0}))
   for(const [,x,y] of sites){
     const z=ground(grid,x,y)+h
     const local=groups.map(group=>group.filter(t=>hypot(x-t.x,y-t.y)<=60+t.r))
     const all=[]
     const first=[]
     for(const [k,list] of local.entries()){
       const out=ret[k],ids=new Set(list.map(t=>t.id))
       all.push(...list)
       for(let j=0;j<72;j++){
         const ray0=ray(grid,all,stock,x,y,z,j*5*DEG,0)
         const d=ray0.d
         out.body+=ray0.trunk>=5&&ray0.trunk<20
         out.hit+=ids.has(ray0.hit)
         if(d<5)out.near++
         else {
           out.reach++
           if(d<20){
             if(ray0.hit===null)out.soil++
             else {
               out.botanical++
               out.extra+=ids.has(ray0.hit)
               out.gained+=k>0&&first[j]>=20
             }
           }else if(d<=60)out.far++
           else out.open++
         }
         first[j]=d
       }
     }
   }
   return ret
 })
 // Fixed before the pair test. Every sixth original leader, including
 // hemlocks that cannot produce a pair. Offset set solely by its old yaw.
 const points=rows.young.filter((q,i)=>i%6===0).map(q=>
      [q.id,q.x+9*cos(DEG*q.yaw),q.y+9*sin(DEG*q.yaw)])
 const dry=points.filter(([,x,y])=>ground(grid,x,y)>=3)
 const cost=added.reduce((n,t)=>n+(t.f===113?3837:2813),0)
 // Independent full comparison against the earlier XY reservations,
 // with no reliance on the original spatial index or its query extent.
 let conflict=0,minimum=Infinity
 for(const line of prior.trim().split(/\r?\n/)){
   const [x,y,r]=line.split(',').map(Number)
   let margin=Infinity
   for(const p of added){
      const reach=p.r+.075+r
      if(abs(p.x-x)>reach+.5||abs(p.y-y)>reach+.5)continue
      margin=min(margin,hypot(x-p.x,y-p.y)-reach)
   }
   if(margin<=0)++conflict
   minimum=min(minimum,margin)
 }
 requireThat(minimum<.5&&conflict===0,'earlier ground contact')
 const trial=contrast(recorded),independent=contrast(dry)
 requireThat(added.length===108&&cost===373436&&dry.length===43,'ground-bound control')
 requireThat(trial[1][2].hit===0&&independent[1][2].extra===5&&
     independent[1][2].gained===0,'paired sightline control')
 return {known:lower.length,conflict,minimum,veto,shoots:added.length,cost,stations:dry.length,
   rejected:points.length-dry.length,trial,independent}
}
