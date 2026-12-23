"""Survey plots only. Read Regions.cpp and Exclusions.cpp outputs, never saves."""
import base64
import csv
import json
import struct
import sys
from pathlib import Path


def samples(folder):
    grid = {}
    for y in range(3):
        for x in range(2):
            with (folder / f"Terra1166_x{x}_y{y}.csv").open() as data:
                rows = list(csv.reader(data))
            assert len(rows) == 127**2
            for i, row in enumerate(rows):
                key = 126*x+i%127, 126*y+i//127
                a, b, loose, _, locked, _, scour = map(float, row)
                assert not locked or a == b
                assert grid.setdefault(key, (a, b, loose-scour, locked)) == (a, b, loose-scour, locked)
    assert len(grid) == 253*379
    terrain = [grid[x, y] for y in range(379) for x in range(253)]
    rock = []
    for line in (folder / "Exposure.txt").read_text().splitlines():
        if line.startswith("sample "):
            x, y, z, lift = map(float, line.split()[1:])
            assert (x, y) == (48+len(rock)%129/8, -92+len(rock)//129/8)
            rock.append((z, z+lift, 0., 0.))
    assert len(rock) == 129*97
    print("Verified", len(terrain), "regional samples and", len(rock), "surface samples")

    def pack(data):
        records = (struct.pack("<fffB", a, b, net, int(lock)) for a, b, net, lock in data)
        return base64.b64encode(b"".join(records)).decode()
    return json.dumps([pack(terrain), pack(rock)])


PAGE = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Windward · Terrain sections</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f5f4ef;color:#172c31;font:16px/1.45 system-ui,sans-serif}
main{max-width:1340px;margin:auto;padding:32px}h1{font:normal clamp(30px,4vw,48px)/1.1 Georgia,serif;letter-spacing:-.025em;margin:10px 0}
header,section{display:flex;justify-content:space-between;gap:18px;align-items:center;flex-wrap:wrap}
small,b,label{font-size:12px;font-weight:650;letter-spacing:.08em;text-transform:uppercase}
small{color:#516a68}p{margin:7px 0 16px;color:#46605f;font-size:14px;max-width:75ch}
select{background:#fff;color:inherit;border:1px solid #95a7a0;border-radius:6px;padding:10px;font:inherit}
.layout{display:grid;gap:24px;grid-template-columns:1fr 1fr 1.28fr;margin-top:26px}
article{min-width:0}aside{background:white;border:1px solid #e3e5dd;border-radius:8px;padding:20px;align-self:start}
.map{position:relative;margin-top:10px}.map canvas{display:block;width:100%;cursor:crosshair}
.line{position:absolute;height:1px;background:white;box-shadow:0 1px 2px #132e32;left:0;right:0;pointer-events:none}
#plot{width:100%;display:block;margin:12px 0}input{width:100%;accent-color:#235f62}
#legend{height:9px;border-radius:5px;margin-top:16px}#note{font-variant-numeric:tabular-nums;min-height:3em}
#difference{font:normal 33px Georgia,serif;color:#99522b}hr{height:1px;border:0;background:#e0e5de;margin:20px 0}
.key{display:flex;justify-content:space-between;font:12px system-ui;color:#506462}
@media(max-width:870px){main{padding:18px}.layout{grid-template-columns:1fr 1fr;gap:10px}aside{grid-column:1/3}b{font-size:11px}}
</style><main><header><div><small>Verdant Terra &nbsp; / &nbsp; Windward · 84a44bd3</small>
<h1>Where the ground changes</h1></div><select id="view" aria-label="Surface comparison">
<option>Valley · height</option><option>Valley · change</option><option>Valley · sediment balance</option>
<option>Outcrop · cosmetic relief</option></select></header>
<p id="intro"></p>
<div class="layout">
<article><b id="first"></b><div class="map"><canvas id="a"></canvas><div class="line"></div></div></article>
<article><b id="second"></b><div class="map"><canvas id="b"></canvas><div class="line"></div></div></article>
<aside><small id="station"></small><h1 id="difference"></h1><div id="note"></div>
<canvas id="plot" width="760" height="390" aria-label="East-west cross section"></canvas>
<section><label for="slice">Section along X</label><b id="y"></b></section>
<input id="slice" type="range" min="0"><p>Move the pointer across either map to inspect a point. Drag the slider to move the section.</p>
<hr><b id="unit"></b><div id="legend"></div><div id="labels" class="key"></div>
<p id="method"></p><hr><small>Isolated numerical comparison</small>
<p>Full-precision source samples plotted at matched coordinates. These charts do not establish gameplay appearance, collision or travel safety.</p>
</aside></div></main>
<script>
const $=id=>document.getElementById(id), records=DATA.map(s=>new DataView(Uint8Array.from(atob(s),c=>c.charCodeAt(0)).buffer))
const elevation=['#335c79','#a5bcbc','#94ab8a','#6e917a','#807a59','#b5a57c','#ddcead','#fbf8ea']
const diverge=['#175c83','#7dafbe','#efeee6','#ce9766','#8c3e23'], relief=['#1a3a42','#528780','#dfca83','#fff4d7']
let w,h,field,mode,step,x0,y0,row,col,rock
const read=(x,y,k)=>field.getFloat32((x+y*w)*13+4*k,true)
const clamp=(v,n)=>Math.max(0,Math.min(n-1,v))
function tint(v,stops){
 const t=Math.max(0,Math.min(.999999,v))*(stops.length-1),i=Math.floor(t)
 return [1,3,5].map(k=>{let a=parseInt(stops[i].slice(k,k+2),16),b=parseInt(stops[i+1].slice(k,k+2),16);return a+(b-a)*(t-i)})
}
function map(id,k){
 let c=$(id);c.width=w;c.height=h;let g=c.getContext('2d'),img=g.createImageData(w,h)
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
 let a=read(x,y,0),b=read(x,y,1),z=k?b:a,rgb
 if(rock)rgb=tint(k?(b-a)/.05:0,relief)
 else if(mode===1&&k)rgb=tint(.5+(b-a)/34,diverge)
 else if(mode===2&&k)rgb=tint(.5+read(x,y,2)/.28,diverge)
 else rgb=tint((z+10)/110,elevation)
 img.data.set([...rgb,255],(y*w+x)*4)}
 g.putImageData(img,0,0)
 c.onpointermove=e=>{let r=c.getBoundingClientRect();col=clamp(Math.floor(w*(e.clientX-r.left)/r.width),w)
 row=clamp(Math.floor(h*(e.clientY-r.top)/r.height),h);draw()}
}
function draw(){
 $('slice').value=row
 let x=x0+col*step,y=y0+row*step,a=read(col,row,0),b=read(col,row,1),net=read(col,row,2)
 document.querySelectorAll('.line').forEach(e=>e.style.top=(row+.5)*100/h+'%')
 $('y').textContent='Y '+y+' m'
 $('station').textContent='X '+x+' m    /    Y '+y+' m'
 let value=mode===2?net:b-a
 $('difference').textContent=(value>0?'+':'')+(rock||mode===2?(value*1000).toFixed(1)+' mm':value.toFixed(2)+' m')
 $('note').textContent=rock?'Lift above the existing ground':mode===2?'Deposited thickness minus scour':'Base '+a.toFixed(2)+' m   ·   Proposal '+b.toFixed(2)+' m'+(field.getUint8((row*w+col)*13+12)?'   ·   Protected':'')
 let g=$('plot').getContext('2d');g.clearRect(0,0,760,390)
 let xs=i=>76+650*i/(w-1),ys=z=>313-263*(z+(rock?0:10))/(rock?55:110)
 g.font='22px system-ui';g.fillStyle='#526461';g.strokeStyle='#e1e7e4'
 for(let z of rock?[0,25,50]:[0,25,50,75,100]){let ordinate=ys(z);g.fillText(z,8,ordinate+7);g.beginPath();g.moveTo(76,ordinate);g.lineTo(726,ordinate);g.stroke()}
 for(let k of [0,1]){
 g.beginPath();g.strokeStyle=k?'#b4582c':'#225c6a';g.lineWidth=k?4:6
 for(let i=0;i<w;i++){let z=read(i,row,k);if(rock)z=(z-read(i,row,0))*1000;g.lineTo(xs(i),ys(z))}g.stroke()
 g.fillStyle=g.strokeStyle;g.fillText(k?(rock?'Surface':'Proposal'):'Base',k?410:218,28)}
 g.strokeStyle='#82928c';g.lineWidth=2;g.beginPath();g.moveTo(xs(col),45);g.lineTo(xs(col),328);g.stroke()
 g.fillStyle='#526461';g.fillText(x0+' m',76,370);g.fillText(x0+(w-1)*step+' m',646,370);g.fillText(rock?'mm':'m',8,27)
}
function setup(){
 mode=$('view').selectedIndex;rock=mode===3;field=records[+rock];w=rock?129:253;h=rock?97:379;step=rock?.125:1;x0=rock?48:-126;y0=rock?-92:-126
 row=rock?45:282;col=rock?43:146;$('slice').max=h-1
 $('intro').textContent=rock?'16 × 12 m · 12.5 cm samples · Surface lift only. Five test masks include two reported boulder centres with synthetic radii.':'252 × 378 m · 1 m samples · +Y runs down the page. Isolated relief proposal with the original arrival, ford and waterline protected.'
 $('first').textContent=rock?'Stock · no lift':'Base · elevation'
 $('second').textContent=['Proposed elevation','Elevation change','Net sediment','Masked stone lift'][mode]
 $('method').textContent=['Both maps share one elevation scale. The plot compares corresponding heights in metres.','Blue indicates lower ground. Rust indicates higher ground. The left map shows base elevation.','Blue indicates net scour. Rust indicates net deposition. The colour scale clips at ±140 mm. The section shows elevation.','Both maps show vertical cosmetic lift. The physical surface is unchanged.'][mode]
 $('unit').textContent=['Elevation · m','Change · m','Net sediment · mm','Lift · mm'][mode]
 $('legend').style.background='linear-gradient(90deg,'+(rock?relief:mode?diverge:elevation).join(',')+')'
 $('labels').innerHTML=[['−10','45','100'],['−17','0','+17'],['−140','0','+140'],['0','25','50']][mode].map(v=>'<span>'+v+'</span>').join('')
 map('a',0);map('b',1);draw()
}
$('view').onchange=setup;$('slice').oninput=e=>{row=Number(e.target.value);draw()};setup()
</script></html>"""

if __name__ == "__main__":
    root = Path(sys.argv[1])
    with (root / "Comparison.html").open("x", encoding="utf-8") as output:
        output.write(PAGE.replace("DATA", samples(root)))
