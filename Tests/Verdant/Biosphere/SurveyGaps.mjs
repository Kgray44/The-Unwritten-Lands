// Node, with Valley159Q.log as argv[2]. Plan view sensitivity only.
// The log lacks the signed scale, ground, shade and accepted grass rows.
// This does NOT simulate admission, Z contact, sightlines or hardware cost.
import { readFileSync } from 'node:fs'

function unit(seed,x,y,k){
    const h=a=>{
        a=Math.imul((a>>>16)^a,0x7feb352d)
        a=Math.imul((a>>>15)^a,0x846ca68b)
        return ((a>>>16)^a)>>>0
    }
    return (h(h(seed^Math.imul(k,0x85ebca6b))^Math.imul(x,0x9e3779b9)^Math.imul(y,0xb5297a4d))>>>8)/16777216
}
function parse(log){
    const groups=new Map(),seen=new Set()
    let trees=[]
    for(const line of log.split('\n')){
        const t=line.match(/PROVINCE_TREE id=(\d+) model=(\w+) form=(\d+) age=([\d.]+) x=([-\d.]+) y=([-\d.]+)/)
        if(t){
            if(seen.has(t[1]) || ![101,202,203,302].includes(+t[3])) throw Error('ambiguous adult')
            seen.add(t[1])
            trees.push({id:t[1],form:+t[3],age:+t[4],x:+t[5],y:+t[6]})
        }
        const g=line.match(/PROVINCE_GROVE spruce=(\d+) maple=(\d+) birch=(\d+) recipe=6901 .* stamp=(\w+)/)
        if(g){
            if(groups.has(g[4]) || trees.length!==+g[1]+ +g[2]+ +g[3]) throw Error('incomplete')
            groups.set(g[4],trees)
            trees=[]
        }
    }
    if(trees.length || seen.size!==1974 || groups.size!==6) throw Error('wrong control')
    return groups
}
function sample(data,f,mode,rate,join){
    const trees=data.filter(t=>Math.abs(t.x-f.x)<39&&Math.abs(t.y-f.y)<39).map(t=>{
        const age=Math.min(1,Math.max(0,t.age+mode*.00005001))
        const scale=.001*(900+Math.floor(160*(.49*age+.51*(mode+1)*.5)))
        return {...t,r:({101:2.91,202:3.75,203:4.4,302:4.25})[t.form]*scale+.024}
    })
    const X=(Math.floor(f.x/64+.5)-1)*64,Y=(Math.floor(f.y/64+.5)-1)*64
    function gap(x,y,need){
        if(Math.hypot(x-f.x,y-f.y)<=8+need || Math.min(x-X,y-Y,X+128-x,Y+128-y)<=4.4*1.06+.024+need) return -1
        let g=3.2
        for(const t of trees){
            const dx=x-t.x,dy=y-t.y,dd=dx*dx+dy*dy
            if(dd<=(g+t.r)**2)g=Math.sqrt(dd)-t.r
            if(g<=need)return -1
        }
        return g<3.2?g:-1
    }
    function grass(x,y,root){
        for(let j=Math.floor(y)-1;j<=Math.floor(y)+1;j++)
        for(let i=Math.floor(x)-1;i<=Math.floor(x)+1;i++){
            const r=k=>unit(f.seed,i,j,11600+k)
            if(r(2)<rate && Math.hypot(x-i-.06-.88*r(0),y-j-.06-.88*r(1))<=root+.048+.88*(.41+.25*r(3)))return true
        }
        return false
    }
    const left=Math.floor(f.x)-28,bottom=Math.floor(f.y)-28,out=[]
    for(let y=bottom;y<bottom+56;y+=4)for(let x=left;x<left+56;x+=4){
        let best={rank:0}
        for(let j=y;j<y+4;j++)for(let i=x;i<x+4;i++){
            const u=k=>unit(f.seed,i,j,28800+k),dx=.12+.76*u(0),dy=.12+.76*u(1)
            for(let flip=0;flip<2;flip++){
                const a=i+(flip?1-dx:dx),b=j+(flip?1-dy:dy)
                const g=gap(a,b,.61)
                if(g<0 || grass(a,b,.34))continue
                const rank=.1+u(2)+.40*Math.min(1,g-.60)
                if(rank>best.rank)best={rank,x:a,y:b,i,j}
                break
            }
        }
        if(best.rank)out.push(best)
    }
    const shortlist=out.sort((a,b)=>b.rank-a.rank||a.j-b.j||a.i-b.i).slice(0,64)
    const rows=[]
    for(const p of shortlist){
        if(rows.length>46||rows.some(q=>Math.hypot(p.x-q.x,p.y-q.y)<3.4))continue
        const u=k=>unit(f.seed,p.i,p.j,28804+k),start=rows.length
        let young=0
        const peer=join && shortlist.map(o=>({...o,d:Math.hypot(o.x-p.x,o.y-p.y)}))
            .filter(o=>o.d>=1.36&&o.d<2.45).sort((a,b)=>a.d-b.d)[0]
        for(const j of [0,-1,1,2,3,4,5,6,7,8,9]){
            if(rows.length>=48 || rows.length===start+4)break
            if((j<0&&!peer)||(j<=4&&young===2))continue
            const a=u(3)*2*Math.PI+2.399963229728653*j,d=j?(j<=4?1.40:1.13)+.72*u(25+j):0
            const x=j<0?peer.x:p.x+d*Math.cos(a),y=j<0?peer.y:p.y+d*Math.sin(a)
            const size=!j?.954+.103*u(2):j<0?.903+.103*u(38):j<=4?.903+.103*u(15+j):.92+.46*u(15+j)
            const s=Math.round(1024*size)/1024
            // Illustrative equal mix of the two fern profiles.
            const r=s*(j<=4?.60:u(5+j)<.5?.4:.3),root=s*(j<=4?.34:u(5+j)<.5?.06:.05)
            if(rows.some(q=>Math.hypot(q.x-x,q.y-y)<=r+q.r+.048)||gap(x,y,r+.024)<0||grass(x,y,root)){
                if(!j)break
                continue
            }
            rows.push({x,y,r,young:j<=4})
            if(j<=4)young++
        }
        if(rows.length===start+1)rows.length=start
    }
    const views=f.bracket||[f]
    return {total:rows.length,sector:views.map(e=>{
        const inside=rows.filter(p=>{
            const d=Math.hypot(p.x-e.x,p.y-e.y),yaw=Math.atan2(p.y-e.y,p.x-e.x)*180/Math.PI
            return d>=5 && d<=20 && Math.abs((yaw-f.yaw+540)%360-180)<=41.5
        })
        return [inside.length,inside.filter(p=>p.young).length]
    })}
}
function run(log){
    const data=parse(log), results=[]
    for(const f of [
        {stamp:'26af11fa0fe41b8b',seed:204,x:-82.97,y:-388.66,yaw:125.63},
        {stamp:'9fd5b4e0eb90aebe',seed:232,x:319.08,y:264.14,yaw:-88.093,
            bracket:[{x:319.13567,y:262.46767},{x:319.18729,y:260.9174}]},
        {stamp:'7be1abe75f1a6b5c',seed:17437,x:-299.62,y:-302.31,yaw:95.256}
    ])for(const [mode,rate] of [[1,.65],[1,.93],[-1,.65]]){
        const inputs=[data.get(f.stamp),f,mode,rate]
        results.push({seed:f.seed,mode,rate,radial:sample(...inputs,false),joined:sample(...inputs,true)})
    }
    return results
}
for(const row of run(readFileSync(process.argv[2],'utf8')))console.log(JSON.stringify(row))
