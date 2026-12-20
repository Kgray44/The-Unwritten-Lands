// Wildwood 204 editor only. Run from Core root. No generation, no visibility credit for a bound.
import {readFileSync} from 'node:fs'
import {createHash} from 'node:crypto'
const requireThat=(ok,message)=>{if(!ok)throw Error(message)}
const {min,max,hypot,cos,sin,PI,sqrt,floor,abs}=Math
const ramp=(a,b,x)=>{const t=min(1,max(0,(x-a)/(b-a)));return t*t*(3-2*t)}
function hash(x){
 x=Math.imul(x^(x>>>16),0x7feb352d)
 x=Math.imul(x^(x>>>15),0x846ca68b)
 return (x^(x>>>16))>>>0
}
function broad(id,f){
 return [202,203,302].includes(f)?hash(hash(id^204)^hash(f))%(f===203?2:3):0
}
function spire(id,exposure,maturity){
 const k=hash(id^hash(204)^0x36ef8775)
 const e=Math.round(256*ramp(.15,.47,exposure)),a=Math.round(256*maturity)
 if((k&65535)*100>=(25600-12*256-33*e-16*a)*256)return 2
 return (k>>>16)*100<(20*256+20*(256-e)+36*a)*256?1:0
}
function profiles(source){
 const shapes=new Map(),names=new Map()
 for(const [,name,body] of source.matchAll(/inline constexpr Band (\w+)\[\]=\{([^;]+)\};/g)){
   shapes.set(name,Array.from(body.matchAll(/\{([-.0-9]+),([-.0-9]+),([-.0-9]+)\}/g),x=>x.slice(1).map(Number)))
 }
 for(const [,code,mesh,key,slot,bank] of source.matchAll(/\{(\d+),"(\w+)",[^,\n]+,[^,\n]+,(\w+),(\d+),(true|false)\}/g)){
   const bands=shapes.get(key)
   requireThat(bands?.length,'no bands '+mesh)
   names.set([code,slot,bank].join(),{mesh,bands})
 }
 return names
}
function roster(source,lower,tables){
 const heights={101:11.24,102:9.94,103:8.64,201:2.20,202:11.95,203:10.15,301:2.81,302:14.11}
 const initial=14695981039346656037n
 const fold=(h,n)=>BigInt.asUintN(64,(h^BigInt(n))*1099511628211n)
 const word=new DataView(new ArrayBuffer(8))
 const bits=x=>{word.setFloat64(0,x);return word.getBigUint64(0)}
 const csv=s=>s.trim().split(/\r?\n/).slice(1).map(line=>line.split(',').map(Number))
 let identity=initial,seal=initial,late=initial,last=0
 const sizes=[0,0,0,0,0,0],byCell=new Map()
 const trees=csv(source).map(([id,f,x,y,z,s,yaw,original,slope,grade,e,m,r,foot,body])=>{
   const col=(id&65535)-1,row=((id>>>16)&65535)-1
   requireThat(id>last&&floor(id/4294967296)===204&&col>=0&&col<308&&row>=0&&row<308,'ordering')
   last=id
   identity=fold(fold(identity,id),4*f+broad(id,f))
   const slot=f===101?spire(id,e,m):slope?0:broad(id,f)
   if(f===101)++sizes[3*slope+slot]
   const entry=tables.get([f,slot,!!slope&&f!==101].join())
   requireThat(entry&&heights[f]&&r<=4.4*1.06,'form '+f)
   const tree={id,f,x,y,z,s,yaw,e,m,r,h:heights[f]*s,slot,slope,col,row,body,...entry}
   byCell.set(col+row*308,tree)
   return tree
 })
 for(let i=trees.length-1;i>=0;--i){
   const p=trees[i]
   seal=fold(fold(seal,p.id),p.f)
   for(const v of [p.x,p.y,p.z,p.s,p.yaw])seal=fold(seal,bits(v))
 }
 requireThat(seal===0x7a44f0a524e30890n&&identity===0x2f28620e5b94821dn,'unmatched editor identity')
 requireThat(byCell.size===8922&&sizes.join()==='399,396,388,1327,1524,1468','unmatched display groups '+sizes)
 const ids=new Set(trees.map(p=>p.id))
 const young=csv(lower).map(([id,parent,f,x,y,z,yaw,s,root,r])=>{
   late=fold(fold(late,id),f)
   const entry=tables.get([f,0,false].join())
   requireThat(entry&&ids.has(parent)&&[111,112,311].includes(f),'unmatched young parent')
   return {id,f,x,y,z,s,yaw,r,juvenile:true,...entry}
 })
 requireThat(young.length===262&&late===0xbda509262bc5c533n,'unmatched middle layer '+late.toString(16))
 return {trees,young,byCell,sizes}
}
// Independent reference uses distances to actual samples and perpendicular to the axis.
function cues(p,trees){
 const light=Array(8).fill(1),free=Array(8).fill(1)
 for(const q of trees){
   if(q===p)continue
   const x=q.x-p.x,y=q.y-p.y,b=q.r,r=p.r
   const overlap=ramp(.30*p.h,.78*p.h,q.z+q.h-p.z)
   const weight=overlap*([201,301].includes(q.f)?.19:q.f===101?.73:1)*
        (q.f===103?.49:q.f<200?.89:q.f===302?.69:.81)
   if(!overlap)continue
   for(let j=0;j<8;++j){
     const u=cos(j*PI/4),v=sin(j*PI/4),a=u*x+v*y,side=v*x-u*y
     const shade=t=>1-ramp(.04*b*b,1.56*b*b,(x-t*u)**2+(y-t*v)**2)
     light[j]*=1-weight*(shade(r)+shade(r+1.50))/2
     if(abs(side)>b)continue
     const half=sqrt(b*b-side*side)
     if(a+half<=0)continue
     free[j]=min(free[j],1-overlap*(1-min(1,max(0,(a-half-.4*r)/(.6*r+2.8)))))
   }
 }
 return [...light,...free]
}
function compare(p,{byCell,trees},verify=true){
 const halo=[]
 for(let j=max(0,p.row-4);j<=min(307,p.row+4);++j)
 for(let i=max(0,p.col-4);i<=min(307,p.col+4);++i){
    const q=byCell.get(j*308+i)
    if(q&&hypot(q.x-p.x,q.y-p.y)<=q.r+2.8+p.r)halo.push(q)
 }
 const narrow=cues(p,halo),wide=!verify?narrow:cues(p,trees.filter(q=>hypot(q.x-p.x,q.y-p.y)<32))
 requireThat(narrow.every((x,i)=>x===wide[i]&&x>=0&&x<=1),'missed parent')
 return {id:p.id,slot:p.slot,slope:p.slope,light:narrow.slice(0,8),free:narrow.slice(8)}
}

