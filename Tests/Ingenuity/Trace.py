"""Render an offline, scrubbable plot of Exhaustion --csv output."""

import csv
import json
import math
from pathlib import Path
import sys


def measurement(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        fields = ("step", "upper_L", "lower_L", "shaft_rad_s", "cell_J", "lamp_W",
                  "light_J", "loss_J", "residual_J")
        rows = [[float(row[k]) for k in fields] for row in csv.DictReader(stream)]
    if len(rows) != 5401:
        raise ValueError("Expected 90 seconds at 60 Hz plus initial conditions")
    for i, data in enumerate(rows):
        if (data[0] != i or not all(map(math.isfinite, data)) or
                abs(sum(data[1:3])-1000) > 1e-7 or abs(data[-1]) > 1e-7):
            raise ValueError(f"Invalid measurement at step {i}")
    # Use the first zero after a positive value, including the partial final step.
    def fall(index):
        return next(i for i in range(1, len(rows)) if rows[i-1][index] > 0 == rows[i][index])
    events = [fall(3), fall(4), fall(1)]
    if not 0 < events[0] < events[1] < events[2]:
        raise ValueError("Expected shaft stop, cell depletion and empty tank")
    return {"rows": rows, "events": events}


HTML = """<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Ingenuity | A single fill</title>
<style>
* {box-sizing:border-box}
body {margin:auto;max-width:1080px;padding:4vh 4vw;background:#0c2029;color:#f5eedf;font:16px/1.45 'Segoe UI',sans-serif}
h1 {font:normal clamp(30px,5vw,50px)/1.14 Georgia,serif;margin:10px 0}
p {color:#c1d6db;margin:10px 0}
header {font-size:12px;font-weight:600;color:#f6c36b;letter-spacing:.14em}
section {display:flex;flex-wrap:wrap;gap:8px;margin:18px 0}
button {border:1px solid #497078;background:#122f3b;color:#f5eedf;cursor:pointer;border-radius:5px;padding:8px 12px;font:inherit}
button:hover,button:focus {background:#23505e}
svg {width:100%;display:block;touch-action:pan-y;cursor:crosshair}
text {font:17px 'Segoe UI',sans-serif;fill:#eef1e2}
small,output,button {font-variant-numeric:tabular-nums}
input {width:100%;accent-color:#f6c36b}
label {display:flex;justify-content:space-between;flex-wrap:wrap;gap:5px}
output {color:#f6c36b}
footer {border-top:1px solid #345663;margin-top:16px;padding-top:8px;color:#acced1}
</style>
<header>INGENUITY &nbsp; / &nbsp; CLOSED WATER TEST</header>
<h1>How long does one fill keep the lamp lit?</h1>
<p>Follow 900 L through the turbine with the gate fully open. The load can stall the wheel while water still flows. The battery supplies the lamp until the stored energy runs out.</p>
<section id="choices"></section>
<svg viewBox="0 0 960 410" role="img" aria-label="Upper water volume, shaft speed, battery energy and lamp power over 90 seconds"></svg>
<label for="time"><span>Drag through the run or step with the arrow keys.</span><output id="stamp"></output></label>
<input id="time" type="range" min="0" max="5400" step="1">
<p id="ledger"></p>
<footer><small>Portable C++ solver · 60 steps per second · Lamp service · No pump, wind or refill<br>
Independent fixture run. The Unreal demonstration follows a different sequence of controls.</small></footer>
<script>
const {rows,events} = __MEASURED__;
const svg=document.querySelector('svg'), clock=document.querySelector('input');
function node(tag,attrs,label=''){
  const el=document.createElementNS(svg.namespaceURI,tag);
  for (const [key,val] of Object.entries(attrs)) el.setAttribute(key,val);
  el.textContent=label;
  svg.append(el);
  return el;
}
const x=i=>184+765*i/5400;
const traces=[['Upper tank',1,'L',900,'#61cbd3'],['Shaft',3,'rad/s',9,'#f3b45e'],
              ['Battery',4,'J',1200,'#a9df8c'],['Lamp',5,'W',40,'#ffd979']];
const values=[], dots=[];
for (let i=0;i<=5400;i+=900){
  node('line',{x1:x(i),x2:x(i),y1:8,y2:370,stroke:'#294955'});
  node('text',{x:x(i),y:399,'text-anchor':i===5400?'end':'middle'},i/60+' s');
}
for (let i of events) node('line',{x1:x(i),x2:x(i),y1:8,y2:370,stroke:'#789098','stroke-dasharray':'3 5'});
const y=(j,value)=>90+93*j-value*76/traces[j][3];
traces.forEach(([name,k,unit,max,color],j)=>{
  const a=y(j,0);
  node('text',{x:5,y:a-50},name);
  values.push(node('text',{x:5,y:a-23,style:'fill:'+color+';font-weight:bold;font-size:21px'}));
  node('text',{x:174,y:a-67,'text-anchor':'end',style:'fill:#a1b9bf;font-size:14px'},max);
  node('text',{x:174,y:a,'text-anchor':'end',style:'fill:#a1b9bf;font-size:14px'},'0');
  node('line',{x1:x(0),x2:x(5400),y1:a,y2:a,stroke:'#43616b'});
  const path=rows.map((r,i)=>(i?'L':'M')+x(i).toFixed(2)+' '+y(j,r[k]).toFixed(2)).join(' ');
  node('path',{d:path,stroke:color,'stroke-width':2.5,fill:'none'});
  dots.push(node('circle',{r:5,fill:color}));
});
const mark=node('line',{y1:5,y2:370,stroke:'#fcf4db','stroke-width':1.5});
function seek(i){
  clock.value=Math.max(0,Math.min(i,5400));
  const r=rows[+clock.value], at=x(r[0]);
  mark.setAttribute('x1',at);mark.setAttribute('x2',at);
  traces.forEach(([,k,unit],j)=>{
    values[j].textContent=r[k].toFixed(2)+' '+unit;
    dots[j].setAttribute('cx',at);dots[j].setAttribute('cy',y(j,r[k]));
  });
  document.querySelector('#stamp').textContent=(r[0]/60).toFixed(3)+' s  /  step '+r[0];
  document.querySelector('#ledger').textContent='Lower tank '+r[2].toFixed(2)+' L   ·   Lamp service '+r[6].toFixed(2)+' J   ·   Losses '+r[7].toFixed(2)+' J   ·   Energy residual '+r[8].toExponential(2)+' J';
}
['Shaft stops','Cell depleted','Tank empty'].forEach((name,j)=>{
  const b=document.createElement('button');
  b.textContent=name+'  '+(events[j]/60).toFixed(2)+' s';
  b.onclick=()=>seek(events[j]);
  document.querySelector('#choices').append(b);
});
function cursor(e){seek(Math.round(((e.clientX-svg.getBoundingClientRect().left)/svg.getBoundingClientRect().width*960-184)*5400/765));}
svg.onpointerdown=cursor;
svg.onpointermove=e=>{if(e.buttons)cursor(e)};
clock.oninput=()=>seek(+clock.value);
seek(events[0]);
</script></html>"""

if __name__ == "__main__":
    data = measurement(Path(sys.argv[1]))
    with Path(sys.argv[2]).open("x", encoding="utf-8") as out:
        out.write(HTML.replace("__MEASURED__", json.dumps(data, allow_nan=False, separators=(",", ":"))))
    print("Plotted", len(data["rows"]), "measurements. Event steps", data["events"])
