"""Create exact private root fixture; no copyrighted source mesh/atlas published."""
import hashlib,json,math,sys
from pathlib import Path
PIN='fe07326e0b115009d01d1c51b21bd947cee8dd7b01f1f8563608a460fb395b56'
OBJ='ae7ed63d565b91bccc06815d5b4115e5b3182477ce4ca476cada48e8b70bcb69'
def read_exact(path):
    raw=path.read_bytes(); assert hashlib.sha256(raw).hexdigest()==PIN
    doc=json.loads(raw); assert doc['actual_native_scale']==1 and doc['private_candidate']['sha256']==OBJ
    pick=[r for r in doc['results'] if r['seed']==318505603 and r['pitch_m']==.014]; assert len(pick)==1
    p=pick[0]; assert p['roots']==762 and p['triangles']==9995 and len(p['rows'])==762
    roots=[(r['x_px'],r['y_px']) for r in p['rows']]; assert len(set(roots))==762 and all(abs(x)<=500 and abs(y)<=500 for x,y in roots)
    assert p['metrics']['pixel_m']==.0005 and p['metrics']['core_masked_union_fraction']==.402997
    actual=path.parent/doc['private_candidate']['filename']; b=actual.read_bytes(); assert hashlib.sha256(b).hexdigest()==OBJ
    verts=[tuple(map(float,l.split()[1:])) for l in b.decode().splitlines() if l.startswith('v ')]; assert len(verts)==10336 and min(z for x,y,z in verts)==0
    assert max(math.hypot(x,y) for x,y,z in verts)<.395
    return [(x*.0005,y*.0005) for x,y in roots]
def main():
    roots=read_exact(Path(sys.argv[1])); print(f'Exact root coordinates={len(roots)}, 9995 triangles, actual source geometry radius<.395m')
    if len(sys.argv)==3:
        out=Path(sys.argv[2]); assert not out.exists(); out.write_text('#pragma once\ninline WildwoodStudio::Ecology::BermudaSeat::RootSet ExactBermudaRoots(){return {{{\n'+''.join(f'{{{x:.6f},{y:.6f}}},\n' for x,y in roots)+'}},true};}\n',encoding='ascii')
if __name__=='__main__':main()