function release(p,q,offset=[0,2,6][p.slot]){
 const sector=(floor((p.yaw+382.5)/45)+offset)%8
 const w=q.light.map((x,i)=>x*(.40+.60*q.free[i]))
 const side=j=>.50*w[j]+.25*(w[(j+7)%8]+w[(j+1)%8])
 const facing=side(sector),rear=side((sector+4)%8),value=facing*(.69+.31*p.m)*(1-.27*p.e)
 const slack=min(value-.32,facing+.14-rear,q.free[sector]-.16)
 const why=value<.32?'response':facing+.14<rear?'rear':q.free[sector]<.16?'space':'use'
 return {sector,facing,rear,value,slack,why}
}
function selection(rows){
 const counts=Array(6).fill(0),checks={},examples=[],decisions=new Map()
 let minMargin=1,narrowId=0,tested=0,stamp=14695981039346656037n
 for(const p of rows.trees){
   if(p.f!==101)continue
   const verify=decisions.size%101===0||[876183290026,876183224498].includes(p.id)
   const q=compare(p,rows,verify)
   const d=release(p,q)
   decisions.set(p.id,d)
   if(verify)++tested
   if(abs(d.slack)<minMargin){minMargin=abs(d.slack);narrowId=p.id}
   checks[d.why]=(checks[d.why]??0)+1
   if(d.why==='use'){
      ++counts[p.slot+3*p.slope]
      stamp=BigInt.asUintN(64,(stamp^BigInt(p.id))*1099511628211n)
   }
   if([876183290026,876183224498].includes(p.id))examples.push({...q,...d})
 }
 return {counts,checks,tested,minMargin,narrowId,stamp:stamp.toString(16),examples,decisions}
}

