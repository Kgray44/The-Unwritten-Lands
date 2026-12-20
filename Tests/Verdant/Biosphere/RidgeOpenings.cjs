// Negative-space check only. Tree envelopes can exclude a hit, never
// establish it. Input is the frozen 4b8ef94e family of portable fixtures.
// node RidgeOpenings.cjs SOURCE_ROOT CANOPY2e74 RIDGE_LINEAGE_CSV STATIONS_CSV
"use strict";
const fs=require("node:fs"),path=require("node:path");
function ridgeOpenings(header, ground, rows, probes, step = 5) {
    const bands = new Map(), profile = new Map();
    for (const m of header.matchAll(/Band (\w+)\[\]=\{([^;]+)\};/g)) {
        const slabs = [...m[2].matchAll(/\{([.\d-]+),([.\d-]+),([.\d-]+)\}/g)]
            .map(q => q.slice(1).map(Number));
        if (!slabs.length) throw Error("empty profile");
        bands.set(m[1], slabs);
    }
    for (const m of header.matchAll(/\{(\d+),"SM_[^"]+",[^,]+,[\d.]+,(\w+),(\d+),(true|false)\}/g))
        profile.set([+m[1],+m[3],m[4]==="true"].join(), bands.get(m[2]));
    function scramble(x) {
        x = Math.imul(x^(x>>>16),0x7feb352d);
        x = Math.imul(x^(x>>>15),0x846ca68b);
        return (x^(x>>>16))>>>0;
    }
    const radii={101:2.91,102:3.86,103:3.27,201:1.37,202:3.75,203:4.40,301:1.85,302:4.25};
    const trees = rows.map(([id,code,x,y,z,s,,,bank,,exposure,maturity,crown]) => {
        if (!(Math.abs(radii[code]*s-crown)<1e-8) || ![0,1].includes(bank) ||
            !(exposure>=0 && exposure<=1 && maturity>=0 && maturity<=1))
            throw Error("invalid tree metadata");
        let slot = 0;
        if (code === 101) {
            const k = scramble(id ^ scramble(204) ^ 0x36ef8775);
            const t = Math.max(0,Math.min(1,(exposure-.15)/(.47-.15)));
            const e = Math.floor(t*t*(3-2*t)*256+.5), a = Math.floor(maturity*256+.5);
            const lead = 12*256+33*e+16*a, skirt = 20*256+20*(256-e)+36*a;
            slot = (k&65535)*100 >= (25600-lead)*256 ? 2 : +((k>>>16)*100 < skirt*256);
            bank = 0;
        } else if (!bank && [202,203,302].includes(code)) {
            slot = scramble(scramble(id^204)^scramble(code)) % (code===203 ? 2 : 3);
        }
        const slabs = profile.get([code,slot,!!bank].join());
        if (!slabs || slabs.some(([lo,hi,r])=>!(hi>lo && r>0 && r*s<=crown)))
            throw Error("unbound mesh " + [code,slot,bank]);
        return {x,y,z,s,slabs,crown};
    });
    function height(x,y) {
        const u=x/4, v=y/4, i=Math.floor(u), j=Math.floor(v), a=u-i, b=v-j;
        if(i< -128 || i>127 || j< -128 || j>127) throw Error("outside");
        const t=(j+128)*257+i+128;
        return .01*(Math.max(0,1-a-b)*ground[t]+Math.min(a,1-b)*ground[t+1]+
                   Math.min(b,1-a)*ground[t+257]+Math.max(0,a+b-1)*ground[t+258]);
    }
    // Closed support test over each intersected triangle in the
    // pre-carve grid. Work in metres from its right-angle corner.
    function steepest(x,y,r) {
        let grade=0;
        function touches(u,v) {
            if(u>=0 && v>=0 && u+v<=4) return true;
            const clamp=t=>Math.min(4,Math.max(0,t));
            const p=clamp((u+4-v)/2);
            return Math.min(Math.hypot(u-clamp(u),v),Math.hypot(u,v-clamp(v)),
                            Math.hypot(u-p,v-(4-p)))<=r+1e-9;
        }
        for(let i=Math.floor((x-r)/4)-1;i<=Math.floor((x+r)/4);i++)
        for(let j=Math.floor((y-r)/4)-1;j<=Math.floor((y+r)/4);j++) {
            const t=(j+128)*257+i+128;
            const a=ground[t], b=ground[t+1], c=ground[t+257], d=ground[t+258];
            const u=x-4*i, v=y-4*j;
            if(touches(u,v)) grade=Math.max(grade,Math.hypot(b-a,c-a)/400);
            if(touches(4-u,4-v)) grade=Math.max(grade,Math.hypot(b-d,c-d)/400);
        }
        return grade;
    }
    // All samples start on grid vertices. Edges are at multiples of 4
    // on X, Y and X+Y. No fixed-step assumption or missed triangle tips.
    const rays=[];
    for(let d=0;d<360;d+=step) {
        const x=Math.cos(d*Math.PI/180), y=Math.sin(d*Math.PI/180), t=[20];
        for(const c of [x,y,x+y])
            for(let i=4/Math.abs(c);i<20;i+=4/Math.abs(c)) t.push(i);
        rays.push([x,y,t.sort((a,b)=>a-b)]);
    }
    const heights=[.9,1.58,2.3,3.];
    const out=heights.map(h=>({h,reach:[],space:[0,0],incline:[0,0],shelves:[0,0,0],along:[0,0,0],n:0,land:0,miss:0,clear:0,up:0,upClear:0,down:0,downClear:0}));
    let empty=0;
    for(const [x,y] of probes) {
        if(x%4 || y%4) throw Error("off grid");
        const z=height(x,y);
        const close=trees.filter(t=>Math.abs(x-t.x)<=27 && Math.abs(y-t.y)<=27);
        if(!close.some(t=> Math.hypot(t.x-x,t.y-y)<=t.crown)) ++empty;
        for(const a of out) {
            const disks=[];
            for(const t of close) {
                const local=(z+a.h-t.z)/t.s;
                let r=0;
                for(const [lo,hi,radius] of t.slabs)
                    if(lo-1e-8<=local && hi+1e-8>=local) r=Math.max(r,t.s*radius);
                if(r>0) disks.push([t.x-x,t.y-y,r+.002]);
            }
            for(const [dx,dy,events] of rays) {
                let last=0,prior=-a.h,stop=Infinity;
                for (const d of events) {
                    const b=height(x+dx*d,y+dy*d)-z-a.h;
                    if(b>=0) {stop=last+(d-last)*(-prior)/(b-prior);break;}
                    prior=b;last=d;
                }
                const until=Math.min(20,stop);
                let full=true,far=true;
                for(const [u,v,r] of disks) {
                    const along=u*dx+v*dy, lateral=u*dy-v*dx;
                    if(Math.abs(lateral)>r) continue;
                    const half=Math.sqrt(Math.max(0,r*r-lateral*lateral));
                    if(along+half>=0 && along-half<=until) {
                        full=false;
                        if(along+half>=5) {far=false;break;}
                    }
                }
                const delta=height(x+dx*8,y+dy*8)-z;
                ++a.n;
                a.land+=stop<=20;
                a.miss+=stop>20 && far;
                a.clear+=stop>20 && full;
                a.up+=delta>1.6;
                a.upClear+=delta>1.6 && stop>20 && full;
                a.down+=delta< -1.6;
                a.downClear+=delta< -1.6 && stop>20 && full;
                // Required height at 8 m for a perfectly upright plant on
                // that bearing. Count only unobstructed rays. No candidate.
                if(stop>20 && full) {
                    const need=a.h-delta;
                    a.reach.push(need);
                    // Diagnostic only. Does the contour carry any suitable
                    // shelf within the 5..20 m interval? Count bearings once.
                    const fits=[false,false,false], nearby=[false,false,false];
                    for(let m=5;m<=20;m++) {
                        const px=x+dx*m, py=y+dy*m, h=z+a.h-height(px,py);
                        if(!(h>0 && h<=4.60)) continue;
                        const spare=close.reduce((d,q)=>Math.min(d,Math.hypot(q.x-px,q.y-py)-q.crown-.024),Infinity);
                        for(const [index,top,r,branch] of [[0,2.15,.60,.46],[1,4.23,1.19,.64],[2,4.60,1.23,.87]]) {
                            if(fits[index] || h>top || spare<=r+.024 || (index && h<=2.15)) continue;
                            const g=steepest(px,py,r+.024);
                            if(g<=.52 && (r+.024)*g+.02<branch &&
                                (index ? .674*g+.001<=.338 : .364*g+.001<=.1768)) {
                                fits[index]=true;
                                nearby[index]=m<10;
                            }
                        }
                    }
                    for(let i=0;i<3;++i) {
                        a.shelves[i]+=fits[i];
                        a.along[i]+=nearby[i];
                    }
                    if(need<=2.15 || need>4.60) continue;
                    const u=x+dx*8,v=y+dy*8;
                    const room=close.reduce((d,q)=>Math.min(d,Math.hypot(q.x-u,q.y-v)-q.crown-.024),Infinity);
                    for(const [index,height,r,branch] of [[0,4.23,1.19,.64],[1,4.60,1.23,.87]]) {
                        if(need>height || room<=r+.024) continue;
                        ++a.space[index];
                        const g=steepest(u,v,r+.024);
                        if(g<=.52 && (r+.024)*g+.02<branch && .674*g+.001<=.338)
                            ++a.incline[index];
                    }
                }
            }
        }
    }
    return {sites:probes.length,empty,out};
}

function gridStamp(rows,ground) {
    // The canopy receipt omits support class, exposure and maturity.
    // Include each selector and the cm lattice before choosing a band.
    const v=new DataView(new ArrayBuffer(8));
    let h=2166136261;
    const mix=n=>{h=Math.imul(h^n,16777619)>>>0;};
    for(const q of rows)
        for(const i of [8,10,11,12]) {
            v.setFloat64(0,q[i],true);
            mix(v.getUint32(0,true));mix(v.getUint32(4,true));
        }
    for(const cm of ground) mix(cm);
    return h.toString(16);
}

function readStand(file, expected) {
    const lines=fs.readFileSync(file,"utf8").trim().split(/\r?\n/);
    if (lines.shift()!=="Id,Form,X,Y,Z,Scale,Yaw,Original,Slope,HeightGrade,Exposure,Maturity,Crown,Root,Body,Moisture,ChannelM,Soil")
        throw Error("schema");
    const rows=lines.map(s=>s.split(",").map(Number));
    const v=Buffer.alloc(8);
    let last=Infinity, sig=14695981039346656037n;
    for(let i=rows.length-1;i>=0;--i) {
        const q=rows[i];
        if(q.length!==18 || q.some(n=>!Number.isFinite(n)) || !(q[0]<last) ||
           !Number.isSafeInteger(q[0]) || Math.floor(q[0]/4294967296)!==204)
            throw Error("unordered or malformed");
        last=q[0];
        for(let j=0;j<7;++j) {
            v.writeDoubleLE(q[j]);
            const a=j<2 ? BigInt(q[j]) : v.readBigUInt64LE();
            sig=BigInt.asUintN(64,(sig^a)*1099511628211n);
        }
    }
    if(sig.toString(16)!==expected) throw Error("incorrect parents");
    return rows;
}

function panel(data) {
    return data.out.map(a=>[a.h,a.n,a.land,a.miss,a.clear,a.down,a.downClear,
        ...[2.15,2.36,3.54,4.23,4.60].map(b=>a.reach.filter(z=>z<=b).length),...a.space,...a.incline,...a.shelves,...a.along]);
}

function main(root,control,lineage,stations) {
    const arbor=path.join(root,"Source/UnwrittenLands/Verdant/Arbor");
    const header=["CrownBands.h","YoungBands.h"].map(f=>fs.readFileSync(path.join(arbor,f),"utf8")).join("\n");
    const probes=[[],[]];
    for (const s of fs.readFileSync(stations,"utf8").trim().split(/\r?\n/).slice(1)) {
        const [kind,digest,sig,area,i,,x,y]=s.split(",");
        if(digest!=="cdc194a5") continue;
        const p=probes[area], prev=p.at(-1);
        if(kind!=="V15" || sig!=="e9206c1404374d35" || p.length!==+i ||
            (prev && Math.hypot(prev[0]-x,prev[1]-y)!==4)) throw Error("station tape");
        p.push([+x,+y]);
    }
    if(probes[0].length!==128 || probes[1].length!==141) throw Error("incomplete routes");
    const sets={approach:Array.from({length:18},(_,i)=>[4*i,0]),
        primary:probes[0].filter((_,i)=>i%5===0),holdout:probes[1].filter((_,i)=>i%5===0)};
    console.log("arm,set,sites,verticalOutside,height,rays,terrainWithin20,noFarEnvelope,noEnvelope,down,downOpen,top215,top236,top354,top423,top460,space111,space311,grade111,grade311,shelfShort,shelf111,shelf311,within10Short,within10Fir,within10Birch");
    for(const [arm,world,csv,sig,stamp] of [
        ["original","Wildwood",path.join(control,"WildwoodMixed.csv"),"7a44f0a524e30890","14d08662"],
        ["original","Ridge",path.join(control,"RidgeMixed.csv"),"e9206c1404374d35","c72d751c"],
        ["fresh","Ridge",lineage,"e1910d687690a6b0","ded5d163"]]) {
        const rows=readStand(csv,sig);
        const buf=fs.readFileSync(path.join(control,world+"MixedCm.bin"));
        if(buf.length!==257*257*4) throw Error("4m ground");
        const ground=Array.from({length:257*257},(_,i)=>buf.readInt32LE(i*4));
        if(gridStamp(rows,ground)!==stamp) throw Error("changed selector or surface");
        for(const [title,points] of Object.entries(sets)) {
            if(world!=="Ridge" && title!=="approach") continue;
            const data=ridgeOpenings(header,ground,rows,points);
            for(const values of panel(data))
                console.log([arm+world,title,data.sites,data.empty,...values].join(","));
        }
    }
}
main(...process.argv.slice(2));
