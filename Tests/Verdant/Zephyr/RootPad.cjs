"use strict";
// Independent local-axis broad phase check. No renderer, LOD truth or terrain.
const {read,transmission,need,norm}=require("./TrunkAir.cjs");
function pad(header){
    for(const phrase of ["l.Bole(false);l.Plate();l.Chamber(-26,99);","for (double s:{-1.,1.})",
        "for (double i:{6.,79.}) Add(x+i,y+39*s,-1,x+i-2,y+39*s,53,6.8);",
        "for (double i:{6.,79.}) Add(x+i,y-33,63,x+i,y+33,63,6.);",
        "Add(x+96,y-3,66,x+109,y-1,33,6.);","Add(x+109,y,34,x+111.5,y,-1.5,6.2);"])
        need(header.includes(phrase),"changed chamber");
    const sections=[[-20,60,-1,-22,60,53,6.8],[53,60,-1,51,60,53,6.8],
        [-20,138,-1,-22,138,53,6.8],[53,138,-1,51,138,53,6.8],
        [-20,66,63,-20,132,63,6],[53,66,63,53,132,63,6],
        [70,96,66,83,98,33,6],[83,99,34,85.5,99,-1.5,6.2]].map(a=>a.map(v=>v*.01));
    const axes=[0,1,2].map(i=>[
        Math.min(...sections.map(a=>Math.min(a[i],a[i+3])-1.06*a[6]-.001)),
        Math.max(...sections.map(a=>Math.max(a[i],a[i+3])+1.06*a[6]+.001))]);
    return {rows:sections.map(a=>[a.slice(0,3),a.slice(3,6),a[6]]),axes};
}
function reached(axes,p,d){
    let low=0,high=3;
    for(let i=0;i<3;i++){
        const [a,b]=axes[i];
        if(d[i]===0){if(p[i]<a||p[i]>b)return false;continue}
        const u=(a-p[i])/d[i],v=(b-p[i])/d[i];
        low=Math.max(low,Math.min(u,v));high=Math.min(high,Math.max(u,v));
        if(low>high)return false;
    }
    return true;
}
function test(header){
    const stock=read(header),{rows,axes}=pad(header),all=stock.concat(rows);
    const out=[];
    function run(name,points,dirs){
        let n=0,skipped=0,darker=0;
        for(const p of points)for(const d of dirs){
            const original=transmission(stock,p,d),ref=transmission(all,p,d);
            const use=original>0&&reached(axes,p,d);
            const trial=use?Math.min(original,transmission(rows,p,d)):original;
            need(trial===ref&&trial<=original&&trial>=0,"shadow mismatch");
            n++;skipped+=!use;darker+=trial<original;
        }
        out.push({name,n,skipped,darker});
    }
    const directions=[[1,0,.1],[-1,0,.1],[0,1,.1],[0,-1,.1],[0,0,1],
        [1,-1,.53],[-1,.7,.12],[-.2,-1,.04]].map(norm);
    const grid=[];
    for(let x=-1;x<=2.01;x+=.25)for(let y=-.5;y<=2.01;y+=.25)
        for(const z of [.05,.26,.52,.81])grid.push([x,y,z]);
    run("local",grid,directions);
    const control=[];
    for(const y of [-.6,.6])for(const z of [.14,.28,.52,1.12])control.push([3.5,y,z]);
    run("keel",control,directions);
    const far=[];
    for(let i=0;i<256;i++)far.push([4+i/64,Math.sin(i),.48]);
    run("outside",far,directions);
    const near=rows.flatMap(([a,b,r])=>[a,b].map(p=>[p[0]+r,p[1]-.1,p[2]]));
    run("grazing",near,directions.concat([norm([1e-12,1,.00001])]));
    need(out[0].darker>0&&out[2].skipped===out[2].n&&out[2].darker===0);
    return {axes,out};
}
if(require.main===module)console.log(test(require("node:fs").readFileSync(process.argv[2],"utf8")));
