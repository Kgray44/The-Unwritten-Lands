// Extra archive checks with --forks. Never call from a generator.
export const recorded=[
 ['A1133',80,-80.142523,8.002077],['A1305',76.217604,-84.130840,9.540960],
 ['A1463',72.081838,-87.989852,11.297058],['A1623',68.0097,-84.0743,10.4240],['A1784',68,-76.0958,8.6909],
 ['D1134',32,.142523,10.817933],['D1248',32,3.916392,11.070990],['D1408',35.923292,7.990186,11.133882],
 ['D1568',39.9903,11.9201,11.7126],['D1816',47.9240,19.9904,14.9980]]

// Ground-only recomputation of Terra 89d8f666, including the split diagonal.
export function footprint(cm,p,r){
 const {min,max,hypot,floor,sqrt}=Math
 const {x,y,z}=p
 let grade=0,above=0,below=0
 function face(x0,y0,z0,sign,e,n){
    const a=sign*(x-x0),b=sign*(y-y0),g=hypot(e,n)
    function take(u,v){
       const rise=.01*z0+sign*(u*e+v*n)-z
       grade=max(grade,g);above=max(above,rise);below=max(below,-rise)
    }
    for(const [u,v,du,dv] of [[0,0,1,0],[0,0,0,1],[4,0,-1,1]]){
       const q=du*du+dv*dv,t=((a-u)*du+(b-v)*dv)/q
       const h=r*r-((a-u)*dv-(b-v)*du)**2/q
       if(h< -1e-12)continue
       const span=sqrt(max(0,h)/q),lo=max(0,t-span),hi=min(4,t+span)
       if(lo>hi+1e-12)continue
       take(u+lo*du,v+lo*dv);take(u+hi*du,v+hi*dv)
    }
    if(a>=0&&b>=0&&a+b<=4)take(a,b)
    if(g)for(const t of [-r/g,r/g]){
       const u=a+t*e,v=b+t*n
       if(u>=0&&v>=0&&u+v<=4)take(u,v)
    }
 }
 for(let j=Math.ceil((y-r)/4)-1;j<=floor((y+r)/4);++j)
 for(let i=Math.ceil((x-r)/4)-1;i<=floor((x+r)/4);++i){
   const k=(j+128)*257+i+128,a=cm[k],b=cm[k+1],c=cm[k+257],d=cm[k+258]
   face(4*i,4*j,a,1,(b-a)/400,(c-a)/400)
   face(4*i+4,4*j+4,d,-1,(d-c)/400,(d-b)/400)
 }
 return {grade,above,below}
}

