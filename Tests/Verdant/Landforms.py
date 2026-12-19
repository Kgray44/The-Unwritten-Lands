"""Run the Landforms.cpp executable from the repository root with stdout
redirected to Local/Landforms.txt. Optionally supply --trees with the directory
containing 205.csv, 207.csv and 222.csv from Biosphere/Connected.cpp.
The optional walk comparison is local to the machine holding the game captures.
"""
from pathlib import Path
import argparse, csv, json, base64, struct
parser=argparse.ArgumentParser()
parser.add_argument('--trees', type=Path)
# Wildwood.cpp --atlas > Local/Regional115/Wildwood.txt
parser.add_argument('--wildwood',type=Path)
parser.add_argument('--prior',type=Path,help='Wildwood c28d665d baseline atlas export')
args=parser.parse_args()
names=['Windward','Verdant Cove','Birch Strand','Amber Bluff','Glacier Shelf','Tidal Sound','River Gorge']
digests=['84a44bd3','13780f7c','d18624af','0aeba0a3','1d843395','bf9257ba','88e632a1']
series=[]
for n,line in enumerate(Path('Local/Landforms.txt').read_text().splitlines()):
    ident,*samples=line.split()
    z=list(map(int,samples))
    assert len(z)==66049 and ident==digests[n]
    series.append([names[n],ident,base64.b64encode(struct.pack('<66049h',*z)).decode()])
assert len(series)==7
trees={}
if args.trees:
    for i,(seed,existing,extra) in enumerate(((205,55,265),(207,45,122),(222,70,146)),4):
        points={}
        with (args.trees/f'{seed}.csv').open(encoding='utf-8-sig') as stream:
            for row in csv.DictReader(stream):
                assert row['Digest']==digests[i] and row['Id'] not in points
                x,y=float(row['X']),float(row['Y'])
                assert -512<=x<=512 and -512<=y<=512
                opening=0<=x<144 and -48<=y<48
                points[row['Id']]=[round(x,2),round(y,2),int(opening)]
        assert len(points)==existing+extra and sum(p[2] for p in points.values())==existing
        trees[i]=list(points.values())