function broadSelections(rows){
 const list={}
 for(const [label,f,slot,side] of [['Pillar',302,1,0],['Vault',202,0,2]]){
   let stamp=14695981039346656037n,key=stamp
   const add=(h,id)=>BigInt.asUintN(64,(h^BigInt(id))*1099511628211n)
   const all=[],selected=[]
   for(const [index,p] of rows.trees.entries()){
     if(p.slope||p.f!==f||p.slot!==slot)continue
     const q=compare(p,rows)
     const d=release(p,q,side)
     stamp=add(stamp,p.id)
     if(d.why==='use'){key=add(key,p.id);selected.push(p.id)}
     all.push({index,ordinal:all.length,id:p.id,...d})
   }
   list[label]={count:all.length,all,selected,stamp:stamp.toString(16),key:key.toString(16)}
 }
 return list
}

function ground(grid,x,y){
 const i=floor(x/4),j=floor(y/4),a=x/4-i,b=y/4-j,k=(j+128)*257+i+128
 return .01*(a+b<=1?grid[k]*(1-a-b)+grid[k+1]*a+grid[k+257]*b:
     grid[k+258]*(a+b-1)+grid[k+1]*(1-b)+grid[k+257]*(1-a))
}
// Every affine interval of the archived 4 m bed, both triangle orientations.
function bed(grid,x,y,z,u,v,w){
 const cuts=[60]
 for(const [p,s] of [[x,u],[y,v],[x+y,u+v]]){
    if(abs(s)<1e-12)continue
    for(let i=floor(min(p,p+60*s)/4)+1;4*i<max(p,p+60*s);++i)cuts.push((4*i-p)/s)
 }
 let last=0,gap=z-ground(grid,x,y)
 requireThat(gap>0,'eye under ground')
 for(const t of cuts.sort((a,b)=>a-b)){
    const now=z+t*w-ground(grid,x+u*t,y+v*t)
    if(now<=0)return last+(t-last)*gap/(gap-now)
    last=t;gap=now
 }
 return Infinity
}
const DEG=PI/180
function ray(grid,nearby,decisions,x,y,z,yaw,pitch){
 const u=cos(yaw)*cos(pitch),v=sin(yaw)*cos(pitch),w=sin(pitch),len=u*u+v*v
 const soil=bed(grid,x,y,z,u,v,w)
 let cause=soil<=60?'terrain':'outside',d=soil,hit=null,trunk=Infinity,tree=Infinity
 const potential=[],selected=[]
 for(const p of nearby){
   const dx=p.x-x,dy=p.y-y,side=u*dy-v*dx
   if(len>1e-15&&side*side>len*p.r*p.r)continue
   function enter(dx,dy,r,lo,hi){
     let start=0,end=60
     if(w>0){start=max(start,(lo-z)/w);end=min(end,(hi-z)/w)}
     else if(z<lo||z>hi)return Infinity
     if(start>end)return Infinity
     if(len<1e-15)return dx*dx+dy*dy<=r*r?start:Infinity
     const at=u*dx+v*dy,disc=len*r*r-(u*dy-v*dx)**2
     if(disc<0)return Infinity
     const half=sqrt(disc)
     start=max(start,(at-half)/len)
     return start<=min(end,(at+half)/len)?start:Infinity
   }
   const s=p.s
   if(p.f===101&&enter(dx,dy,p.r,p.z-.85*s,p.z+11.24*s)<min(soil,60)){
     potential.push(p.id)
     if(decisions.get(p.id).why==='use')selected.push(p.id)
   }
   if(p.body){
      const angle=p.yaw*DEG,c=cos(angle),h=sin(angle)
      // Central straight cylinder only, independent of enclosing crown slabs.
      const t=enter(dx+s*(.04*c+.02*h),dy+s*(.04*h-.02*c),.16*s,
                    p.z+(1.99-2.335+.16)*s,p.z+(1.99+2.335-.16)*s)
      trunk=min(trunk,t)
   }
   for(const [lo,hi,r] of p.bands){
     const t=enter(dx,dy,r*s,p.z+lo*s,p.z+hi*s)
     tree=min(tree,t)
     if(t<d){
       cause=p.juvenile?'midstory':p.body?'adultEnvelope':'sapling'
       hit=p.id;d=t
     }
   }
 }
 return {cause,d,hit,tree,trunk,soil,potential,selected}
}
function summary(a){
 const counts={},n=a.length
 const band=t=>t<5?0:t<20?1:t<=60?2:3
 for(const p of a)++(counts[p.cause]??=[0,0,0,0])[band(p.d)]
 const count=key=>a.filter(p=>p[key].length>0).length
 const reaches5=a.filter(p=>p.d>=5).length
 const middle=a.filter(p=>p.d>=5&&p.d<20).length
 const independent=label=>[0,1,2,3].map(j=>a.filter(p=>band(p[label])===j).length)
 return {n,counts,reaches5,middle,conditional:reaches5?middle/reaches5:null,
   soilOnly:independent('soil'),straightProxyOnly:independent('trunk'),parentBandsOnly:independent('tree'),
   allSpruce:count('potential'),released:count('selected')}
}
// The poses are logged witnesses only. Neither generation nor selection receives them.
const poses=[
 ['04',24.621768,-.006643,11.666793],
 ['09',47.848045,-.055401,8.746957],
 ['mixed',-250.625,-249.875],['dense',109.375,-125.875],['open',-94.625,142.125]
]
function walk(grid,rows,decisions,pose){
 const [name,x,y,eye]=pose,g=ground(grid,x,y),native=eye??g+1.60
 const nearby=rows.trees.concat(rows.young).filter(t=>hypot(t.x-x,t.y-y)<=60+t.r)
 const at=(az,elevation,z=native)=>ray(grid,nearby,decisions,x,y,z,az*DEG,elevation*DEG)
 const ring=(el,z)=>Array.from({length:72},(_,i)=>at(5*i,el,z))
 const horizon=[.45,1.60,3].map(h=>summary(ring(0,g+h)))
 const up60=summary(ring(60,g+1.6)),zenith=at(0,90,g+1.6)
 const skirt=rows.trees.filter(t=>t.f===101).map(t=>({
   id:t.id,miss:hypot(x-t.x,y-t.y)-t.r-.024-max(0,t.z+t.h+.024-native)*Math.tan(25*DEG)
 })).sort((a,b)=>a.miss-b.miss)
 const cone=Array.from({length:4},(_,j)=>ring(90-Math.acos(1-(1-cos(25*DEG))*(j+.5)/4)/DEG)).flat()
 const sun=at(-48,24)
 const idList=(rays,k)=>Array.from(new Set(rays.flatMap(p=>p[k]))).sort((a,b)=>a-b)
 return {name,x,y,g,eye:native,nearestSpruce:skirt[0],spruceInside:skirt.filter(q=>q.miss<=0).map(q=>q.id),shaft:shaft(grid,rows,decisions,pose),horizon,up60,zenith,eyeHorizon:summary(ring(0)),sun,
         cone:summary(cone),coneIds:idList(cone,'potential'),releaseIds:idList(cone,'selected')}
}

