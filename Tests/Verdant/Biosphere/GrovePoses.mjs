// Companion to Tests/Landscape/CanopyGroves.py. The native log contains
// logical component transforms, never the renderer's packed instance order.
import { readFileSync } from 'node:fs'
import { resolve } from 'node:path'
import { fileURLToPath } from 'node:url'

const forms = [113, 314, 114, 315]
const models = ['SM_Compact_SpindleFir', 'SM_Brushwood_Goldstem',
    'SM_Pocket_FiveNeedle', 'SM_Brushwood_CopperBud']
const original = [
    { counts: [482,1132,778,1275], patches: 1452, offers: 4038, ids: 'd350b4ec057a5a73' },
    { counts: [111,255,232,298], patches: 397, offers: 1004, ids: '41ef592e84629f47' },
]
const fields = ['fir','birch','pine','beech']
const offset = 14695981039346656037n
const fold = (h, v) => BigInt.asUintN(64, (h ^ BigInt(v)) * 1099511628211n)
const hex = h => h.toString(16).padStart(16, '0')
const sum = a => a.reduce((x,y) => x+y, 0)
function need(ok, reason) { if (!ok) throw Error(reason) }

function unpack(line, keys) {
    const pairs = line.split(' ').slice(1).map(token => token.split('='))
    const values = Object.fromEntries(pairs)
    need(pairs.length === Object.keys(values).length &&
        pairs.every(p => p.length === 2 && p[1]) &&
        (!keys || Object.keys(values).join(' ') === keys), 'invalid ' + line)
    return values
}

// Check the exact Wildwood scatter address. The older ID fold alone cannot
// detect a different parent or an alias between arcs and display groups.
function owner(row) {
    const id = BigInt(row.id), parent = BigInt(row.parent)
    const u = Number(parent & 65535n), v = Number((parent >> 16n) & 65535n)
    const arc = Number((id >> 24n) & 255n) - 0xc3
    need((id >> 32n) === 204n && (parent >> 32n) === 204n &&
        u >= 1 && u <= 308 && v >= 1 && v <= 308 && arc >= 0 && arc <= 2 &&
        Number((id >> 6n) & 0x3ffffn) === (v-1)*308+u-1 &&
        Number((id & 63n) >= 36n) === +row.layer, 'owner address ' + row.id)
    return arc
}

function layer(index, raw, summary, legacy, spec, seen, added) {
    const set = unpack(summary, 'layer count original ids all')
    const originalCount = sum(spec.counts), lines = []
    const counts = [0,0,0,0]
    let h = offset, source = -1, family = -1, n = 0, patches = 0, parent, arc, lastId, first
    need(+set.layer === index && +set.count === raw.length && +set.original === originalCount &&
        raw.length === originalCount + added.count && set.ids === spec.ids &&
        +legacy.candidates === spec.offers + added.offers, 'layer totals')
    for (const line of raw) {
        const row = unpack(line, 'layer id parent code group ordinal source family extra xyz scale yaw mesh')
        const i = +row.group, extra = lines.length >= originalCount
        need([row.layer,row.id,row.parent,row.code,row.group,row.ordinal,row.source,row.family,row.extra]
            .every(s => /^(0|[1-9]\d*)$/.test(s) && Number.isSafeInteger(+s)), 'integer field')
        need(+row.layer === index && forms[i] === +row.code && models[i] === row.mesh &&
            +row.ordinal === counts[i] && (counts[i] >= spec.counts[i]) === extra &&
            +row.extra === Number(extra) && (+row.source >= spec.offers) === extra &&
            +row.source > source && +row.source < +legacy.candidates &&
            !seen.has(row.id), 'order or identity ' + row.id)
        const axis = row.xyz.split(',')
        need(axis.length === 3 && [...axis, row.scale, row.yaw].every(s => /^-?\d+\.\d{12}$/.test(s)) &&
            Math.abs(+axis[0]) < 477 && Math.abs(+axis[1]) < 477 && Math.abs(+axis[2]) < 512 &&
            +row.scale >= .89999 && +row.scale <= 1.06001 && Math.abs(+row.yaw) <= 180.00001,
            'pose ' + row.id)
        const a = owner(row)
        if (lines.length === originalCount) need(family !== +row.family, 'split family')
        if (+row.family !== family) {
            need(+row.family > family && (n >= 2 || n === 0), 'family order')
            family = +row.family
            first = +row.source
            parent = row.parent
            arc = a
            ++patches
            n = 0
        }
        need(row.parent === parent && a === arc && +row.source-first < 6 &&
            (n === 0 || BigInt(row.id) > lastId) && ++n <= 6, 'sibling ' + row.id)
        lastId = BigInt(row.id)
        source = +row.source
        counts[i]++
        seen.add(row.id)
        lines.push(line)
        h = fold(fold(h, row.id), row.code)
        if (lines.length === originalCount) {
            need(hex(h) === spec.ids && patches === spec.patches &&
                counts.every((c,j) => c === spec.counts[j]), 'original membership')
        }
    }
    need(n >= 2 && patches === spec.patches + added.families && patches === +legacy.patches &&
        fields.every((key,i) => +legacy[key] === counts[i]) &&
        set.all === hex(h) && legacy.ids === set.all, 'registered layer mismatch')
    return { lines, counts, ids: set.all }
}

