// Companion to WayfinderII/SurveyWalk.py --check. Absolute XY bearings only.
// No inference about occlusion, colour, contact, pixel coverage or frame cost.
import {readFileSync} from "node:fs"

const palette = [114,314,503,504,401,403,405]
const names = ["pine","birch","curl","fan","maple","gold","cast"]
const roots = ["9fd5b4e0eb90aebe","38ba531f3b93862a","26af11fa0fe41b8b",
               "2bfa824293309d0b","7be1abe75f1a6b5c","e984271bb80a38c9"]
function need(ok, why) { if (!ok) throw Error(why) }
const angle = x => Math.abs((x+540)%360-180)

function parse(text, candidate, modern) {
    need(text.includes("LogExit: Exiting.") && !/Fatal error|Ensure condition failed|Log\w+: Error:|PROVINCE_TRUNK refused/.test(text), "unclosed or failed")
    const groups=[], eyes=[], summaries=new Map(), gpu=new Map(), reports=new Map()
    let trees=new Map(), fields=null, home=0, site=0, trips=0, links=""
    for (const m of text.matchAll(/PROVINCE_(\w+) ([^\r\n]*)/g)) {
        const d=Object.fromEntries(m[2].split(/\s+/).map(s=>s.split("=")))
        switch(m[1]) {
        case "TREE":
            need(!trees.has(d.id) && d.model && [+d.x,+d.y,+d.z].every(Number.isFinite),"tree")
            trees.set(d.id,d)
            break
        case "FIELD":
            need(fields===null && +d.patches>0,"meadow")
            fields=+d.patches
            break
        case "GROVE":
            need(d.stamp===roots[groups.length] && d.recipe===(modern?"8401":"6901") && fields &&
                 trees.size===+d.spruce+(+d.maple)+(+d.birch),"canopy")
            groups.push({trees,fields,stamp:d.stamp})
            trees=new Map()
            fields=null
            break
        case "GRID":
            need(+d.seed===[232,204,17437][trips] && +d.open===1 && groups.length===2*(trips+1),"draft")
            home=2*trips
            site=home
            links=""
            break
        case "SITE":
            site=home+(+d.falls)
            links+=d.falls
            break
        case "WALK":
            if (d.exit==="1") {
                need(d.restored==="1" && links==="10" && +d.distance_m>2,"visit")
                ++trips
            }
            break
        case "PHOTO":
            if (modern) {
                need(d.saved==="1","missing photograph")
                const shot=eyes.length%3
                const poses=[...text.slice(0,m.index).matchAll(/GENESIS_PHOTO position=X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+) rotation=P=([-\d.]+) Y=([-\d.]+) R=([-\d.]+) fov=83.00/g)]
                need(poses.length===eyes.length+1 && site===home+Number(shot===2),"unmatched camera")
                const [x,y,z,pitch,yaw,roll]=poses.at(-1).slice(1).map(Number)
                need(roll===0 && [x,y,z,pitch,yaw].every(Number.isFinite),"invalid camera")
                eyes.push({site,frame:shot,x:(x-500000)*.01,y:y*.01,z:z*.01,yaw,pitch})
            }
            break
        case "EYE":
            if (!modern && d.high==="0" && ["24","96","408"].includes(d.frame)) {
                const [x,y,z]=d.eye.split(",").map(n=>Number(n)*.01)
                need([x,y,z,+d.yaw,+d.pitch].every(Number.isFinite),"eye")
                eyes.push({site,frame:+d.frame,x,y,z,yaw:+d.yaw,pitch:+d.pitch})
            }
            break
        case "UNDERSTORY":
        case "FLOOR_GPU": {
            const out=m[1]==="UNDERSTORY"?summaries:gpu
            need(!out.has(d.adults) && roots.includes(d.adults),"unknown or repeated window")
            out.set(d.adults,d)
            break
        }
        case "FLOOR_ROW":
            need(roots.includes(d.adults),"foreign patch")
            if (!reports.has(d.adults)) reports.set(d.adults,[])
            reports.get(d.adults).push(d)
            break
        }
    }
    need(groups.length===6 && !trees.size && fields===null && trips===3 &&
         eyes.map(e=>e.site+":"+e.frame).join() === (modern?"0:0,0:1,1:2,2:0,2:1,3:2,4:0,4:1,5:2":"0:24,0:96,1:408,2:24,2:96,3:408,4:24,4:96,5:408"),"route")
    if (!candidate) need(!summaries.size && !gpu.size && !reports.size,"control was treated")
    else for (const group of groups) {
        const {stamp,trees}=group, p=summaries.get(stamp), proof=gpu.get(stamp)
        const list=reports.get(stamp)??[]
        need(p && p.native==="1" && /^[0-9a-f]{16}$/i.test(p.patch) && p.patch!=="0000000000000000" &&
             +p.rows===list.length &&
             list.length<=72 && +p.groups===names.filter(n=>+p[n]>0).length, "unverified native "+stamp)
        if (!list.length) need(!proof,"empty upload")
        else need(proof && proof.patch===p.patch && +proof.verified===list.length,"incomplete GPU "+stamp)
        // V3 SurveyPatches edition 1 has separate 48 green and 24 litter limits.
        // Litter must follow the accepted neighbour's real botanical family.
        const green=+p.pine+(+p.birch)+(+p.curl)+(+p.fan)
        need(green<=48 && list.length-green<=24,"patch category overflow")
        const items=new Set(), slots=new Set(), ids=new Set()
        for (const row of list) {
            const k=palette.indexOf(+row.code)
            need(k>=0 && trees.has(row.parent) && !ids.has(row.id) && /^[1-9]\d*$/.test(row.id) &&
                 [+row.x,+row.y,+row.z].every(Number.isFinite),"parent, code, plant or pose")
            if (k>=4) {
                const family=+trees.get(row.parent).form
                const code=family===101?405:family===302?403:[202,203].includes(family)?401:0
                need(+row.code===code,"litter parent")
            }
            ids.add(row.id)
            for (const key of ["item","render"]) need(Number.isInteger(+row[key]) &&
                +row[key]>=0 && +row[key]<+p[names[k]],"slot")
            items.add(row.code+"/"+Number(row.item))
            slots.add(row.code+"/"+Number(row.render))
        }
        need(items.size===list.length && slots.size===list.length &&
             names.every((n,k)=>+p[n]===list.filter(r=>+r.code===palette[k]).length),"registration")
        group.plants=list
    }
    return {groups,eyes}
}

