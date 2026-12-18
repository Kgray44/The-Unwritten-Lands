"""Render the Windward reference lattice from Tests/Ridge.cpp built with WINDWARD_MAP."""
import argparse
import base64
from pathlib import Path
import struct

PAGE="""<!doctype html><html lang="en"><meta charset="utf-8">
<title>Windward · Field atlas</title>
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
*{box-sizing:border-box}body{background:#101f23;color:#ede9d8;font:16px/1.55 system-ui,sans-serif;margin:0 auto;padding:3vw;max-width:1280px}
header,nav,.row{display:flex;justify-content:space-between;gap:10px;align-items:center;flex-wrap:wrap}
h1,h2,p{margin:0}h1,h2{font:normal 50px/1.2 Georgia,serif}h2{font-size:30px}
small,.tag{color:#aac5bf;font-size:12px;letter-spacing:1.7px;text-transform:uppercase}
main{display:grid;grid-template-columns:1.35fr 1fr;gap:3vw;margin-top:22px;align-items:start}
button{appearance:none;background:transparent;color:inherit;font:inherit;border:1px solid #52706e;border-radius:5px;padding:7px 12px;cursor:pointer}
button:hover,button[aria-pressed=true]{background:#edd397;color:#152227;border-color:#edd397}
figure{margin:0;position:relative}#map{border:1px solid #597777;border-radius:5px;cursor:crosshair;touch-action:manipulation}
canvas{width:100%;display:block}section{padding:18px 0;border-top:1px solid #426064}p{color:#c2d4cd}
#places button{font-size:14px}#places{justify-content:flex-start;margin-top:12px}#reading{font-size:22px;margin:10px 0;color:#f3d9a4}
.caption{font-size:14px;margin-top:10px;color:#a1c2be}#profile{margin:10px 0}b{color:#edd397}
@media(max-width:820px){main{grid-template-columns:1fr}h1{font-size:42px}header{gap:18px}body{padding:18px}}
</style>
<header><div><div class="tag">The Unwritten Lands &nbsp; / &nbsp; Field atlas &nbsp; 082</div><h1>Windward</h1></div>
<nav id="layers" aria-label="Terrain layer"><button>081 · Before</button><button>082 · Now</button><button>Change</button></nav></header>
<main><figure>
<canvas id="map" width="1028" height="1028" aria-label="Elevation map. Select a point or move the cursor with arrow keys." tabindex="0"></canvas>
<figcaption class="caption" id="legend"></figcaption></figure>
<aside><section><small>Seed 1166 &nbsp; / &nbsp; 4 m grid</small><h2 id="place"></h2>
<div id="reading" aria-live="polite"></div><p id="direction"></p>
<nav id="places" aria-label="Reference locations"><button>Highest crest</button><button>Right ridge</button><button>Back ridge</button><button>Arrival</button></nav></section>
<section><small>Elevation from arrival</small><canvas width="840" height="326" id="profile" aria-label="Old and new heights in metres along the selected line"></canvas>
<div class="row"><span style="color:#9dcacb">– – 081 &nbsp; Recipe 5</span><b>—— 082 &nbsp; Recipe 7</b></div>
<p class="caption">Select any point on the map. Bearings assume you start facing the cove. The line gives straight-line distance, so allow for slopes and obstacles.</p></section>
<section><h2>What changed</h2><p>The highest crest fell from 96.69 m to 88.36 m. Across the island 5,024 grid points moved by more than a metre. Arrival and the low shores stayed fixed.</p>
<p class="caption">Generated from both Unreal terrain recipes before river carving and vegetation. The riverbed, waves, paths and individual rocks are outside this survey.</p></section></aside></main>
<script>
const bytes=Uint8Array.from(atob('DATA_HERE'),x=>x.charCodeAt(0)), data=new DataView(bytes.buffer)
const $=id=>document.getElementById(id), m=$('map'),ctx=m.getContext('2d'),p=$('profile').getContext('2d')
const n=257, size=1028, clamp=x=>Math.max(0,Math.min(256,x)), point=(x,y,k)=>data.getInt16((clamp(x)+clamp(y)*n)*4+2*k,true)/100
let layer=1,px=149,py=89,active=0
const places=[[149,89],[134,164],[77,124],[128,128]]
const bg=document.createElement('canvas');bg.width=bg.height=size
const g=bg.getContext('2d'),mix=(a,b,t)=>a.map((v,i)=>v+(b[i]-v)*t)
function terrain(){
 const frame=g.createImageData(size,size)
 for(let j=0;j<size;j++)for(let i=0;i<size;i++){
  const x=clamp(256.375-j/4),y=clamp(i/4-.375),u=Math.floor(x),v=Math.floor(y),a=x-u,b=y-v
  function interp(k){const low=point(u,v,k),right=point(u+1,v,k),top=point(u,v+1,k)
   return a+b<=1?low+a*(right-low)+b*(top-low):point(u+1,v+1,k)*(a+b-1)+right*(1-b)+top*(1-a)}
  const old=interp(0),now=interp(1),z=layer?now:old,h=layer?1:0
  const sx=(point(u+1,v,h)-point(u-1,v,h))/8,sy=(point(u,v+1,h)-point(u,v-1,h))/8
  let rgb,light=Math.max(.49,Math.min(1.35,(1-.54*sx+.56*sy)/Math.sqrt(1+sx*sx+sy*sy)))
  if(z<0){rgb=mix([54,126,132],[12,47,58],Math.min(1,-z/17));light=1}
  else if(layer==2){let d=now-old;rgb=mix([65,92,87],d>0?[97,207,221]:[255,157,83],Math.min(1,Math.abs(d)/6));light=.68+.32*light}
  else if(z<3)rgb=mix([239,217,159],[139,159,113],z/3)
  else if(z<34)rgb=mix([139,159,113],[61,106,83],(z-3)/31)
  else rgb=mix([61,106,83],[233,214,180],Math.min(1,(z-34)/58))
  if(z>0&&z%10<.31)light*=.75
  const index=(j*size+i)*4
  for(let c=0;c<3;c++)frame.data[index+c]=rgb[c]*light
  frame.data[index+3]=255
 }
 g.putImageData(frame,0,0)
 g.fillStyle='#f3e7c8';g.font='bold 23px system-ui';g.textAlign='center';g.fillText('↑   TOWARD THE COVE',514,42)
 g.fillRect(42,974,100,4);g.fillText('100 m',92,959)
 $('legend').textContent=layer==2?'Amber · lowered terrain     /     Blue · raised terrain     /     Contours every 10 m':'Light sand · shoreline     /     Green · lowland     /     Pale stone · summit     /     Contours every 10 m'
}
function render(){
 ctx.drawImage(bg,0,0)
 const X=py*4+2,Y=(256-px)*4+2
 ctx.strokeStyle='#fff9e7';ctx.lineWidth=3;ctx.setLineDash([10,6]);ctx.beginPath();ctx.moveTo(514,514);ctx.lineTo(X,Y);ctx.stroke();ctx.setLineDash([])
 for(const [i,j,c] of [[514,514,'white'],[X,Y,'#ffd580']]){
  ctx.fillStyle=c;ctx.strokeStyle='#172c2c';ctx.beginPath();ctx.arc(i,j,10,0,2*Math.PI);ctx.fill();ctx.stroke()
 }
 const dx=px-128,dy=py-128,dist=4*Math.hypot(dx,dy),angle=Math.atan2(dy,dx)*180/Math.PI
 const old=point(px,py,0),now=point(px,py,1)
 $('reading').textContent=old.toFixed(2)+' m   →   '+now.toFixed(2)+' m'
 $('direction').textContent=dist?Math.round(dist)+' m from arrival, '+(Math.abs(angle)<.5?'straight ahead.':Math.round(Math.abs(angle))+'° to your '+(angle<0?'left.':'right.')):'You start here facing the cove.'
 $('place').textContent=active<0?'Selected point':$('places').children[active].textContent
 for(const [id,k] of [['layers',layer],['places',active]])Array.from($(id).children).forEach((el,i)=>el.setAttribute('aria-pressed',i==k))
 p.clearRect(0,0,840,326);p.font='23px system-ui';p.fillStyle='#c1d5cd'
 for(const z of [-20,0,25,50,75,100]){
  p.fillText(z+' m',0,238-2.1*z);p.fillStyle='#395858';p.fillRect(87,230-2.1*z,738,2);p.fillStyle='#c1d5cd'
 }
 p.fillText('0 m',87,315);p.fillText(Math.round(dist)+' m',731,315)
 for(let h=0;h<2;h++){
  p.strokeStyle=h?'#edd397':'#9dcacb';p.lineWidth=4;p.setLineDash(h?[]:[12,6]);p.beginPath()
  for(let i=0;i<=300;i++){
   const x=128+i*dx/300,y=128+i*dy/300,u=Math.floor(x),v=Math.floor(y),a=x-u,b=y-v
   const l=point(u,v,h),r=point(u+1,v,h),t=point(u,v+1,h)
   const z=a+b<=1?l+a*(r-l)+b*(t-l):point(u+1,v+1,h)*(a+b-1)+r*(1-b)+t*(1-a)
   p.lineTo(87+738*i/300,230-z*2.1)
  }p.stroke()
 }
}
Array.from($('layers').children).forEach((el,i)=>el.onclick=()=>{layer=i;terrain();render()})
Array.from($('places').children).forEach((el,i)=>el.onclick=()=>{active=i;[px,py]=places[i];render()})
m.onclick=e=>{const r=m.getBoundingClientRect();active=-1;py=clamp(Math.floor((e.clientX-r.left)*257/r.width));px=clamp(256-Math.floor((e.clientY-r.top)*257/r.height));render()}
m.onkeydown=e=>{if(!e.key.startsWith('Arrow'))return;e.preventDefault();active=-1
 px=clamp(px+(e.key=='ArrowUp')-(e.key=='ArrowDown'));py=clamp(py+(e.key=='ArrowRight')-(e.key=='ArrowLeft'));render()}
terrain();render()
</script></html>"""


def build(source):
    lines=source.read_text(encoding="utf-8-sig").splitlines()
    if lines[0]!="Windward digest 84252641 -> 84a44bd3" or lines[-1]!="Ridge PASS":
        raise ValueError("Need a passed Windward 5-to-7 reference run")
    pairs=[struct.pack("<hh",*map(int,row.split()[1:])) for row in lines if row.startswith("grid ")]
    if len(pairs)!=257*257:
        raise ValueError("Build Ridge.cpp with WINDWARD_MAP")
    return PAGE.replace("DATA_HERE",base64.b64encode(b"".join(pairs)).decode("ascii"))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    parser.add_argument("output",type=Path)
    args=parser.parse_args()
    args.output.write_text(build(args.source),encoding="utf-8")