// ReadGroves visits the appended rows in species order, after the pose
// stream. Compare the same logical components across both independent reads.
function matchRoots(roots, extra) {
    const index = new Map()
    for (const line of extra) {
        const p = unpack(line)
        index.set(p.code+'-'+p.ordinal,p)
    }
    need(index.size === roots.length, 'lost root')
    for (const root of roots) {
        const key = root.form+'-'+root.ordinal, p = index.get(key)
        const xyz = root.xyz.split(',')
        need(p && xyz.length === 3 && xyz.every((v,i) => Math.abs(+v-p.xyz.split(',')[i]) <= .000005001)
            && Math.abs(+root.radius-.6*p.scale) <= .000005001, 'registered root mismatch '+key)
        index.delete(key)
    }
}

function read(data, enabled, back, specs = original) {
    need(!/GROVE_INVALID|GROVE_STAND invalid/.test(data), 'registration refused')
    const rows = []
    for (const line of data.split(/\r?\n/)) {
        const match = line.match(/LogTemp: Display: ((?:GROVE_(?:POSE|SET|ROOT|STAND)|WOODLAND_(?:BRUSHWOOD|NURSERY|NURSERY_READY|FRINGE|FRINGE_READY)|WILDWOOD_CANOPY|LL_CROSS)\b.*)$/)
        if (match) rows.push(match[1].trimEnd())
    }
    let cursor = 0
    function take(tag, keys) {
        const line = rows[cursor++]
        need(line?.startsWith(tag + ' '), 'expected ' + tag)
        return keys === false ? line : unpack(line, keys)
    }
    const trees = take('WILDWOOD_CANOPY')
    need(trees.parents === '8922' && trees.snapshot === '7a44f0a524e30890', 'wrong canopy')
    const seen = new Set(), layers = []
    let prefixPose
    for (const index of [0,1]) {
        const name = index ? 'WOODLAND_FRINGE' : 'WOODLAND_NURSERY'
        const raw = []
        while (rows[cursor]?.startsWith('GROVE_POSE ')) raw.push(take('GROVE_POSE', false))
        const set = take('GROVE_SET', false)
        const added = { count: 0, families: 0, offers: 0 }
        if (!index) {
            const palette = take('WOODLAND_BRUSHWOOD')
            need(palette.active === '1' && palette.groups === '2', 'changed palette')
        } else {
            const roots = []
            while (rows[cursor]?.startsWith('GROVE_ROOT ')) roots.push(take('GROVE_ROOT'))
            matchRoots(roots, raw.slice(sum(specs[index].counts)))
            const stand = take('GROVE_STAND')
            need(stand.active === String(+enabled) && stand.prefix === specs[1].ids &&
                +stand.original === sum(specs[1].counts) && /^[0-9a-f]{16}$/.test(stand.poses) &&
                stand.poses !== '0000000000000000', 'wrong stand')
            prefixPose = stand.poses
            added.count = +stand.stems
            added.families = +stand.families
            added.offers = +stand.offers
            need([...Object.values(added), +stand.draws].every(x => Number.isSafeInteger(x) && x >= 0) &&
                added.count >= 2*added.families && added.count <= 6*added.families &&
                added.count <= added.offers && added.offers <= 6*+stand.draws &&
                +stand.draws <= 8922 && (enabled || +stand.draws === 0), 'bad appended counts')
        }
        layers.push(layer(index, raw, set, take(name), specs[index], seen, added))
        need(take(name+'_READY').complete === '1', 'unpublished layer')
    }
    const cross = take('LL_CROSS')
    need(cursor === rows.length && cross.reverse === String(+back) && cross.treatment === '0' &&
        cross.digest === '845b1ddb' && /^\d+$/.test(cross.arm) &&
        data.indexOf('LogExit: Exiting.') > data.indexOf('LL_CROSS '), 'incomplete walk')
    return { layers, prefixPose, arm: cross.arm }
}

function extendsRun(base, other, exact) {
    need(base.arm === other.arm && base.prefixPose === other.prefixPose, 'changed stand or walk')
    base.layers.forEach(({lines}, i) => {
        const next = other.layers[i].lines
        need(exact ? next.length === lines.length : next.length >= lines.length, 'lost layer')
        for (let j = 0; j < lines.length; ++j)
            need(lines[j] === next[j], 'changed shoot at layer ' + i + ' row ' + j + ' ' + lines[j])
    })
}

function compare(paths, load, specs = original) {
    need(paths.length === 4 || paths.length === 6, 'control out/back, slope out/back, optional sheltered out/back')
    const summary = []
    let previous
    for (let i = 0; i < paths.length; i += 2) {
        const forward = read(load(paths[i]), i > 0, false, specs)
        const reverse = read(load(paths[i+1]), i > 0, true, specs)
        extendsRun(forward, reverse, true)
        if (previous) extendsRun(previous, forward, false)
        previous = forward
        summary.push({arm: forward.arm, layers: forward.layers.map(({counts,ids}) => ({ counts, ids }))})
    }
    return summary
}

