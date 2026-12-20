"use strict";
// Supply the exact V6 Bodies.h at dd64a023. No forest construction.
const need=(v,s="case")=>{if(!v)throw Error(s)};
const dot=(a,b)=>a.reduce((v,x,i)=>v+x*b[i],0);
const sub=(a,b)=>a.map((x,i)=>x-b[i]);
const mul=(a,k)=>a.map(x=>x*k);
const norm=a=>mul(a,1/Math.sqrt(dot(a,a)));
const clamp=t=>Math.max(0,Math.min(1,t));
const ramp=(a,b,x)=>{const t=clamp((x-a)/(b-a));return t*t*(3-2*t)};
function read(text){
    const block=text.split("Add(hollow ? 89 : ")[1].split("Add(50,0,.2")[0];
    const rows=block.split("Add(").map(line=>line.split(");")[0].split(",").map(x=>.01*Number(x)));
    need(rows.length===6&&rows.every(r=>r.length===7&&r.every(Number.isFinite)&&r[3]>r[0]&&r[6]>0),"changed Bole");
    return rows.map(r=>[r.slice(0,3),r.slice(3,6),r[6]]);
}
function lee(rows,p,w){
    const speed=Math.hypot(w[0],w[1]);
    if(speed<=.12||p[0]<=-2||p[0]>=8||Math.abs(p[1])>=2||p[2]<=-.2||p[2]>=1.3)return 0;
    const d=mul(w,1/speed);
    if(Math.abs(d[1])<=.12)return 0;
    const run=p[1]/d[1];
    if(run<=0||run>=2)return 0;
    const q=sub(p,mul(d,run));
    let weight=0;
    for(const [a,b,r] of rows){
        const u=clamp((q[0]-a[0])/(b[0]-a[0])),c=sub(a,mul(sub(a,b),u));
        const z=(q[2]-c[2])/r;
        weight=Math.max(weight,(1-ramp(.55,1.7,z))*(1-ramp(.1,1,Math.abs(q[0]-c[0])/r))*
            (1-ramp(1.1,8,run/r))*ramp(-1.8,-.9,z));
    }
    return weight*ramp(.12,.9,Math.abs(d[1]))*ramp(.12,1.25,speed);
}
function transmission(rows,p,d){
    let loss=0;
    for(const [a,b,r] of rows){
        const v=sub(a,p),line=sub(b,a),along=dot(line,d),perp=sub(line,mul(d,along)),n=dot(perp,perp);
        const t=n>1e-10?clamp(-dot(v,perp)/n):+(along>0);
        const q=sub(v,mul(line,-t)),ahead=dot(q,d);
        if(ahead<=0||ahead>=3)continue;
        const ray=sub(q,mul(d,ahead));
        loss=Math.max(loss,(1-ramp(.59,1.12,dot(ray,ray)/(r*r)))*ramp(0,r,ahead)*(1-ramp(2.3,3,ahead)));
    }
    return 1-loss;
}
// Last part of an existing maple flight. No terrain or landing inference.
function pass(rows,x,hz,angle,gain){
    let y=.29,z=.55,v=.14,vx=0,vz=-1.21;
    const dt=1/hz;
    for(let i=0;i<hz/4;i++){
        const swing=Math.sin(.3+(i+1)*dt*6),wind=[angle,2.6,0];
        const k=1-gain*.44*lee(rows,[x,y,z],wind);
        const target=k*(wind[1]*.24*(.58+.81*.55)+angle*.087*swing);
        const rate=1-Math.exp(-6*dt);
        vx+=(k*(angle*.24*(.58+.81*.55)-wind[1]*.087*swing)-vx)*rate;
        v+=(target-v)*rate;
        vz+=(-1.21-.22*swing-vz)*rate;
        x+=vx*dt;y+=v*dt;z+=vz*dt;
    }
    return y;
}
// Radiance's two signed horizontal offsets. z is relative to the tilted
// frame. These points are NOT terrain, measured irradiance or new rights.
function stations(rows){
    const results=[];
    for(const side of [-1,1]){
        const p=[3.5,side*.60,.14];
        for(const height of [.14,.28,.52,1.65]){
            p[2]=height;
            const wind=[0,4,0],sun=norm([0,-1,.18]);
            results.push({side,height,wake:lee(rows,p,wind),light:transmission(rows,p,sun)});
        }
    }
    need(results[0].wake===0&&results[0].light===1&&results[4].wake>.55&&results[4].light<.01);
    for(const i of [3,7])need(results[i].wake===0&&results[i].light===1);
    return results;
}
function test(body){
    const rows=read(body),result=[];
    for(const x of [1.1,2.8,4.17,5.21]){
        const p=[x,.48,.14],q=[x,-.48,.14];
        const cross=[0,4,0],reverse=[0,-4,0];
        const wake=lee(rows,p,cross);
        need(wake>0&&wake<=1&&lee(rows,p,reverse)===0&&lee(rows,q,cross)===0);
        need(lee(rows,p,[0,0,0])===0&&lee(rows,p,[4,0,0])===0&&lee(rows,[x,.48,1.25],cross)===0);
        const sun=transmission(rows,p,norm([0,-1,.18])),sky=transmission(rows,p,norm([0,-1,1.8]));
        need(sun<.1&&sky===1&&transmission(rows,q,norm([0,-1,.18]))===1,"direct ray");
        const shifts=[];
        for(const hz of [24,60,120]){
            const angle=x>2 ? .84 : 0;
            const stock=pass(rows,x,hz,angle,0),trial=pass(rows,x,hz,angle,1);
            need(stock>trial,"downwind travel");
            shifts.push(100*(stock-trial));
        }
        // Minute of fixed low probes under an independently reversing wind.
        let low=0,opposite=0,quiet=0;
        for(let i=0;i<1440;i++){
            const wind=[0,4*Math.sin(Math.PI*i/180),0];
            const a=lee(rows,p,wind),b=lee(rows,q,wind);
            need(a*b===0,"blanket");
            low+=a;opposite+=b;quiet+=+(a===0&&b===0);
        }
        need(Math.abs(low-opposite)<1e-8&&quiet>0);
        const dry=(wet,lee,rain)=>Math.max(0,1.8-(rain>=.1?0:(1-wet)*(1-.36*lee*wet)));
        need(dry(0,wake,0)===dry(0,0,0)&&dry(.5,wake,.5)===1.8);
        const retained=dry(.5,wake,0)-dry(.5,0,0);
        need(retained>0&&retained<.1);
        result.push({x,wake,sun,sky,shifts,quiet,retained,mean:low/1440});
    }
    return {sections:result,stations:stations(rows)};
}
if(typeof module!=="undefined")module.exports={read,transmission,need,norm};
if(typeof module!=="undefined"&&require.main===module)
    console.log(test(require("node:fs").readFileSync(process.argv[2],"utf8")));