export function forkCheck({rows,grid,csv,decisions,compare,release,walk,hash,requireThat,limbs,prior,expected,ground,ray,wood,lowTest}){
const {min,max,hypot,cos,sin,PI,sqrt,floor,abs}=Math
const DEG=PI/180

const paths=[['A',80,-80,'SWSWWNNN'],['D',32,0,'NNEENNENE'],
             ['B',56,-76,'SSSS'],['C',-4,-12,'EEEEEESS']]
function centres([name,x,y,moves]){
 const path=[{name,x,y}]
 for(const m of moves){
    x+=4*((m==='E')-(m==='W'))
    y+=4*((m==='N')-(m==='S'))
    path.push({name,x,y})
 }
 return path
}

function testWide(rows,grid,source){
 const fields=new Map(source.trim().split(/\r?\n/).slice(1).map(s=>s.split(',').map(Number)).map(r=>[r[0],r]))
 const candidates=new Map()
 for(const p of rows.trees){
   if(p.f!==101&&(p.f!==302||p.slope||p.slot!==1))continue
   const radius=(p.f===101?4.6:5.15)*p.s
   const range=radius+.024
   const data=fields.get(p.id)
   const t=footprint(grid,p,range),u=footprint(grid,p,1.15*p.s+.024)
   const limit=4.2*p.s-.024-t.above
   const test=data[16]<13+range||p.z-t.below<=1.2?'stream':limit<=2.35?'rise':u.grade>.52?'root':'check'
   const q=compare(p,rows,false)
   const d=release(p,q,p.f===101?[0,2,6][p.slot]:0)
   const a=[],vertical=[]
   for(let y=p.row-4;y<=p.row+4;++y)for(let x=p.col-4;x<=p.col+4;++x){
      if(y<0||x<0||x>=308||y>=308)continue
      const b=rows.byCell.get(308*y+x)
      if(!b||b===p)continue
      const dist=hypot(p.x-b.x,p.y-b.y)
      if(dist>range+b.r+.024)continue
      a.push(b.id)
      if(b.bands.some(([l,h,r])=>b.z+h*b.s+.024>=p.z+4.2*p.s-.024&&
             b.z+l*b.s-.024<=p.z+p.h+.024&&dist<=r*b.s+.024+range))vertical.push(b.id)
   }
   candidates.set(p.id,{p,test,radius,limit,release:d.why,all:a.length,slab:vertical.length})
 }
 return candidates
}
function summariseWide(candidates,sites,span=12){
 const sample=[...candidates.values()].filter(t=>!sites||sites.some(p=>hypot(p.x-t.p.x,p.y-t.p.y)<=span))
 const tally={}
 for(const t of sample){
   const k=t.test
   tally[k]=(tally[k]??0)+1
 }
 const fits=sample.filter(t=>t.test==='check')
 const full=fits.filter(t=>!t.all),level=fits.filter(t=>!t.slab)
 return {n:sample.length,tally,full:full.length,level:level.length,open:fits.filter(t=>t.release==='use').length,
   eligible:level.filter(t=>t.release==='use').length}
}

function shapes(header){
 const forms=new Map()
 for (const [,name,body] of header.matchAll(/inline constexpr Part (\w+)\[\]=\{([^;]+)\};/g)){
   const pts=[...body.matchAll(/\{([^}]+)\}/g)].map(m=>m[1].split(',').map(Number))
   forms.set(name,pts)
 }
 requireThat([...forms.values()].map(t=>t.length).join()==='293,534,313,85','A100 profiles')
 return forms
}
function limbRules(rows,list,header,sites){
 const all=shapes(header),out=[]
 for(const v of list.values()){
   const p=v.p
   if(sites&&!sites.some(q=>hypot(q.x-p.x,q.y-p.y)<=12))continue
   const neighbours=[]
   for(let y=p.row-4;y<=p.row+4;++y)for(let x=p.col-4;x<=p.col+4;++x){
      if(y<0||x<0||x>=308||y>=308)continue
      const b=rows.byCell.get(308*y+x)
      if(!b||b===p)continue
      if(hypot(p.x-b.x,p.y-b.y)<=v.radius+b.r+.048)neighbours.push(b)
   }
   const cs=cos(DEG*p.yaw),sn=sin(DEG*p.yaw)
   const pts=all.get(p.mesh.split('_').at(-1))
   const parts=pts.map(([a,b,r,l,h])=>[p.x+p.s*(cs*a-sn*b),p.y+p.s*(sn*a+cs*b),p.s*r,p.z+p.s*l,p.z+p.s*h])
   const hard=[],band=[]
   for(const t of neighbours){
     let enc=false,narrow=false
     for(const [x,y,r,l,h] of parts){
       const dist=sqrt((t.x-x)**2+(t.y-y)**2)-r-.048
       if(dist>t.r)continue
       enc=true
       if(t.bands.some(([lo,hi,d])=>dist<=d*t.s&&h+.048>=t.z+lo*t.s&&l-.048<=t.z+hi*t.s)){
         narrow=true;break
       }
     }
     if(enc)hard.push(t.id)
     if(narrow)band.push(t.id)
   }
   out.push({id:p.id,f:p.f,gate:v.test,x:p.x,y:p.y,slot:p.slot,
     all:v.all,strict:hard.length,bands:band.length,release:v.release})
 }
 return out
}


function observed(rows,grid,decisions,list){
 return recorded.map(pose=>{
    const e=walk(grid,rows,decisions,pose)
    const {name,x,y,eye}=e
    const mayReach=[],top=[]
    for(const [id,v] of list){
       const t=v.p
       const dist=hypot(t.x-x,t.y-y),cone=max(0,t.z+t.h-eye)*Math.tan(25*DEG)
       if(dist>v.radius+cone+.024)continue
       const item={id,f:t.f,dist:+dist.toFixed(3),gate:v.test,prior:v.slab}
       mayReach.push(item)
       if(dist>t.r&&dist<=v.radius)top.push(item)
    }
    const closest=min(...rows.trees.filter(t=>t.body).map(t=>hypot(t.x-x,t.y-y)))
    return {name,x,y,eye,closest,top,mayReach,zenith:e.zenith.hit,up:e.cone.counts.outside?.[3]??0,
       released:e.cone.released,all:e.cone.allSpruce,
       level:e.horizon.map(t=>[t.middle,t.reaches5,t.straightProxyOnly[1],t.counts.terrain?.[1]??0])}
 })
}

function angles(rows,g){
 const {p,radius}=g
 const near=rows.trees.filter(t=>t!==p&&hypot(t.x-p.x,t.y-p.y)<=radius+t.r+.048)
 const tube=.60*p.s
 const valid=[]
 for(let i=0;i<72;i++){
    const u=cos(DEG*(p.yaw+5*i)),v=sin(DEG*(p.yaw+5*i))
    if(near.every(t=>{
       const x=t.x-p.x,y=t.y-p.y
       const d=min(radius-tube,max(p.r,x*u+y*v))
       return hypot(x-d*u,y-d*v)>t.r+.048+tube
    }))valid.push(5*i)
 }
 const runs=[]
 for(const n of valid){
   if(!runs.length||n!==runs.at(-1)[1]+5)runs.push([n,n])
   else runs.at(-1)[1]=n
 }
 if(runs.length>1&&runs[0][0]===0&&runs.at(-1)[1]===355)runs[0][0]=runs.pop()[0]-360
 return {id:p.id,mesh:p.mesh,yaw:p.yaw,runs}
}
function selectedArcs(rows,list){
 const selected=paths.flatMap(centres)
 return [...list.values()].filter(v=>v.test==='check'&&selected.some(t=>hypot(t.x-v.p.x,t.y-v.p.y)<=12))
   .map(g=>angles(rows,g))
}
function table(arcs){
 return 'ID,Mesh,YawDeg,StartDeg,EndDeg\n'+arcs.flatMap(t=>t.runs.map(q=>[t.id,t.mesh,t.yaw,...q].join(','))).join('\n')+'\n'
}

