"""Strict source and package admission for the organic floor study (no Unreal dependency)."""
from pathlib import PurePosixPath
import re
SHA="24a68fb57c00ef8cfdd3ea4eedadabfd3681234eb1b76645e11caec8fd8358ad"
PRIOR="e16f04aa8516e210f36b254f067f20c3be66c8f2b8d408866153f63600f6ef50"
POLICY="habitat_organic_scan_composite_v4"
ROOT="Content/Foundry/OrganicStudy/"
TEXTURE_CLASS="MaterialExpressionTextureObjectParameter"
SCALAR_CLASS="MaterialExpressionScalarParameter"
ROLES={"Moss":"forest_leaves_02","Leaf":"leaves_forest_ground","Needle":"forrest_ground_03"}
KINDS=("Base","Normal","ORH")
PARAMETERS={"Lh"+tag+kind: (asset,kind) for tag,asset in ROLES.items() for kind in KINDS}
BINDINGS={**dict.fromkeys(PARAMETERS,TEXTURE_CLASS),"LanternOrganicStudy":SCALAR_CLASS}
def hexsha(value):return isinstance(value,str) and re.fullmatch(r"[0-9a-f]{64}",value) is not None
def validate(ground,rows,expected):
    p=ground.get("organic_study")
    assert ground.get("runtime_code_sha256")==SHA and ground.get("prior_runtime_code_sha256")==PRIOR
    assert ground.get("ecology_policy")==POLICY and ground.get("minimum_scan_share")==.42 and ground.get("ecology_default")==1.
    assert isinstance(p,dict) and hexsha(p.get("prior_receipt_sha256")) and p.get("prior_v3_shader_sha256")==PRIOR
    assert p.get("source_scan_share_floor")==.42 and p.get("native_compile_errors")==[]
    assert p.get("fresh_verified") is True and p.get("fresh_shader_sha256")==SHA
    assert p.get("fresh_original_wires_preserved") is True and p.get("fresh_semantics_preserved") is True and p.get("fresh_default")==1.
    assert type(p.get("fresh_dependency_count")) is int and p["fresh_dependency_count"]>=9
    actual=p.get("textures");assert isinstance(actual,list) and len(actual)==9
    expected_paths={ROOT+"T_"+n+".uasset" for n in PARAMETERS}
    assert {k for k in rows if k.startswith(ROOT)}==expected_paths
    found={}
    for r in actual:
        n=r.get("parameter");assert n in PARAMETERS and n not in found
        asset,kind=PARAMETERS[n];f=ROOT+"T_"+n+".uasset"
        assert r==rows[f] and r.get("package")==f and r.get("asset")==asset and r.get("role")==kind
        assert r.get("license")=="CC0" and r.get("source")=="https://polyhaven.com/a/"+asset
        assert r.get("derived") is True and hexsha(r.get("sha256")) and type(r.get("bytes")) is int and r["bytes"]>0
        assert r.get("srgb") is (kind=="Base")
        assert ("TC_DEFAULT" if kind=="Base" else "TC_NORMALMAP" if kind=="Normal" else "TC_MASKS") in r.get("compression","")
        assert (r.get("source_sha256"),r.get("source_bytes"))==tuple(expected[n])
        found[n]="/Game/"+str(PurePosixPath(f).relative_to("Content").with_suffix(""))
    assert p.get("fresh_texture_bindings")==found
    return True
