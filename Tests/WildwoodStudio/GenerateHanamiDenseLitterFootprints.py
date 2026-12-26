"""Deterministic conservative authored LOD0--3 source geometry masks; no UE or asset writes."""
from pathlib import Path
import hashlib,importlib.util,math,sys
R=Path(__file__).resolve().parents[2]; P=R/'Tools/Verdant/Arbor/Litter.py'; OUT=R/'Source/UnwrittenLands/WildwoodStudio/HanamiLitterFootprintData.h'
EXPECTED='9af37085f2e924b16979f534c1f65bbb9b0498758fc9930e6312a0c739315c0e'
assert hashlib.sha256(P.read_bytes()).hexdigest()==EXPECTED
sys.dont_write_bytecode=True;spec=importlib.util.spec_from_file_location('ExactArborLitter',P);raw=importlib.util.module_from_spec(spec);spec.loader.exec_module(raw)
PITCH=.01; PAD=.0002; MASK=(1<<64)-1
NAMES={401:'MapleCurl',402:'MapleLace',403:'BirchGold',404:'BirchTorn',405:'NeedleCast'}
def hit(tri,x,y):
    cx=(x+.5)*PITCH;cy=(y+.5)*PITCH;h=PITCH*.5+PAD
    for a,b in zip(tri,tri[1:]+tri[:1]):
        nx=b[1]-a[1];ny=a[0]-b[0]
        v=[nx*(q[0]-cx)+ny*(q[1]-cy) for q in tri];rr=h*(abs(nx)+abs(ny))
        if min(v)>rr or max(v)<-rr:return False
    return True
def raster(mesh):
    cells={}; points=[tuple(v*.01 for v in p) for p in mesh.points]
    for face in mesh.faces:
        tri=[points[n] for n in face];lo=math.floor((min(q[2] for q in tri)-PAD)*1000);hi=math.ceil((max(q[2] for q in tri)+PAD)*1000)
        for y in range(math.floor((min(q[1]for q in tri)-PAD)/PITCH),math.floor((max(q[1]for q in tri)+PAD)/PITCH)+1):
            for x in range(math.floor((min(q[0]for q in tri)-PAD)/PITCH),math.floor((max(q[0]for q in tri)+PAD)/PITCH)+1):
                if hit(tri,x,y):
                    old=cells.get((x,y),(lo,hi));cells[x,y]=min(old[0],lo),max(old[1],hi)
    return cells
def digest(cells):
    h=14695981039346656037
    for x,y in sorted(cells,key=lambda p:(p[1],p[0])):
        for z in (x,y):
            h=((h^(z&0xffffffff))*1099511628211)&MASK
    return h
lines=['#pragma once','// Generated from exact public original Arbor Litter.py; C++ source geometry only.','#include <array>','#include <cstdint>','#include <span>','namespace WildwoodStudio::DenseLitter::Footprints {','inline constexpr const char* SourceSHA256="'+EXPECTED+'";','inline constexpr double PitchM=.01,SourcePaddingM=.0002;','struct Cell {int X,Y,MinZmm,MaxZmm;};','struct Lod {unsigned Triangles,Cells;std::uint64_t CellDigest;};','struct Shape {unsigned Code;std::span<const Cell> Cells;std::array<Lod,4> Lods;};']
for code,name in NAMES.items():
    union={};lods=[]
    for lod in range(4):
        mesh=raw.model(name,lod);cells=raster(mesh);lods.append((len(mesh.faces),len(cells),digest(cells)))
        for pos,(lo,hi) in cells.items():
            old=union.get(pos,(lo,hi));union[pos]=(min(lo,old[0]),max(hi,old[1]))
    lines.append(f'inline constexpr Cell Cells{code}[]={{')
    sorted_cells=sorted(union,key=lambda p:(p[1],p[0]))
    for n in range(0,len(sorted_cells),8):lines.append(' '+','.join('{'+','.join(map(str,(x,y,*union[x,y])))+'}' for x,y in sorted_cells[n:n+8])+',')
    lines.append('};')
    lines.append(f'inline constexpr Shape Shape{code}{{{code},Cells{code},{{{{'+','.join(f'{{{t},{n},UINT64_C(0x{h:016x})}}' for t,n,h in lods)+'}}};')
    print(code,name,'union_cells',len(union),'lods',[(a,b)for a,b,_ in lods])
lines+=['inline constexpr Shape Shapes[]={'+','.join(f'Shape{c}' for c in NAMES)+'};','inline constexpr const Shape* ShapeFor(unsigned Code){for(const auto& S:Shapes)if(S.Code==Code)return &S;return nullptr;}','}']
content=('\n'.join(lines)+'\n').encode()
if '--check' in sys.argv: assert OUT.read_bytes()==content
else:
    assert not OUT.exists();OUT.write_bytes(content)

if '--geometry-out' in sys.argv:
    dest=Path(sys.argv[sys.argv.index('--geometry-out')+1]);assert dest.parent==Path(r'D:\UnwrittenLands\Evidence') and not dest.exists()
    with dest.open('x',encoding='ascii',newline='\n') as f:
        for code,name in NAMES.items():
            for lod in range(4):
                mesh=raw.model(name,lod)
                for face in mesh.faces:
                    f.write(f"{code} {lod} "+" ".join(format(q*.01,'.17g') for idx in face for q in mesh.points[idx])+"\n")
