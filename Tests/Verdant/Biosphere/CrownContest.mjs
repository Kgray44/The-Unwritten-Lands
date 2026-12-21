// Shared pair math for fixed-set controls and final detached receipts.
// No transfer of any authority.
function geometry({rows,branch,support,hash,requireThat}){
 const {max,min,hypot}=Math
 const pad=.024,side=308,seed=hash(204^0x54530107^0x845b1ddb^0x56334337)
 const hardByMesh=new Map()
 for(const [,mesh,parts] of branch.matchAll(/inline constexpr Band Hard_(\w+)\[\]=\{([^;]+)\};/g)){
   hardByMesh.set(mesh,Array.from(parts.matchAll(/\{([^}]+)\}/g),m=>m[1].split(',').map(Number)))
 }
 requireThat(hardByMesh.size===11,'branch tables')
 const planes=new Map()
 for(const [,mesh,parts] of support.matchAll(/inline constexpr Row Plane_(\w+)\[\]=\{([^;]+)\};/g)){
   planes.set(mesh,Array.from(parts.matchAll(/\{\{([^{}]+)\},\{([^{}]+)\}\}/g),m=>m.slice(1).map(a=>a.split(',').map(Number))))
 }
 requireThat(planes.size===17,'support tables')
 const turn=Math.PI/180,step=Math.PI/8
 function along(a,i,h,angle){
    const radius=(h?a.hard:a.bands)[i][2]
    if(!a.planes)return radius*a.s
    const mm=a.planes[i][h?0:1],u=(angle-turn*a.yaw)/step
    const n=Math.floor(u),t=u-n
    const upper=(Math.sin((1-t)*step)*mm[n&15]+Math.sin(t*step)*mm[(n+1)&15])*(.001/Math.sin(step))
    return a.s*min(radius,upper+.000001)
 }
 function project(a,b,centre,d,i,j){
    let hf=false,fh=false
    const start=(p,v)=>p.yaw*turn+Math.floor((v-p.yaw*turn)/step)*step
    const left=start(a,centre),right=start(b,centre+Math.PI)-Math.PI
    for(const n of [centre,left,left+step,right,right+step]){
       const r=d*Math.cos(n-centre)-2*pad
       const x=along(a,i,false,n),y=along(b,j,false,n+Math.PI)
       if(r>x+y)return 'clear'
       hf||=r>along(a,i,true,n)+y
       fh||=r>x+along(b,j,true,n+Math.PI)
    }
    return hf&&fh?'leaves':'wood'
 }
 const input=rows.trees.map(q=>{
   const hard=hardByMesh.get(q.mesh)??q.bands
   const peak=max(...q.bands.map(b=>b[2]))
   requireThat(hard.length===q.bands.length&&hard.every(([l,h,r],i)=>{
      const [lo,hi,full]=q.bands[i]
      return l===lo&&h===hi&&r>=0&&r<=full&&full*q.s<=q.r
   }),'branch mismatch '+q.mesh)
   const cell=q.row*side+q.col
   const group=planes.get(q.slope&&q.f===203?'SM_Scaffold_Reach':q.mesh)
   requireThat((!group&&[103,201,301].includes(q.f))||group?.length===q.bands.length,'slot planes')
   return {...q,planes:group,hard,cell,peak:peak*q.s,rank:hash(seed^cell),root:(q.body?1.15:q.f===201?.12:.26)*q.s}
 }).sort((a,b)=>b.body-a.body||a.rank-b.rank||a.id-b.id)
 function topic(a,b,axis){
    const d=hypot(a.x-b.x,a.y-b.y),both=a.body&&b.body
    if(both&&d<=1.8+.205*(a.s+b.s)+2*pad)return 'proxy'
    if(d<=a.root+b.root+.14+2*pad)return 'root'
    if(d<=max(both?2.46:1.63,(both?.46:.36)*(a.r+b.r))+2*pad)return 'spacing'
    if(d>a.r+b.r+2*pad)return 'free'
    if(d>a.peak+b.peak+2*pad)return 'slot'
    const gap=d-2*pad
    let leaves=false,dir=false
    const centre=axis?Math.atan2(b.y-a.y,b.x-a.x):0
    for(const [i,[low,high,r]] of a.bands.entries()){
       for(const [j,[lo,hi,s]] of b.bands.entries()){
          if(a.z+high*a.s+2*pad<b.z+lo*b.s)break
          if(b.z+hi*b.s+2*pad<a.z+low*a.s||gap>r*a.s+s*b.s)continue
          if(axis){
             const m=project(a,b,centre,d,i,j)
             if(m==='wood')return m
             if(m==='leaves')leaves=true
             dir=true;continue
          }
          if(gap<=a.hard[i][2]*a.s+s*b.s||gap<=r*a.s+b.hard[j][2]*b.s)return 'wood'
          leaves=true
       }
    }
    return leaves?'tips':dir?'direction':'vertical'
 }
 return {input,topic}
}

