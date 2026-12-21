// Only reads complete, detached V3_INTERLOCK_ROWS receipts from Core.
// Every accepted data set ends in the deliberately failed packed check.
const rules=['5633433700000001','5633433700000005']
const check=(ok,label)=>{if(!ok)throw Error('Interlock '+label)}
function stamp(trees){
 const buf=new DataView(new ArrayBuffer(8))
 let h=14695981039346656037n
 const fold=n=>{h=BigInt.asUintN(64,(h^BigInt(n))*1099511628211n)}
 for(let i=trees.length-1;i>=0;i--){
   const p=trees[i]
   fold(p.id);fold(p.f)
   for(const value of [p.x,p.y,p.z,p.s,p.yaw]){
     buf.setFloat64(0,value)
     fold(buf.getBigUint64(0))
   }
 }
 return h.toString(16).padStart(16,'0')
}
function displays(key,claims,rule,trees){
 let h=BigInt('0x'+key)^BigInt('0x'+claims)^BigInt('0x'+rule)
 const buf=new DataView(new ArrayBuffer(8))
 const fold=n=>{h=BigInt.asUintN(64,(h^BigInt(n))*1099511628211n)}
 for(const p of trees){
    fold(p.id);fold(p.parent);fold(p.slope)
    for(const n of [p.e,p.m]){
       buf.setFloat64(0,n)
       fold(buf.getBigUint64(0))
    }
    fold(p.mesh.length)
    for(const c of p.mesh)fold(c.charCodeAt(0))
 }
 return h.toString(16).padStart(16,'0')
}
const catalogue={101:[2.91,11.24],102:[3.86,9.94],103:[3.27,8.64],201:[1.37,2.20],
                 202:[3.75,11.95],203:[4.40,10.15],301:[1.85,2.81],302:[4.25,14.11]}
