// node Tests/Landscape/WalkPair.mjs stock.log treated.log [--fern|--contour|--hillside]
// Use one uninterrupted walk per log, from an interior patch to the bank
// and back to the same patch. No timing captures. Native probes are
// envelopes and readbacks, not screenshots or actual leaf opacity.
import {readFileSync} from "node:fs"
function requireThat(ok,tag) {if(!ok) throw new Error(tag)}
function rows(s,token) {
    return s.split(/\r?\n/).filter(l=>l.includes(token+" ")).map(l=>{
        const pairs=l.split(token+" ").at(-1).split(/\s+/).filter(e=>e.includes("=")).map(e=>e.split("="))
        const r=Object.fromEntries(pairs)
        requireThat(Object.keys(r).length===pairs.length,"duplicate field")
        return r
    })
}
function one(s,tag) {
    const a=rows(s,tag)
    requireThat(a.length===1,tag)
    return a[0]
}
function value(k) {
    requireThat(typeof k==="string" && k.length && Number.isFinite(+k),"number")
    return +k
}
function count(k) {
    const n=value(k)
    requireThat(Number.isSafeInteger(n) && n>=0,"count")
    return n
}
function hex(k,n) {
    requireThat(typeof k==="string" && k.length===n && /^[a-f0-9]+$/i.test(k),"hex")
    return BigInt("0x"+k)
}
function xyz(a) {
    const r=a.split(",").map(value)
    requireThat(r.length===3,"position")
    return r
}
const dist=(a,b)=>Math.hypot(...a.map((v,i)=>v-b[i]))
const delta=(a,b)=>Math.abs(((a-b+900)%360)-180)
function arc(m) {
    let k=0,best=0
    for(let i=0n;i<36n;i++) {
        k=(m>>i)&1n ? 0:k+5
        best=Math.max(k,best)
    }
    return best
}
// Report the fern-only intervention independently of any regeneration arm.
// Only a local, order-invariant pose match can establish a changed patch.
const forms=[["SpringVase",3],["HollowVase",3],["CopperCurl",3],["ForkedFan",3],["HoneyRay",1],["AmberRay",1],["MistBell",1],["TideBell",1],["VioletSpire",1],["SnowStar",1],["SilverAir",2],["AutumnAir",2],["SeaComb",2],["PaleComb",2],["BronzeDrop",2],["GreenDrop",2],["HillTuft",2],["LowTuft",2]]
function herbs(log) {
    const entries=rows(log,"WILDWOOD_HERB"), sizes=new Map()
    for(const h of entries) {
        const code=count(h.code), f=forms[code-501]
        requireThat(f && h.form===f[0] && count(h.class)===f[1] && h.lod==="4" &&
            !sizes.has(code) && count(h.stems)>0,"native herb")
        sizes.set(code,+h.stems)
    }
    requireThat(sizes.size===forms.length,"missing Vale batch")
    return sizes
}
function checkTransfer(before,after,b,a) {
    requireThat(!rows(before,"LL_FERN").length,"fern control")
    const t=one(after,"LL_FERN"), n=count(t.moved)
    requireThat(t.full==="0" && n>0 && n<192 && count(t.early)<=n &&
        count(t.air)+count(t.drop)===n,"missing or capped transfer")
    const old=herbs(before), next=herbs(after)
    for(const [k,size] of old) {
        const change=k===504 ? n:k===511 ? -t.air:k===515 ? -t.drop:0
        requireThat(next.get(k)===size+change,"membership")
    }
    for(const token of ["WILDWOOD_REGROWTH","WOODLAND_NURSERY","WOODLAND_BANK","WOODLAND_FRINGE"]) {
        const id=one(before,token).ids
        requireThat(hex(id,16)>0n && one(after,token).ids===id,"prior "+token)
    }
    requireThat(b.total===a.total && JSON.stringify(b.trial)===JSON.stringify(a.trial),"fringe changed")
    for(const q of [...b.a,...a.a]) {
        const m=count(q.fans)+count(q.air)+count(q.drop)
        requireThat(m<=+q.vale && +q.fans<=+q.fern && +q.fern+ +q.air+ +q.drop<=+q.vale &&
            (hex(q.poses,16)!==0n)===(m>0),"registered poses")
    }
    return t
}
function samePatch(q,r) {
    return q.poses===r.poses && +q.fans+ +q.air+ +q.drop===+r.fans+ +r.air+ +r.drop
}
function patchDelta(q,r,t) {
    const air=q.air-r.air,drop=q.drop-r.drop
    requireThat(air>=0 && air<=+t.air && drop>=0 && drop<=+t.drop &&
        r.fans-q.fans===air+drop,"local membership")
    return air+drop
}
function inspect(s,treated) {
    requireThat(!s.includes("LL_STRATA invalid"),"invalid measurement")
    const forest=one(s,"WILDWOOD_FOREST"), river=one(s,"WOODLAND_RIVER"), live=one(s,"WILDWOOD_CANOPY")
    const seats=one(s,"WOODLAND_SEATS"), fringe=one(s,"WOODLAND_FRINGE")
    for(const tag of ["WOODLAND_NURSERY_READY","WOODLAND_FRINGE_READY","WOODLAND_BANK"])
        requireThat(one(s,tag).complete==="1",tag)
    const n=count(river.proposal), roots=rows(s,"WOODLAND_RIVER_SITE"), ids=new Set()
    requireThat(forest.digest==="845b1ddb" && count(forest.trees)===8922+n && count(forest.bodies)===8594+n &&
        seats.total===forest.trees && seats.missing==="0" && live.parents===forest.trees && hex(live.snapshot,16)!==0n &&
        n>0 && n===roots.length,"live roster")
    const sides=[0,0], mature=[], sites=new Map()
    for(const q of roots) {
        requireThat(/^[1-9][0-9]{0,19}$/.test(q.id) && BigInt(q.id)<(1n<<64n) && !ids.has(q.id) && [-1,1].includes(+q.side) &&
            [101,102,202,302].includes(+q.form) && value(q.grade)>=0 && +q.grade<=.52 &&
            value(q.axis_m)>=2.5 && +q.axis_m<=15,"mounted row")
        value(q.along_m)
        ids.add(q.id)
        sites.set(q.id,[q.xyz,q.form,q.side,q.axis_m,q.along_m,q.grade].join("/"))
        const p=xyz(q.xyz)
        if (q.form!=="101" && +q.axis_m<13) {
            sides[+(+q.side>0)]++
            mature.push(p)
        }
    }
    requireThat(sides.every(k=>k>0) && sides.join(",")===river.mature_inside13,"mature sides")
    const trial=rows(s,"WOODLAND_BANK_FRINGE")
    const total=["fir","birch","pine","beech"].reduce((sum,k)=>sum+count(fringe[k]),0)
    requireThat(trial.length===+treated && total>0 && hex(fringe.ids,16)>0n,"fringe arm")
    if (treated) {
        const t=trial[0],families=count(t.families)
        requireThat(families>0 && count(t.stems)>=2*families && +t.stems<=6*families &&
            count(t.offers)>=+t.stems && +t.stems<=total,"family survival")
    }
    const a=rows(s,"LL_STRATA")
    requireThat(a.length>=9 && a.length<384 && a[0].world && !/^0+$/.test(a[0].world),"walk length/world")
    for(const [i,q] of a.entries()) {
        requireThat(/^[0-9a-f]{32}$/i.test(q.world) && q.world===a[0].world && q.digest===forest.digest && q.edition==="1" &&
            q.stamp===live.snapshot && count(q.n)===i,"world or order")
        q.p=xyz(q.xy+","+q.z)
        if(i) requireThat(dist(q.p,a[i-1].p)<=3.5 &&
            (dist(q.p,a[i-1].p)>1.95 || delta(+q.yaw,+a[i-1].yaw)>84.),"movement cut")
        requireThat(Math.abs(value(q.yaw))<=180 && value(q.route_m)>=0 && value(q.shade)>=0 &&
            +q.shade<=1 && value(q.duff)>=0 && +q.duff<=1,"site")
        for (const k of ["bodies","mature","shoots","eye","bank","vale","fern","shrub","leaders","litter","wetland"])
            count(q[k])
        requireThat(+q.mature<=+q.bodies && +q.eye<=+q.shoots && +q.fern<=+q.vale,"layer mismatch")
        hex(q.seats,16)
        const shaft=hex(q.stems,9), mid=hex(q.mid,9), brush=hex(q.growth,9)
        hex(q.crowns,9)
        requireThat((!brush || +q.eye) && (!shaft || +q.bodies) && (!mid || +q.leaders || +q.bank),"empty layer")
        q.gap=arc(shaft|mid|brush)
        const section=hex(q.section,9)
        requireThat((section&brush)===section,"eye section outside reserved radius")
        q.sectionGap=arc(shaft|mid|section)
        q.near=mature.some(p=>dist(p,q.p)<=10)
    }
    // Leave distance to the fitted axis and raw survey distance distinct.
    // A stand may already have river trees before the walk turns.
    // Split at the bank sample nearest halfway along actual ground travel.
    // Both legs still have to revisit positions facing the other way.
    let length=0, at=-1, best=Infinity
    for (const [i,q] of a.entries()) {
        if (i) length+=dist(q.p,a[i-1].p)
        q.metres=length
    }
    for(const [i,q] of a.entries()) {
        const error=Math.abs(q.metres-.5*length)
        if(q.near && +q.mature>0 && error<best) {at=i; best=error}
    }
    requireThat(at>=4 && at<a.length-4 && dist(a[0].p,a[at].p)>=8 && dist(a[0].p,a.at(-1).p)<=3.5,"bank and return")
    const outward=a.slice(0,at),back=a.slice(at+1)
    const shared=outward.filter(q=>back.some(r=>dist(q.p,r.p)<1.6 && delta(+q.yaw,+r.yaw)>135))
    requireThat(shared.length>=3 && shared.some(q=>+q.shade>=.4 && +q.bodies>0) &&
        shared.some(q=>+q.fern || +q.shrub || +q.litter || +q.vale),"reverse sample")
    return {forest,live,fringe,trial:trial[0],total,a,at,shared:shared.length,ids,sites}
}
function compare(before,after,mode="") {
    const hill=mode==="--hillside"
    requireThat(!mode || hill || mode==="--fern" || mode==="--contour","unknown comparison")
    const fern=mode==="--fern", contour=mode==="--contour"
    const fringe=contour || (fern && rows(before,"WOODLAND_BANK_FRINGE").length>0)
    const b=inspect(before,fringe), a=inspect(after,!hill && (!fern || fringe))
    requireThat(!rows(before,"WOODLAND_HILLSIDE").length &&
        rows(after,"WOODLAND_HILLSIDE").length===+hill,"unexpected slope treatment")
    if (hill) {
        // Both use stock nursery and the new physical river edition.
        // Isolate the hillside before testing it in combination.
        const z=one(after,"WOODLAND_HILLSIDE")
        const groups=count(z.groups), n=count(z.families), total=count(z.stems)
        requireThat(n>0 && n<=groups && total>=2*n && total<=6*n && count(z.offers)>=total &&
            +z.offers<=6*groups && z.prefix===b.fringe.ids && a.total===b.total+total &&
            count(a.fringe.patches)===count(b.fringe.patches)+n,"dry families")
        for(const key of ["fir","birch","pine","beech"]) requireThat(+a.fringe[key]>=+b.fringe[key],"lost stem")
        for(const tag of ["WILDWOOD_REGROWTH","WOODLAND_NURSERY","WOODLAND_BANK"]) {
            const id=one(before,tag).ids
            requireThat(hex(id,16)>0n && one(after,tag).ids===id,"prior "+tag)
        }
        const old=herbs(before), next=herbs(after)
        for(const [code,size] of old) requireThat(next.get(code)===size,"ground batches")
    } else if (contour) {
        const x=one(before,"WOODLAND_CONTOUR"),y=one(after,"WOODLAND_CONTOUR")
        requireThat(x.active==="0" && x.candidates==="0" && y.active==="1" && count(y.candidates)>0 &&
            hex(x.posed,16)>0n && hex(y.posed,16)>0n && x.posed!==y.posed,"contour absent")
        requireThat(hex(b.trial.prefix,16)>0n && b.trial.prefix===a.trial.prefix &&
            b.total-b.trial.stems===a.total-a.trial.stems,"original fringe")
        for(const tag of ["WILDWOOD_REGROWTH","WOODLAND_NURSERY","WOODLAND_BANK"]) {
            const id=one(before,tag).ids
            requireThat(hex(id,16)>0n && one(after,tag).ids===id,"prior "+tag)
        }
        const old=herbs(before), next=herbs(after)
        for(const [code,size] of old) requireThat(next.get(code)===size,"ground batches")
    } else if (fern) {
        const x=rows(before,"WOODLAND_CONTOUR"),y=rows(after,"WOODLAND_CONTOUR")
        requireThat(x.length<2 && JSON.stringify(x)===JSON.stringify(y),"different slope arm")
    } else {
        requireThat(!rows(after,"WOODLAND_CONTOUR").some(q=>q.active!=="0"),"mixed nursery arms")
    }
    const middle=one(before,"WOODLAND_MIDSTORY"), next=one(after,"WOODLAND_MIDSTORY")
    requireThat(middle.ready==="1" && next.ready==="1" && count(middle.count)>0 && middle.count===next.count &&
        hex(middle.ids,16)>0n && middle.ids===next.ids,"midstory control")
    const transfers=fern ? checkTransfer(before,after,b,a):null
    if(!fern) requireThat(!rows(before,"LL_FERN").length && !rows(after,"LL_FERN").length,"mixed comparison")
    requireThat(hex(b.forest.ids,16)===hex(a.forest.ids,16) && b.live.snapshot===a.live.snapshot && b.forest.ids===a.forest.ids &&
        (fern || contour || hill || (b.fringe.ids===a.trial.prefix && b.total+ +a.trial.stems===a.total)) &&
        b.ids.size===a.ids.size && [...b.ids].every(k=>a.sites.get(k)===b.sites.get(k)),"prior rights")
    const result=[], seen=[]
    for(const back of [false,true]) {
        const leg=x=>back?x.a.slice(x.at):x.a.slice(0,x.at+1)
        const control=leg(b), trial=leg(a)
        const matched=[]
        let cursor=0
        for (const q of control) {
            const n=trial.findIndex((r,i)=>i>=cursor && dist(q.p,r.p)<=.5 && delta(+q.yaw,+r.yaw)<=7.5 &&
                r.seats===q.seats && r.bodies===q.bodies)
            if(n<0) continue
            matched.push([q,trial[n]])
            cursor=n+1
        }
        requireThat(matched.length>=Math.max(4,.6*Math.max(control.length,trial.length)) &&
            matched.some(pair=>pair.every(r=>r.near)),"short or unmatched leg")
        const local=fern ? matched.filter(([q,r])=>samePatch(q,r)):[]
        const changes=local.filter(([q,r])=>patchDelta(q,r,transfers)>0)
        seen.push(changes.filter(p=>p.every(q=>q.near)))
        const mean=(k,index)=>+(matched.reduce((s,p)=>s+ +p[index][k],0)/matched.length).toFixed(2)
        const bankOnly=matched.filter(([q,r])=>q.near && r.near)
        const localMean=(k,i)=>+(bankOnly.reduce((s,p)=>s+ +p[i][k],0)/bankOnly.length).toFixed(2)
        const approach=hill ? matched.filter(([q,r])=>q.route_m>24 && r.route_m>24 &&
            q.shade>=.14 && r.shade>=.14 && !q.near && !r.near):[]
        if(hill)requireThat(approach.length>=2,"unseen dry approach")
        const flank=(k,i)=>+(approach.reduce((s,p)=>s+ +p[i][k],0)/approach.length).toFixed(2)
        result.push({back,matched:matched.length,control:control.length,trial:trial.length,
            gapDeg:[mean("gap",0),mean("gap",1)],sectionDeg:[mean("sectionGap",0),mean("sectionGap",1)],
            shoots:[mean("shoots",0),mean("shoots",1)],
            eye:[mean("eye",0),mean("eye",1)],ferns:[mean("fern",0),mean("fern",1)],
            ...(hill ? {flankSamples:approach.length,flankGap:[flank("sectionGap",0),flank("sectionGap",1)],
                flankEye:[flank("eye",0),flank("eye",1)]}:{}),
            ...(contour ? {bankSamples:bankOnly.length,bankGap:[localMean("sectionGap",0),localMean("sectionGap",1)],
                bankEye:[localMean("eye",0),localMean("eye",1)]}:{}),
            ...(fern ? {sameGround:local.length,changedSamples:changes.length,bankSamples:seen.at(-1).length}:{})})
    }
    if(fern) requireThat(seen[0].some(p=>seen[1].some(t=>p.every((q,i)=>
        samePatch(q,t[i]) && q.fans===t[i].fans && q.air===t[i].air && q.drop===t[i].drop &&
        dist(q.p,t[i].p)<1.6 && delta(+q.yaw,+t[i].yaw)>135))),"no returned fern patch at bank")
    return result
}
export {compare}
const read=f=>readFileSync(f,"utf8")
if (process.argv[1]?.replaceAll("\\","/").endsWith("/WalkPair.mjs"))
    console.log(JSON.stringify(compare(read(process.argv[2]),read(process.argv[3]),process.argv[4])))
