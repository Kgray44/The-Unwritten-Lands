"""Exact authenticated shader patch only; no engine or asset writes."""
from pathlib import Path
import sys,hashlib,ast
R=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(R/'Tools'))
from StudioInlandWaterDielectric import *
def run(path):
    original=extract(path)
    changed=patch(original)
    assert changed.replace(NEW_OPACITY,OLD_OPACITY).replace(NEW_COLOR,OLD_COLOR)==original
    for v in ('SurfaceRough=saturate(studioRough+.34*foam+.061*rain-.093*sparkle);','StormSpecular = DrySpecular*(1.-saturate(RainScatter)*rain);'):
        assert original.count(v)==changed.count(v)==1
    for v in ('SurfaceOpacity = saturate(foam*.71);','lerp(float3(0.,0.,0.)'):
        assert changed.count(v)==1
    try:patch(original+' ')
    except ValueError:pass
    else:raise AssertionError('unexpected source admitted')
    source=(R/'Content/Python/StudioWaterDielectricNative.py').read_text(encoding='utf8')
    ast.parse(source)
    assert 'assert not graph_differences(g,q,True)' in source
    assert 'assert sha(file(ORIGINAL_PACKAGE))==ORIGINAL_ASSET_SHA and sha(file(V6_PACKAGE))==V6_ASSET_SHA' in source
    assert 'lib.save_loaded_asset(dst,False)' in source
    print('STUDIO_WATER_DIELECTRIC_SOURCE_PASS hlsl_sha256='+hashlib.sha256(changed.encode()).hexdigest()+' exact_v6=1 wave_unchanged=1 volume_unchanged_by_patch=1 native_graph_render_pending=1')
if __name__=='__main__':run(Path(sys.argv[1]))