function selfTest() {
    // Tiny synthetic families, real seed/address encoding. No production
    // signature or rendered, packed or gameplay evidence is implied.
    const specs = [0,1].map(() => ({ counts:[1,1,1,1], patches:2, offers:5 }))
    const stamp = '0123456789abcdef'
    function fixture(pairs, back) {
        const out = ['WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 bytes=1036680']
        for (const i of [0,1]) {
            const n = 4+i*pairs*2, extra = n-4, counts = [0,0,0,0]
            let hash = offset
            for (let j = 0; j < n; ++j) {
                const family = i*8+(j>>1)
                const parent = (204n<<32n) + 65537n + BigInt(family)
                const id = (204n<<32n) + 0xc3000000n + BigInt(family*64+(j%2)+i*36)
                const g = j%4, code = forms[g]
                hash = fold(fold(hash,id),code)
                if (j === 3) specs[i].ids = hex(hash)
                out.push('GROVE_POSE layer='+i+' id='+id+' parent='+parent+' code='+code+
                    ' group='+g+' ordinal='+(counts[g]++)+' source='+(j+(j>=4?1:0))+
                    ' family='+family+' extra='+Number(j>=4)+' xyz=1.000000000000,-2.000000000000,8.000000000000'+
                    ' scale=0.990000000000 yaw=-12.000000000000 mesh='+models[g])
            }
            out.push('GROVE_SET layer='+i+' count='+n+' original=4 ids='+specs[i].ids+' all='+hex(hash))
            for (let j=0; j<extra; ++j) out.push('GROVE_ROOT form='+forms[j]+
                ' ordinal=1 xyz=1.00000,-2.00000,8.00000 top=1.50000 radius=0.59400')
            if (i) out.push('GROVE_STAND active='+Number(pairs>0)+' prefix='+specs[i].ids+
                ' poses='+stamp+' original=4 draws='+pairs+' offers='+extra+' families='+pairs+' stems='+extra)
            else out.push('WOODLAND_BRUSHWOOD active=1 groups=2')
            const name = i?'WOODLAND_FRINGE':'WOODLAND_NURSERY'
            out.push(name+' patches='+(n/2)+' '+fields.map((k,g) => k+'='+counts[g]).join(' ')+
                ' ids='+hex(hash)+' candidates='+(5+extra))
            out.push(name+'_READY complete=1')
        }
        out.push('LL_CROSS arm=1 digest=845b1ddb reverse='+Number(back)+' treatment=0')
        return out.map(x => '[UTC][135]LogTemp: Display: '+x+'\n').join('')+'LogExit: Exiting.\n'
    }
    const logs = [0,1,2].flatMap(i => [fixture(i,false), fixture(i,true)])
    const test = a => compare(a, x=>x, specs)
    test(logs.slice(0,4))
    test(logs)
    let refused = 0
    function reject(change) {
        try { test(change) } catch { ++refused; return }
        throw Error('invalid stream accepted')
    }
    for (const [from,to] of [
        ['ordinal=0','ordinal=1'], ['source=1','source=0'], ['family=0','family=2'],
        ['extra=1','extra=0'], ['layer=1','layer=0'], ['code=113','code=114'],
        ['parent=876173393921','parent=876173393922'], [models[1],models[0]],
        ['yaw=-12.','yaw=-13.'], ['1.000000000000','1.000000000001'],
        ['scale=0.990','scale=0.991'], ['GROVE_SET','GROVE_INVALID'],
        ['GROVE_SET','LOST'], ['GROVE_STAND','LOST'], ['GROVE_POSE','LOST'],
        ['7a44f0a524e30890','37f8dcdcd38c090e'], ['all=','all=f'],
        ['GROVE_ROOT','LOST'], ['radius=0.59400','radius=0.59401'],
        ['xyz=1.00000,-','xyz=1.00001,-'], ['complete=1','complete=0'], ['LogExit: Exiting.','']
    ]) {
        const copy = logs.slice()
        copy[3] = copy[3].replace(from,to)
        need(copy[3] !== logs[3], 'fixture missing '+from)
        reject(copy)
    }
    const edited = logs.map((s,i) => i>=4 ? s.replace('extra=1 xyz=1.', 'extra=1 xyz=3.').replace('xyz=1.00000,-','xyz=3.00000,-') : s)
    reject(edited)
    reject(logs.map((s,i) => i>=2 ? s.replace('yaw=-12.', 'yaw=-11.') : s))
    reject(logs.slice(0,3))
    return {syntheticPairs:[2,3],refused}
}

export function compareGroves(paths) {
    return compare(paths, p => readFileSync(p, 'utf8'))
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
    const args = process.argv.slice(2)
    console.log(JSON.stringify(args.length === 1 && args[0] === '--self-test' ?
        selfTest() : compareGroves(args)))
}