function clusterTest(rows,prior){
 const cells=new Map()
 function block(x,y,r,kind){
    if(!(r>0&&Number.isFinite(x+y+r)))throw Error('bad radius')
    for(let j=floor((y-r-1)/8);j<=floor((y+r+1)/8);++j)
    for(let i=floor((x-r-1)/8);i<=floor((x+r+1)/8);++i){
      const k=i+1024*j
      if(!cells.has(k))cells.set(k,[])
      cells.get(k).push({x,y,r,kind})
    }
 }
 for(const q of rows.trees)block(q.x,q.y,q.r,'canopy')
 for(const q of rows.young)block(q.x,q.y,q.r+.075,'middle')
 for(const l of prior.trim().split(/\r?\n/))block(...l.split(',').map(Number),'floor')
 const accepted=[],reasons={},firsts={}
 let valid=0
 for(const [i,q] of rows.young.entries()){
    if(q.f===112)continue
    let win=false
    for(let k=0;k<8;k++){
       const draw=n=>(hash(q.id^Math.imul(0x9e3779b9,8*k+n)^0x561ce451)>>>8)/16777216
       const theta=2*PI*(hash(q.id^0x3c8ba524)>>>8)/16777216+2.39996323*k
       const distance=2.20+.80*draw(0)
       const u=cos(theta),v=sin(theta)
       let reason='free'
       const shoots=[0,1].map(t=>{
         const sign=t?1:-1,side=sign*(.78+.16*draw(1+t)),d=distance+sign*.11
         const snap=x=>Math.sign(x)*Math.round(abs(x)*1000)*.001
         const x=snap(q.x+u*d-v*side),y=snap(q.y+v*d+u*side)
         const s=snap((t?.914:.998)+.052*draw(3+t))
         const edge=.6*s+.075
         if(hypot(x,y)<=6.71+edge||(x>=-edge&&x<=68+edge&&abs(y)<=3.55+edge)||
           (x>=43-edge&&x<=61+edge&&y>=-edge&&y<=7+edge))reason='corridor'
         if(reason==='free')for(const c of cells.get(floor(x/8)+1024*floor(y/8))??[]){
           if((x-c.x)**2+(y-c.y)**2<=(edge+c.r)**2){reason=c.kind;break}
         }
         return {x,y,s,edge}
       })
       if(reason==='free')++valid
       reasons[reason]=(reasons[reason]??0)+1
       if(win)continue
       firsts[reason]=(firsts[reason]??0)+1
       if(reason!=='free')continue
       win=true
       accepted.push({parent:q.id,f:q.f,i,k,shoots})
       for(const p of shoots)block(p.x,p.y,p.edge,'new')
    }
 }
 return {reasons,firsts,n:accepted.length,valid,accepted}
}

const list=testWide(rows,grid,csv),survivors=limbRules(rows,list,limbs,null)
const arcs=selectedArcs(rows,list)
const check=survivors.filter(q=>q.gate==='check')
const count=group=>[group.length,...['all','strict','bands'].map(field=>group.filter(t=>!t[field]).length)]
const walks=paths.map(path=>{
  const near=centres(path)
  const local=check.filter(p=>near.some(t=>hypot(t.x-p.x,t.y-p.y)<=12))
  return [path[0],...count(local)]
})
const eyes=observed(rows,grid,decisions,list).map(({name,up,closest,level})=>({name,up,closest,level}))
const clusters=clusterTest(rows,prior)
const lower=lowTest({rows,grid,prior,wood,clusters,footprint,ground,ray,recorded,hash,requireThat})
const fir=clusters.accepted.filter(c=>c.f===111).length
requireThat(table(arcs).trim()===expected.replace(/\r/g,'').trim(),'changed directions')
requireThat(eyes.map(e=>e.up).join()==='0,0,0,0,0,268,178,0,47,288','overhead bounds')
requireThat(count(check).join()==='4243,4,7,10'&&walks.every(q=>q[3]===0),'wide envelopes')
requireThat(fir===112&&clusters.n===143,'pair control')
return {lower,totals:summariseWide(list),whole:count(check),walks,eyes,arcs:arcs.length,pairs:clusters.n,fir,firsts:clusters.firsts}
}
