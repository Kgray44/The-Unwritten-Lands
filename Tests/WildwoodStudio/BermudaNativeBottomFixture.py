"""Actual native source correspondence + exact zero-height vertex positions.
No render-buffer or WPO qualification. Private fixture only; UE Y reflection is
identical to the native author script and source-to-native matched corners.
"""
import csv,hashlib,json,math,sys
from pathlib import Path
from BermudaTerrainSeatFixture import read_exact
WRAPPER='ac5d3bcc0f800d0af4603ff1329984373609452657440e8adb2568e9ae3391b1'
FRESH='e520a1c5f8750b3998616af6d0044935209d6b0038e9ed98f622f2f6e5c61264'
SIDE='52dceea6d5fbf231c96c5c4ac446757e1e880020f6543d89c286fc044d8a8238'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def exact(raw,wrap,fresh):
    roots=read_exact(raw); assert sha(wrap)==WRAPPER and sha(fresh)==FRESH
    w=json.loads(wrap.read_text());f=json.loads(fresh.read_text());assert w['fresh']['exit']==0 and w['fresh_receipt_sha256']==FRESH and w['sidecar_sha256']==SIDE and f['sidecar_sha256']==SIDE
    assert w['files']==f['files']; stage=fresh.parent.parent
    for item in f['files']:
        asset=stage/item['package'];assert asset.stat().st_size==item['bytes'] and sha(asset)==item['sha256']
    uv=f['root_uv'];assert uv==w['actual_root_uv'] and uv['root_count']==uv['zero_height_roots']==762 and uv['distinct_native_positions']==10336 and uv['corners']==29985 and uv['triangles']==9995
    assert uv['root_uv1_native_authored_placement_xy_metres'] and uv['root_uv2_height_m_and_normalized_ordinal'] and uv['max_position_cm']<2.e-6 and uv['max_root_uv_error']<2.e-7
    side=raw.parent/'BermudaPatch_root_attributes.csv';assert sha(side)==SIDE
    obj=raw.parent/'BermudaPatch_candidate.obj';verts=[tuple(map(float,l.split()[1:])) for l in obj.read_text().splitlines() if l.startswith('v ')]
    padded={}
    with side.open() as stream:
        for row in csv.DictReader(stream):
            i=int(row['obj_vertex_zero_based']); ordinal=int(row['root_ordinal']); x,y=roots[ordinal]; h=float(row['height_from_root_m']);
            assert 0<=i<len(verts) and abs(float(row['root_local_x_m'])-x)<1.e-12 and abs(float(row['root_local_y_m'])-y)<1.e-12 and abs(verts[i][2]-h)<1.e-8
            if h==0:
                assert ordinal not in padded
                bx,by,bz=verts[i];assert bz==0.
                padded[ordinal]=(x,-y,bx,-by) # exact author UE handedness
    assert len(padded)==762;rows=[padded[i] for i in range(762)]; measured=max(math.hypot(x-bx,y-by) for x,y,bx,by in rows)
    assert abs(measured-uv['actual_bottom_xy_may_differ_from_nominal_root_by_up_to_m'])<1.e-8 and measured<=.028251
    print(f'Native source matched roots={len(rows)}, actual bottom max offset={measured*100:.8f}cm; source-to-native position residual <= {uv["max_position_cm"]:.9g}cm')
    return rows
if __name__=='__main__':
    rows=exact(*map(Path,sys.argv[1:4]))
    if len(sys.argv)==5:
        out=Path(sys.argv[4]);assert not out.exists()
        out.write_text('#pragma once\ninline WildwoodStudio::Ecology::BermudaSeat::RootSet ExactBermudaRoots(){return {{{\n'+''.join(f'{{{x:.9f},{y:.9f},{bx:.9f},{by:.9f}}},\n' for x,y,bx,by in rows)+'}},true,true};}\n',encoding='ascii')
