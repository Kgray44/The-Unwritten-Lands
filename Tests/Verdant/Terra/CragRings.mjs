import {readFileSync} from "node:fs";
import assert from "node:assert/strict";
// Replay signed rock envelopes from the real bank. The old section hash
// fixes orientation, ring order, RNG order and positions before comparisons.
function rock(row,variant){
 const [seed,key,side,x,y,z,u,v,l,w,height]=row;
 let state=key^0x96ba13;
 function next(){state=(Math.imul(1664525,state)+1013904223)>>>0;return (state>>>8)/16777216;}
 const dip=(next()-.5)*Math.min(1.85,height*.33),tilt=-Math.min(.9,height*.16)*next();
 const put=(a,c,t)=>[x+a*l*u-c*w*v,y+a*l*v+c*w*u,z+height*t+t*(dip*c+tilt*a)];
 const f=.18+.26*next(),g=.55+.23*next();
 const notch=.15+.38*next(),shelf=.33+.46*next(),bevel=.38*(next()-.5);
 const steps=[0,f,f+.044,g,g+.059,.92,1],relief=[.98,1,1-notch,.94,shelf,.84,.45];
 const outline=[[1,-.56],[.93,.28],[.86,.79],[.35,1],[-.72,.95],[-1,.57],[-.98,-.59],[-.66,-.98],[.18,-1],[.80,-.87]];
 const r=outline.map(()=>1-.14*next());
 const rings=steps.map((t,h)=>outline.map(([a,c],j)=>{
   const drift=bevel*(2*t-1),lat=next(),ax=next();
   const X=a*((a>0?relief[h]:.98)*r[j]-.13*ax),Y=c*(1-.13*t-(h==6?.22:0)-.11*lat)*(1-Math.abs(drift))+drift;
   if(!variant||h>3||a<=0)return put(X,Y,t);
   const flare=[.93,.85,.30,0][h],bias=h===0?0:(key&1?.13:-.13)*c*(h==3?.3:.6);
   const target=a>.7?.996-.045*Math.abs(c):a+.14;
   return put(X+(target-X)*flare,Y+(c-Y)*flare,t+bias);
 }));
 const points=rings.flat().concat([put(0,0,0),put(0,0,1.015)]),faces=[];
 for(let j=0;j<10;++j){
   const k=(j+1)%10;
   faces.push([70,k,j],[71,60+j,60+k]);
   for(let i=0;i<60;i+=10)faces.push([i+j,i+k,10+i+k],[i+j,10+i+k,10+i+j]);
 }
 return {points,faces};
}
const sub=(a,b)=>a.map((s,i)=>s-b[i]),dot=(a,b)=>a.reduce((s,t,i)=>s+t*b[i],0);
const cross=([a,b,c],[d,e,f])=>[b*f-c*e,c*d-a*f,a*e-b*d];
function crosses([p,q],[a,b,c]){
 const d=sub(q,p),e=sub(b,a),f=sub(c,a),v=sub(p,a);
 const h=cross(d,f),det=dot(e,h);
 if(Math.abs(det)<1e-10)return false;
 const i=dot(v,h)/det,k=cross(v,e),j=dot(d,k)/det,t=dot(f,k)/det;
 return i>=0&&j>=0&&i+j<=1&&t>1e-9&&t<1-1e-9;
}
function audit(rows,variant,model=rock){
 let stamp=14695981039346656037n,area=0,volume=0,bad=0,intersect=0,checked=0;
 for(const row of rows){
   const {points,faces}=model(row,variant),map=new Set();
   const [,,,x,y,,u,v,l,w]=row;
   for(const [a,b] of points){
     if(Math.abs((a-x)*u+(b-y)*v)>l+1e-8||Math.abs((b-y)*u-(a-x)*v)>w+1e-8)bad++;
   }
   for(let i=0;i<faces.length;++i){
     const face=faces[i],triangle=face.map(j=>points[j]),[a,b,c]=triangle,n=cross(sub(b,a),sub(c,a));
     if(Math.hypot(...n)<1e-6)bad++;
     for(const p of [a,c,b])for(const t of p)stamp=BigInt.asUintN(64,(stamp^BigInt(Math.round(t*1000)))*1099511628211n);
     volume+=dot(sub(a,points.at(-2)),n)/6;
     if(i%14>=2 && i%14<6)area+=Math.hypot(...n)/2;
     for(let j=0;j<3;++j)map.add(face[j]*100+face[(j+1)%3]);
     for(let j=0;j<i;++j){
       if(faces[j].some(k=>face.includes(k)))continue;
       const other=faces[j].map(k=>points[k]);
       if([0,1,2].some(s=>triangle.every(p=>p[s]<Math.min(...other.map(q=>q[s])))||triangle.every(p=>p[s]>Math.max(...other.map(q=>q[s])))))continue;
       checked++;
       for(let k=0;k<3;++k)if(crosses([triangle[k],triangle[(k+1)%3]],other)||crosses([other[k],other[(k+1)%3]],triangle)){intersect++;break;}
     }
   }
   if(map.size!==3*faces.length||Array.from(map).some(t=>!map.has((t%100)*100+Math.floor(t/100))))bad++;
 }
 return {stamp:stamp.toString(16),blocks:rows.length,bad,intersect,checked,area,volume};
}

const log=readFileSync(process.argv[2],"utf8");
const matches=[...log.matchAll(/PROVINCE_CRAG left=(\d+) right=(\d+) faces=\d+ height=[0-9.]+ ready=1 stamp=([0-9a-f]+)/g)];
assert.equal(matches.length,3);
for(const [index,seed] of [232,204,17437].entries()){
 const rows=[...log.matchAll(/\bRIB (\d+ [^\r\n]+)/g)].map(m=>m[1].split(" ").map(Number)).filter(row=>row[0]===seed);
 const [,left,right,stamp]=matches[index];
 assert.equal(rows.length,+left + +right);
 const ref=audit(rows,false),candidate=audit(rows,true);
 assert.equal(ref.stamp,stamp);
 for(const result of [ref,candidate]){
   assert.equal(result.bad,0);
   assert.equal(result.intersect,0);
   assert(result.volume>0);
 }
 assert(candidate.area>ref.area);
 console.log(seed,rows.length,"reference",ref.stamp,"new base",candidate.stamp,"gross lower side area",ref.area,candidate.area);
}

// Stress only the fragment mesh. No terrain or placement inferred.
function fragment(row){
 let state=row[1];
 function next(){state=(Math.imul(1664525,state)+1013904223)>>>0;return (state>>>8)/16777216;}
 const points=[],faces=[];
 for(let i=0;i<7;i++){
   const a=(i+.26*next())*(2*Math.PI/7),x=Math.cos(a),y=Math.sin(a),k=.41+.39*next();
   points[i]=[x*.87,y*.87,0];
   points[i+7]=[x,y,.52+.14*next()];
   points[i+14]=[x*k-.09,y*k,.81-.12*x+.06*next()];
   const j=(i+1)%7;
   faces.push([21,j,i],[i,j,j+7],[i,j+7,i+7],[i+7,j+7,i+14],[j+7,j+14,i+14],[22,i+14,j+14]);
 }
 points.push([0,0,0],[-.09,0,1]);
 assert.equal(faces.length,42);
 return {points,faces};
}
const shapes=Array.from({length:512},(_,i)=>[0,Math.imul(i,2654435761)>>>0,0,0,0,0,1,0,1,1]);
const stress=audit(shapes,true,fragment);
assert.equal(stress.bad+stress.intersect,0);
console.log('detached mesh checks',stress.blocks);