function shaft(grid,rows,decisions,[name,x,y,z]){
 if(name!=='04'&&name!=='09')return []
 const yaw=(name==='04'?0:-23)*DEG,pitch=name==='04'?Math.asin(-.000294):9.06758*DEG
 return [2,5,10,15].map(offset=>{
   const x0=x+offset*cos(yaw)*cos(pitch),y0=y+offset*sin(yaw)*cos(pitch),z0=z+offset*sin(pitch)
   const local=rows.trees.concat(rows.young).filter(p=>hypot(x0-p.x,y0-p.y)<=60+p.r)
   if(z0<=ground(grid,x0,y0))return {offset,under:true}
   const r=ray(grid,local,decisions,x0,y0,z0,-48*DEG,24*DEG)
   return {offset,first:r.hit,eligible:r.selected,potential:r.potential}
 })
}

function checks(grid,rows,selected,reports){
 const {counts,checks,stamp,tested,decisions}=selected
 requireThat(counts.join()==='26,25,23,150,163,166'&&stamp==='e77b63bef4cffdaf','selection')
 requireThat(checks.response===4833&&checks.rear===50&&checks.space===66&&tested===57,'refusals')
 requireThat(decisions.get(876183224498).why==='response','retained saddle')
 requireThat(decisions.get(876183290022).why==='use','released drape')
 const [a,b]=reports
 requireThat(abs(a.nearestSpruce.miss-1.35728579)<1e-6&&!a.coneIds.length,'04 overhead control')
 requireThat(a.sun.hit===876183355556&&a.shaft[1].eligible.join()==='876183290022','04 directional')
 requireThat(b.spruceInside.join()==='876183355561,876183290026'&&b.releaseIds.length===2,'09 overhead')
 requireThat(b.shaft.every(v=>v.eligible.length===0),'09 shaft')
 for(const [i,v] of reports.entries()){
    if(i>=2)requireThat(abs(v.g-[20.96625,10.23625,53.15][i-2])<1e-7,'wrong bed')
    for(const t of [...v.horizon,v.up60,v.eyeHorizon,v.cone]){
      const hits=Object.values(t.counts).flat().reduce((x,y)=>x+y,0)
      requireThat(hits===t.n&&t.middle<=t.reaches5&&t.released<=t.allSpruce,'missing bearings')
    }
 }
 // Missing neighbour must be observable against the 32 m reference.
 const p=rows.trees.find(p=>p.id===876183290026)
 const empty={...rows,byCell:new Map([[p.row*308+p.col,p]])}
 let rejected=false
 try{compare(p,empty)}catch(e){rejected=e.message==='missed parent'}
 requireThat(rejected,'undetected absent neighbours')
 requireThat(grid.length===66049&&a.horizon[1].middle===63&&b.horizon[1].middle===68,'horizon')
}