function compare(before, after) {
    const modern=before.includes("PROVINCE_PHOTO ")
    const a=parse(before,false,modern), b=after===undefined?null:parse(after,true,modern)
    if (b) {
        for (const [i,g] of a.groups.entries()) {
            const same=b.groups[i]
            need(g.fields===same.fields && g.trees.size===same.trees.size &&
                 [...g.trees].every(([id,v])=>JSON.stringify(v)===JSON.stringify(same.trees.get(id))),"control drift")
        }
        const all=b.groups.flatMap(g=>g.plants)
        need(all.some(p=>+p.code===503||+p.code===504) && all.some(p=>[401,403,405].includes(+p.code)),"missing fern or litter")
    }
    return a.eyes.map((e,i)=>{
        const v=b?.eyes[i]??e, g=(b??a).groups[e.site]
        if (modern) need(JSON.stringify(e)===JSON.stringify(v),"changed shutter")
        need(Math.hypot(e.x-v.x,e.y-v.y)<=1.5 && Math.abs(e.z-v.z)<=.4 &&
             angle(e.yaw-v.yaw)<=6 && Math.abs(e.pitch-v.pitch)<=4,"retake view")
        const near = p=>{
            const x=p.x-v.x,y=p.y-v.y,r=Math.hypot(x,y)
            return r<=14 && angle(180*Math.atan2(y,x)/Math.PI-v.yaw)<=41.5
        }
        const plants=g.plants?.filter(near)
        return {adults:g.stamp,frame:v.frame,stemsWithinBearing:[...g.trees.values()].filter(near).length,
                plantsByCode:plants && palette.map(code=>plants.filter(p=>+p.code===code).length)}
    })
}

const [before,after]=process.argv.slice(2)
if (!before) throw Error("node SurveyFloor.mjs Valley159Q.log [audited.log]")
console.table(compare(readFileSync(before,"utf8"),after?readFileSync(after,"utf8"):undefined))