// Check final winners independently in increasing X order. The placement
// pass instead uses signed scatter cells in its original competition order.
export function review({arm,branch,support,hash,requireThat}){
 const {input,topic}=geometry({rows:arm,branch,support,hash,requireThat})
 const oriented=arm.rule==='5633433700000005',pairs=[0,0,0],physical=[0,0]
 requireThat(oriented||arm.rule==='5633433700000001','policy')
 input.sort((a,b)=>a.x-b.x||a.id-b.id)
 const far=Math.max(...input.map(q=>q.r))
 for(let i=0;i<input.length;i++){
    const a=input[i]
    for(let j=i+1;j<input.length&&input[j].x-a.x<=a.r+far+.048;j++){
       const b=input[j],k=topic(a,b,oriented)
       if(k==='free')continue
       const at=['slot','vertical','direction'].indexOf(k)
       requireThat(oriented&&at>=0&&topic(b,a,true)===k,'conflict '+a.id+' '+b.id+' '+k)
       pairs[at]++
       if(at&&a.body&&b.body)physical[at-1]++
    }
 }
 requireThat(arm.pairs===pairs.join('/')+'/0'&&arm.physical===physical.join('/')+'/0','pair totals')
 return true
}

export function contest({rows,branch,support,report,hash,requireThat}){
 const {input,topic}=geometry({rows,branch,support,hash,requireThat})
 const {max,min}=Math,side=308
 const variants=[]
 for(const [arm,allows] of [['disc',[]],['slot',['slot']],['height',['slot','vertical']],['tips',['slot','vertical','tips']],['direction',['slot','vertical','direction']],['both',['slot','vertical','direction','tips']]]){
   const accepted=new Map(),pairs={},veto={},example={},adults={},outside={}
   let physical=0
   for(const a of input){
     const hits=[]
     let cause
     for(let j=max(0,a.row-4);!cause&&j<=min(side-1,a.row+4);j++)
     for(let i=max(0,a.col-4);i<=min(side-1,a.col+4);i++){
       const b=accepted.get(j*side+i)
       if(!b)continue
       const why=topic(a,b,allows.includes('direction'))
       if(why==='free')continue
       if(!allows.includes(why)){cause=why;break}
       hits.push([b,why])
     }
     if(cause){veto[cause]=(veto[cause]??0)+1;continue}
     if(a.body)physical++
     accepted.set(a.cell,a)
     for(const [b,k] of hits){
       pairs[k]=(pairs[k]??0)+1
       if(a.body&&b.body){
         adults[k]=(adults[k]??0)+1
         example[k]??=[a.id,b.id]
       }
     }
   }
   // Quadrants disjoint and chosen before spatial tabulation.
   for(const q of accepted.values()){
      const name=(q.y>=0?'N':'S')+(q.x>=0?'E':'W')
      outside[name]=(outside[name]??0)+1
   }
   const ids=new Set(Array.from(accepted.values(),x=>x.id))
   const prior=(arm==='direction'?variants[2]:variants.at(-1))?.ids
   const lost=prior?[...prior].filter(x=>!ids.has(x)).length:0
   const added=prior?[...ids].filter(x=>!prior.has(x)).length:0
   variants.push({arm,count:accepted.size,physical,pairs,adults,veto,example,outside,added,lost,ids})
 }
 requireThat(variants.map(v=>v.count).join()==='2467,2666,2817,2824,3110,3126','candidate competition')
 requireThat(variants[4].adults.direction===470&&variants[5].adults.tips===24,'paired arms')
 const witness=(i,j)=>input.find(q=>q.id===variants[i].example[j][0])
 for(const [i,j] of [[2,'vertical'],[4,'direction'],[5,'tips']]){
   const a=witness(i,j),b=input.find(q=>q.id===variants[i].example[j][1])
   requireThat(topic(a,b,i>=4)===j&&topic(b,a,i>=4)===j,'pair symmetry')
 }
 for(const t of variants)report(t.arm,rows.trees.filter(q=>t.ids.has(q.id)))
 return variants.map(({ids,...data})=>data)
}

export function reviewTest({rows,...controls}){
 const {requireThat}=controls
 const ascent=[876177391808,876177260736],direction=[876187025528,876186959994]
 const tips=[876183945340,876183879804]
 const inspect=(ids,pairs,physical,rule='5633433700000005')=>{
   const trees=ids.map(id=>rows.trees.find(q=>q.id===id))
   requireThat(trees.every(Boolean),'missing archived witness')
   return review({...controls,arm:{trees,rule,pairs,physical}})
 }
 const full='5633433700000001'
 inspect([...ascent,...direction],'0/1/1/0','1/1/0')
 inspect([ascent[0],direction[0]],'0/0/0/0','0/0/0',full)
 let refused=0
 for(const [expected,ids,pairs,physical,rule] of [
   ['pair totals',direction,'0/0/0/0','0/0/0'],
   ['conflict 876187025528 876186959994 wood',direction,'0/0/1/0','0/1/0',full],
   ['conflict 876183945340 876183879804 tips',tips,'0/0/0/0','0/0/0']]){
    try{inspect(ids,pairs,physical,rule)}catch(e){
        if(e.message!==expected)throw e
        refused++
    }
 }
 requireThat(refused===3,'bad pair accepted')
 return {positive:2,refused}
}