// The 168Up and 168Bare recordings are forward views, one frame later than Walk.
// Each separating plane supports the infinite angular cone. Positive margin
// proves exclusion against an enclosing cylinder; a miss proves nothing.
function sunlight(rows,decisions,families){
 const named=[['Up04',24.802833,-.013759,11.641111],['Up09',47.847916,-.055346,8.746777]]
 const az=-48*DEG,el=24*DEG
 const axis=[cos(el)*cos(az),cos(el)*sin(az),sin(el)]
 const east=[-sin(az),cos(az),0],up=[-sin(el)*cos(az),-sin(el)*sin(az),cos(el)]
 const admitted=new Set([...families.Pillar.selected,...families.Vault.selected])
 const subset=rows.trees.filter(p=>decisions.get(p.id)?.why==='use'||admitted.has(p.id))
 return named.map(([name,x,y,z])=>{
   const proof=angle=>{
     const a=angle*DEG
     const planes=Array.from({length:96},(_,i)=>axis.map((s,k)=>
        cos(a)*(cos(i*PI/48)*east[k]+sin(i*PI/48)*up[k])-sin(a)*s))
     const margins=subset.map(p=>{
       let best=-Infinity
       for(const [u,v,w] of planes){
         const h=w>=0?-.85*p.s-.024:p.h+.024
         best=max(best,u*(p.x-x)+v*(p.y-y)+w*(p.z+h-z)-(p.r+.024)*hypot(u,v))
       }
       return {id:p.id,best}
     }).sort((a,b)=>a.best-b.best)
     return {closest:margins[0],possible:margins.filter(t=>t.best<=0).map(t=>t.id)}
   }
   const zenith=subset.map(p=>({id:p.id,miss:hypot(x-p.x,y-p.y)-p.r-.024-
      max(0,p.z+p.h+.024-z)*Math.tan(25*DEG)})).sort((a,b)=>a.miss-b.miss)
   return {name,rows:subset.length,disk:proof(.53570/2),five:proof(5),
           top:zenith.filter(p=>p.miss<=0),nearest101:zenith.find(p=>decisions.has(p.id))}
 })
}

const base=process.argv[2]+'/WildwoodMixed'
function archive(ext,sha){
 const file=readFileSync(base+ext)
 requireThat(createHash('sha256').update(file).digest('hex')===sha,'archive mismatch '+ext)
 return file
}
const csv=archive('.csv','22dc23bb97facbdc65c81907c3b8b27b18f2ed8acb1670d281c7118309684db9')
const lower=archive('Late.csv','8df8b9d7afba6047e48176ed82b01bea83bf77852e0e9c81a70f7bc2fbee1e33')
const bedCm=archive('Cm.bin','eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752')
const grid=Int32Array.from({length:66049},(_,i)=>bedCm.readInt32LE(4*i))
const file=name=>readFileSync('Source/UnwrittenLands/Verdant/Arbor/'+name+'.h','utf8')
const rows=roster(csv.toString(),lower.toString(),profiles(file('CrownBands')+'\n'+file('YoungBands')))
const selected=selection(rows),{decisions,...receipt}=selected
const reports=poses.map(p=>walk(grid,rows,decisions,p))
checks(grid,rows,selected,reports)
const families=broadSelections(rows)
requireThat(families.Pillar.count===150&&families.Pillar.stamp==='83e473cadabf4569'&&
    families.Pillar.key==='615d3e299604c160'&&families.Pillar.selected.length===12,'Pillar family')
requireThat(families.Vault.count===99&&families.Vault.stamp==='1b2e93868edc9ebe'&&
    families.Vault.key==='2522c127cb4acc07'&&families.Vault.selected.length===9,'Vault family')