export function recover({text,digest,grid,ground,tables,hash,broad,spire,footprint}){
 const ridge=digest==='cdc194a5'
 check(ridge||digest==='845b1ddb','terrain')
 const seed=ridge?hash(204^0x54530116^0xcdc194a5^0xbd39ac67):204
 const unit=(i,j,k)=>(hash(hash(seed^Math.imul(k,0x85ebca6b))^Math.imul(i,0x9e3779b9)^
      Math.imul(j,0xb5297a4d))>>>8)/16777216
 const results=[]
 let pending
 const path=approaches(grid,ground,footprint)
 for(const line of text.trim().split(/\r?\n/)){
   if(line.startsWith('INTERLOCK ')){
      const m=line.match(/^INTERLOCK terrain=([\da-f]+) rule=([\da-f]+) parents=([\da-f]{16}) adults=(\d+) young=(\d+) slope=(\d+) /)
      check(!pending&&m&&m[1]===digest&&m[2]===rules[results.length],'pair order')
      const end=line.match(/ masks=(\d+) deck=(\d+) claims=([\da-f]{16}) generation=([\da-f]{16}) art=10301 sites=94864$/)
      check(end&&end[4]===m[2]&&BigInt('0x'+end[3])>0n&&
        (!results.length||end[3]===results[0].claims),'wrong trial or different claims')
      const labels='site open lane support prior seedless proxy root spacing structure slot height direction tips'.split(' ')
      const veto=Object.fromEntries(line.split(' ').map(item=>item.split('=')).filter(([name])=>labels.includes(name))
         .map(([name,v])=>[name,Number(v)]))
      check(labels.every(name=>Number.isSafeInteger(veto[name])&&veto[name]>=0)&&
        veto.prior===+end[1]+ +end[2]&&Object.values(veto).reduce((a,b)=>a+b,+m[4]+ +m[5])===94864,'accounting')
      check(/ pairs=\d+\/\d+\/\d+\/0 physical=\d+\/\d+\/0 /.test(line)&&
        (results.length||line.includes(' pairs=0/0/0/0 physical=0/0/0 ')),'unapproved contact')
      const [,pairs,physical]=line.match(/ pairs=([0-9/]+) physical=([0-9/]+) /)
      pending={rule:m[2],pairs,physical,claims:end[3],masks:+end[1],deck:+end[2],veto,snapshot:m[3],adults:+m[4],young:+m[5],slopes:+m[6],trees:[]}
      check(pending.adults>0&&pending.adults+pending.young<=12288,'capacity')
      continue
   }
   if(!line.startsWith('IROW ')&&!line.startsWith('IEND '))continue
   const a=line.split(' ')
   check(pending&&a[1]===digest&&pending.rule===a[2]&&pending.snapshot===a[3],'receipt join')
   const {trees}=pending
   if(a[0]==='IEND'){
     check(a.length===8&&a[4]==='packed_rejected'&&+a[5]===trees.length&&+a[6]===trees.length&&
        trees.length===pending.adults+pending.young&&
        trees.filter(t=>t.body).length===pending.adults&&trees.filter(t=>t.slope).length===pending.slopes&&
        stamp(trees)===pending.snapshot,'sealed population')
     check(a[7]===displays(pending.snapshot,pending.claims,pending.rule,trees),'display inputs')
     pending.display=a[7]
     const byId=new Map(trees.map(q=>[q.id,q]))
     for(const q of trees)if(!q.body){
       const parent=byId.get(q.parent)
       check(parent?.body&&Math.floor(parent.f/100)===Math.floor(q.f/100)&&
          Math.hypot(parent.x-q.x,parent.y-q.y)<10,'juvenile provenance')
     }
     results.push(pending);pending=null
     continue
   }
   check(a.length===16&&a.every(Boolean)&&trees.length<12288,'format')
   const [id,f,x,y,z,s,yaw,e,m,slope,parent]=a.slice(4,15).map(Number)
   check(Number.isSafeInteger(id)&&id>(trees.at(-1)?.id??0)&&Math.floor(id/4294967296)===204&&
         s>=.90&&s<=1.06&&yaw>=0&&yaw<=360&&e>=0&&e<=1&&m>=0&&m<=1&&
         (slope===0||slope===1)&&catalogue[f],'row')
   const i=(id&65535)-155,j=((id>>>16)&65535)-155
   check(i>=-154&&i<154&&j>=-154&&j<154&&
      Math.abs(x-3.08*(i+.04+.92*unit(i,j,14134)))<1e-10&&
      Math.abs(y-3.08*(j+.04+.92*unit(i,j,14135)))<1e-10&&
      Math.abs(ground(grid,x,y)-z)<1e-8,'wrong address')
   const slot=f===101?spire(id,e,m):slope?0:broad(id,f)
   const art=tables.get([f,slot,!!slope&&f!==101].join())
   const mesh=slope&&f===203?'SM_Scaffold_Reach':art?.mesh
   const body=f!==201&&f!==301
   check(art&&mesh===a[15]&&(body?parent===0:Number.isSafeInteger(parent)&&parent>0),'model')
   check(!slope||[101,102,202,203,302].includes(f),'slope')
   const tree={id,f,x,y,z,s,yaw,e,m,r:catalogue[f][0]*s,h:catalogue[f][1]*s,
               slope,slot,body,mesh,bands:art.bands,parent,col:i+154,row:j+154}
   check(!path(tree),'occupied approach '+id)
   trees.push(tree)
 }
 check(!pending&&results.length===rules.length,'incomplete')
 return results
}
export function shared(a,b){
 check(a.rule===b.rule,'different study')
 const coordinates=new Map(a.trees.map(q=>[[q.x,q.y].join(),q.f]))
 let exact=0,same=0
 for(const q of b.trees){
   const left=coordinates.get([q.x,q.y].join())
   if(left){exact++;same+=left===q.f}
 }
 return {exact,same}
}
// A common cell address is not transferable authority. Growth or ancestry
// can change even if identity, coordinates and the catalogue code coincide.
export function changes([a,b]){
 check(a.rule===rules[0]&&b.rule===rules[1]&&a.claims===b.claims,'pair')
 const before=new Map(a.trees.map(p=>[p.id,p]))
 let joined=0,newAdults=0,changed=0,source=0
 for(const q of b.trees){
    const p=before.get(q.id)
    if(!p){joined++;newAdults+=q.body;continue}
    check(p.x===q.x&&p.y===q.y&&p.z===q.z,'shifted stem')
    if(p.parent!==q.parent)source++
    if(['f','mesh','slope','yaw','s','e','m'].some(k=>p[k]!==q[k]))changed++
    before.delete(q.id)
 }
 return {retained:b.trees.length-joined,added:joined,newAdults,lost:before.size,
   lostAdults:[...before.values()].filter(q=>q.body).length,changed,source}
}
// Independent geometric replay for detached fixtures. No elevation-only
// sample here can certify a dry corridor or an authorized crossing.
function approaches(grid,ground,footprint){
 const {max,min,hypot,abs}=Math
 const segs=[]
 for(const [start,end,y,r] of [[0,68,0,3.55],[43,61,3.5,3.5]]){
  for(let a=start;a<end;a+=4){
     const b=min(end,a+4),x=(a+b)/2,z=ground(grid,x,y),r0=(b-a)/2+r+.048
     const {above,below}=footprint(grid,{x,y,z},r0)
     check(z-below>1.2&&Number.isFinite(above),'approach bed')
     segs.push({a,b,y,r,ceiling:z+above+2.35})
  }
 }
 function reserved(q){
  const root=(q.body?1.15:q.f===201?.12:.26)*q.s+.024
  const {x,y}=q
  if(hypot(x,y)<=6.71+root||x>=-root&&x<=68+root&&abs(y)<=3.55+root||x>=43-root&&x<=61+root&&y>=-root&&y<=7+root)return 'lane'
  if(hypot(x,y)<=6.71+q.r+.048+1e-9)return 'opening'
  for(const p of segs){
     const d=hypot(x-min(max(x,p.a),p.b),y-p.y)-p.r-.048-1e-9
     if(d<=root-.024)return 'cap'
     if(d<=q.r&&q.bands.some(([lo,hi,r])=>q.z+lo*q.s<=p.ceiling+.048+1e-9&&d<=r*q.s))return 'branch'
  }
 }
 return reserved
}
// Two synthetic, independent reader fixtures using the existing archive.
// These test the file format only. They are never competition inputs.
export function readerTest({rows,grid,ground,footprint,tables,hash,broad,spire}){
 const input=rows.trees.filter(q=>q.body&&[101,102,103,202,203,302].includes(q.f)).slice(0,16)
 function synthetic(trees,tag='845b1ddb'){
  const key=stamp(trees),slopes=trees.filter(x=>x.slope).length
  return rules.map(rule=>{
   const parent='INTERLOCK terrain='+tag+' rule='+rule+' parents='+key+' adults='+trees.length+' young=0 slope='+slopes+' site='+(94864-trees.length)+
   ' open=0 lane=0 support=0 prior=0 seedless=0 proxy=0 root=0 spacing=0 structure=0 slot=0 height=0 direction=0 tips=0'+
   ' pairs=0/0/0/0 physical=0/0/0 masks=0 deck=0 claims=1234567890abcdef generation='+rule+' art=10301 sites=94864'
   const poses=trees.map(p=>['IROW',tag,rule,key,p.id,p.f,p.x,p.y,p.z,p.s,p.yaw,p.e,p.m,p.slope,0,
      p.slope&&p.f===203?'SM_Scaffold_Reach':p.mesh].join(' '))
   const signature=displays(key,'1234567890abcdef',rule,trees.map(q=>({...q,parent:0,
       mesh:q.slope&&q.f===203?'SM_Scaffold_Reach':q.mesh})))
   return [parent,...poses,['IEND',tag,rule,key,'packed_rejected',trees.length,trees.length,signature].join(' ')].join('\n')
  }).join('\n')
 }
 const orig=synthetic(input)
 const checkit=t=>recover({text:t,digest:'845b1ddb',grid,ground,footprint,tables,hash,broad,spire})
 const result=checkit(orig)
 let failed=0
 for(const change of [orig.replace('845b1ddb','cdc194a5'),orig.replace('packed_rejected','packed_accepted'),
   orig.replace('SM_','XM_'),orig.slice(0,-5),orig.replace(String(input[0].x),String(input[0].x+.3)),
   orig.replace(String(input[0].yaw),String(input[0].yaw+.3)),orig.replace('adults=16','adults=15'),
   orig.replace('000001','000005'),orig.replace('1234567890abcdef','2234567890abcdef'),
   orig.replace('art=10301','art=10302'),orig.replace('open=0','open=1'),orig.replace('sites=94864','sites=94863'),
   orig.replace('pairs=0/0/0/0','pairs=0/0/0/1'),orig.replace('packed_rejected 16 16','packed_rejected 16 15'),orig+'\n'+orig,
   orig.replace('packed_rejected 16 16 ','packed_rejected 16 16 b'),
   orig.replace(' '+input[0].e+' '+input[0].m+' ',' .5 .4 '),
   synthetic([rows.trees.find(q=>q.id===876183355565)])]){
  try{checkit(change)}catch{failed++}
 }
 const path=approaches(grid,ground,footprint),witness={}
 for(const q of rows.trees){
  const cause=path(q)
  if(cause)witness[cause]=(witness[cause]??0)+1
 }
 check(witness.lane===6&&witness.opening===8&&witness.cap===1&&witness.branch===12,'archived route')
 check(failed===18&&changes(result).retained===16&&shared(result[0],result[0]).same===16,'protocol')
 return {negative:failed,poses:input.length,archive:witness}
}