if args.wildwood:
    rows=args.wildwood.read_text().splitlines()
    assert rows[0].startswith('before obstacles trees=') and rows[0].endswith('models=13')
    z=list(map(int,rows[14].split()))
    series.append(['Wildwood','845b1ddb',base64.b64encode(struct.pack('<66049h',*z)).decode()])
    points={}
    for line in rows[15:]:
        k,x,y,form=line.split()
        assert k not in points and int(k)>>32==204
        points[k]=[float(x),float(y),int(form)//100]
    trees[7]=list(points.values())
if args.prior:
    assert args.wildwood
    old=list(map(int,args.prior.read_text().splitlines()[14].split()))
    def digest(values):
        v=204^8
        for h in [0,*values]:
            v=(v^h)&0xffffffff
            v=((v^(v>>16))*0x7feb352d)&0xffffffff
            v=((v^(v>>15))*0x846ca68b)&0xffffffff
            v^=v>>16
        return f'{v:08x}'
    assert len(old)==66049 and digest(old)=='c28d665d' and digest(z)=='845b1ddb'
    series.append(['Wildwood · first draft','c28d665d',base64.b64encode(struct.pack('<66049h',*old)).decode()])
page="""<!doctype html><html lang="en"><meta charset=utf-8><meta name=viewport content="width=device-width, initial-scale=1">
<title>Verdant · Terrain atlas</title><style>
*{box-sizing:border-box}body{margin:0 auto;background:#101d21;color:#eff3e9;font:16px/1.48 system-ui;max-width:1220px;padding:3vw}
small,a{color:#efc68e;letter-spacing:.05em}h1{font:normal clamp(31px,5vw,56px) Georgia;margin:.32em 0}
nav,section{display:flex;gap:12px;flex-wrap:wrap}article{flex:1 1 340px}
select,button{color:inherit;background:#213a3c;font:inherit;padding:.4em .8em;border:1px solid #748f85;border-radius:5px}select{width:100%;margin:1em 0 .25em}
canvas{width:100%;cursor:crosshair;display:block}p{max-width:90ch;color:#c2d5cf}aside{min-height:2em;font-variant-numeric:tabular-nums;margin:.5em 0}
#probe {color:#ffe099}#key{background:linear-gradient(to right,#93bca2,#547b5c,#957a51,#b8b298,#f2f2e9);width:180px;display:inline-block;height:12px}
</style><body><small>THE UNWRITTEN LANDS &nbsp; / &nbsp; PROJECT VERDANT</small><h1>How the islands change</h1>
<p>Both maps span 1,024 m. The gold ring marks the starting point. Move over either map to inspect the same location on both. The white bar measures 100 m.</p>
<nav><button onclick="pair(0,1)">Original and Cove</button><button onclick="pair(2,3)">Two new valleys</button><button onclick="pair(4,5)">Shelf and Sound</button><button onclick="pair(1,6)">Cove and Gorge</button><button onclick="contours=!contours;draw()">Toggle 10 m contours</button></nav>
<div id=overlay hidden><p><label><input type=checkbox id=wood onchange="draw()"> Show woodland</label> · <span style="color:#74fff5">● Opening tested in Unreal</span> · <span style="color:#ffaea6">● Proposed extension</span></p>
<p>Each dot marks a tree from the placement replay. The gold line shows the 47.7 m walk. On Shelf, Sound and Gorge the existing forest is hidden.</p></div>
<section><article><select aria-label="Left world"></select><small></small><canvas width=514 height=514></canvas><aside></aside></article><article><select aria-label="Right world"></select><small></small><canvas width=514 height=514></canvas><aside></aside></article></section>
<div>0 m &nbsp;<span id=key></span>&nbsp; 120 m &nbsp; · &nbsp; Blue shows elevation below sea level.</div>
<aside id=probe></aside><p>These are height samples from the game’s C++ generators before river carving, at 4 m spacing. Shading indicates slope. The elevation grids omit vegetation, rocks and tides. Heights on the finished riverbed can differ. The land percentage estimates the share of grid points above sea level. The three Uplands worlds were walked in Unreal Editor through the valley menu.</p>
<a href="VerdantField.html">Compare the actual Unreal walks →</a>
<script>
const items="""+json.dumps(series)+""";
const trees="""+json.dumps(trees)+""";
document.querySelector('#overlay').hidden=!Object.keys(trees).length;
let contours=false;
const cards=[...document.querySelectorAll('article')], get=(c,s)=>c.querySelector(s);
const fields=items.map(([name,id,b])=>new Int16Array(Uint8Array.from(atob(b),s=>s.charCodeAt(0)).buffer));
const ramp=[[147,188,162],[84,123,92],[149,122,81],[184,178,152],[242,242,233]];
const data=cards.map((c,k)=>{
 let s=get(c,'select');items.forEach(([name],i)=>s.add(new Option(name,i)));s.onchange=draw;
 let tile=document.createElement("canvas");tile.width=tile.height=257;
 let v=get(c,"canvas");v.onpointermove=v.onpointerdown=e=>{let d=v.getBoundingClientRect(),idx=(n,w)=>Math.max(0,Math.min(256,Math.floor(257*n/w)));probe(idx(e.clientX-d.left,d.width),idx(e.clientY-d.top,d.height))};
 return {c,s,v,tile};
});
function pair(a,b){data[0].s.value=a;data[1].s.value=b;draw()}
function draw(){
 for(const obj of data){
  let {c,s,tile}=obj,n=+s.value,h=fields[n],ctx=tile.getContext('2d'),im=ctx.createImageData(257,257),peak=-Infinity,count=0;
  get(c,'small').textContent=(n<4?'Windows 114':n===8?'Original terrain study':n===7?'Wildwood · placement replay':'Editor 116')+'   /   '+items[n][1];
  for(let j=0;j<257;j++)for(let i=0;i<257;i++){
   let a=i+257*j,z=h[a]*.01,r=h[a+(i<256?1:0)]*.01,d=h[a+(j<256?257:0)]*.01;
   peak=Math.max(peak,z);count+=z>0;
   let f=Math.min(3.999,Math.max(0,z/30)),l=Math.floor(f),w=f-l;
   let shade=Math.max(.49,Math.min(1.22,.93+.07*(r+d-2*z)));
   if(contours&&(Math.floor(z/10)!=Math.floor(r/10)||Math.floor(z/10)!=Math.floor(d/10)))shade*=.67;
   let v=Math.max(0,1+z/22),rgb=z<=0?[15+31*v,47+65*v,66+64*v]:ramp[l].map((x,m)=>shade*(x*(1-w)+ramp[l+1][m]*w));
   im.data.set([...rgb,255],4*a)
  }
  ctx.putImageData(im,0,0);get(c,'aside').textContent='Peak '+peak.toFixed(1)+' m   ·   '+(100*count/66049).toFixed(1)+'% land   ·   Start '+(h[33024]/100).toFixed(1)+' m'
  if(trees[n]&&get(document,'#wood').checked){
   let count=trees[n].reduce((a,p)=>a+p[2],0);
   if(n===7) get(c,'aside').textContent+=' · '+trees[n].length+' candidates';
   else get(c,'aside').textContent+=' · '+count+' opening trees + '+(trees[n].length-count)+' proposed';
  }
 }probe(128,128)
}
function probe(x,y){
 let z=data.map(({s,v,tile})=>{let t=v.getContext('2d');t.drawImage(tile,0,0,514,514);t.fillStyle='white';t.fillRect(20,484,50,3);
 if(trees[s.value]&&get(document,'#wood').checked){
  for(let [u,v,opening] of trees[s.value]){
   t.strokeStyle='#092431';t.lineWidth=.85;t.fillStyle=+s.value===7?['','#62eee5','#ffc169','#fffde8'][opening]:opening?'#74fff5':'#ffaea6';t.beginPath();t.arc(257+u/2,257+v/2,+s.value===7?1.4:1.85,0,2*Math.PI);t.fill();t.stroke()
  }
  t.fillStyle='#ffdb75';t.fillRect(257,256,47.71753/2,2)
 }
 t.strokeStyle='#ffdb75';t.lineWidth=2;t.beginPath();t.arc(257,257,6,0,2*Math.PI);t.stroke();
 t.strokeStyle='white';t.lineWidth=1;t.beginPath();t.moveTo(x*2-8,2*y+1);t.lineTo(x*2+10,2*y+1);t.moveTo(x*2+1,2*y-8);t.lineTo(x*2+1,2*y+10);t.stroke();return fields[+s.value][x+257*y]/100});
 document.querySelector('#probe').textContent='X '+(x-128)*4+' m  /  Y '+(y-128)*4+' m    ·    Left '+z[0].toFixed(2)+' m    ·    Right '+z[1].toFixed(2)+' m    ·    Difference '+Math.abs(z[1]-z[0]).toFixed(2)+' m'
}
pair(0,1)
</script></body></html>"""
if args.wildwood:
    page=page.replace('<nav>', '<nav><button onclick="pair(0,7)">Windward and Wildwood</button>')
    page=page.replace('pair(0,1)'+chr(10),'pair(0,7)'+chr(10))
    page=page.replace('</p></div>', '</p><p>Wildwood uses a separate tree generator. <b style="color:#62eee5">Spruce</b>, <b style="color:#ffc169">maple</b> and <b style="color:#fffde8">birch</b> show new locations after estimated boulder clearance. The game checks final rock, gravel and channel boundaries. This preview shows candidates only.</p></div>')
if args.prior:
    page=page.replace('<nav>','<nav><button onclick="pair(8,7)">Wildwood before and after</button>').replace('pair(0,7)'+chr(10),'pair(8,7)'+chr(10))
if not Path('Local/VerdantField.html').is_file():
    page=page.replace('<a href="VerdantField.html">Compare the actual Unreal walks →</a>', '')
Path('Local/VerdantAtlas.html').write_text(page,encoding='utf8')