requireThat(families.Pillar.all[66].id===876183355556&&families.Pillar.all[72].id===876183617697&&
    families.Vault.all[63].id===876183552163,'original order')
const scopes=sunlight(rows,decisions,families)
requireThat(scopes[0].rows===574&&scopes[0].five.possible.join()==='876183355556,876183290022','up04 light')
requireThat(scopes[1].disk.closest.best>.658&&scopes[1].five.closest.best>.034,'up09 light')
const compact=({all,...group})=>group
console.log(JSON.stringify({receipt,reports,scopes,Pillar:compact(families.Pillar),Vault:compact(families.Vault)},null,2))
if(process.argv.includes('--ids'))for(const [id,d] of decisions)console.log(id,d.why,d.sector,d.value)
if(process.argv.includes('--contest')){
 const {contest}=await import('./CrownContest.mjs')
 const {screen}=await import('./ContestWalk.mjs')
 const {recorded}=await import('./LivingForks.mjs')
 const {report,paired}=screen({grid,ground,ray,summary,requireThat,poses,station:recorded,rows,
   verbose:process.argv.includes('--stations')})
 const groups=contest({rows,branch:file('BranchBands'),support:file('BranchSupport'),report,hash,requireThat})
 console.log(JSON.stringify({groups,walks:paired()}))
}
if(process.argv.includes('--forks')){
 const {forkCheck}=await import('./LivingForks.mjs')
 const prior=archive('Floor.csv','c9d9fe259a2e406f160f6a1829032c17c7275b2945079bab1e7a99b13fd210d7')
 const expected=readFileSync(new URL('./ForkArc.csv',import.meta.url),'utf8')
 const {lowTest}=await import('./LivingGround.mjs')
 const wood=archive('Wood.csv','4857d4980687429f44dcb8e14b42e286f203e0e83f0fc48ece92c7f8f1203c25').toString()
 console.log(JSON.stringify(forkCheck({rows,grid,csv:csv.toString(),decisions,compare,release,ground,ray,wood,lowTest,
   walk,hash,requireThat,limbs:file('OpenLimbs'),prior:prior.toString().trim().split(/\r?\n/).slice(1).join('\n'),expected})))
}

if(process.argv.includes('--interlock')||process.argv.includes('--interlock-check')){
 const {recover,shared,changes,readerTest}=await import('./InterlockRead.mjs')
 const {diagnostic}=await import('./ContestWalk.mjs')
 const {recorded,footprint}=await import('./LivingForks.mjs')
 const fields={ground,footprint,tables:profiles(file('CrownBands')+'\n'+file('YoungBands')),hash,broad,spire}
 const {review,reviewTest}=await import('./CrownContest.mjs')
 const controls={branch:file('BranchBands'),support:file('BranchSupport'),hash,requireThat}
 if(process.argv.includes('--interlock-check'))console.log(JSON.stringify({
   files:readerTest({...fields,rows,grid}),pairs:reviewTest({...controls,rows})}))
 if(process.argv.includes('--interlock')){
  const start=process.argv.indexOf('--interlock')+1
  const wild=recover({...fields,text:readFileSync(process.argv[start],'utf8'),digest:'845b1ddb',grid})
  let ridge
  if(process.argv[start+1]&&!process.argv[start+1].startsWith('--')){
    const input=readFileSync(process.argv[2]+'/RidgeMixedCm.bin')
    requireThat(createHash('sha256').update(input).digest('hex')===
       '04c2933fc2344a21c81c37730f0907a3bfdbf064031b9b3619afefae91d16c07','Ridge bed mismatch')
    const land=Int32Array.from({length:66049},(_,i)=>input.readInt32LE(4*i))
    ridge=recover({...fields,text:readFileSync(process.argv[start+1],'utf8'),digest:'cdc194a5',grid:land})
  }
  for(const arm of [...wild,...(ridge??[])])review({...controls,arm})
  const probe={grid,ground,ray,summary,requireThat,poses,station:recorded}
  console.log(JSON.stringify({wild:changes(wild),ridge:ridge?changes(ridge):undefined,
     pair:wild.map(({trees,...arm},i)=>({
     ...arm,whole:ridge?shared(wild[i],ridge[i]):undefined,
     walk:diagnostic({...probe,trees},process.argv.includes('--stations'))
  }))}))
 }
}
