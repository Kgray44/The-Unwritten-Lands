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

FINISH_SHA="8e15006bcad1b24509a47869c8697a0900775ae466c180c4a79378351312f005"
FINISH_POLICY="habitat_organic_duff_finish_v5"
FINISH_BINDINGS={**BINDINGS,"LanternOrganicFinish":SCALAR_CLASS}
def validate_finish(ground,rows,expected):
    assert ground.get("runtime_code_sha256")==FINISH_SHA and ground.get("prior_runtime_code_sha256")==SHA
    assert ground.get("ecology_policy")==FINISH_POLICY
    prior={**ground,"runtime_code_sha256":SHA,"prior_runtime_code_sha256":PRIOR,"ecology_policy":POLICY}
    assert validate(prior,rows,expected)
    p=ground.get("organic_finish")
    assert isinstance(p,dict) and hexsha(p.get("prior_receipt_sha256")) and p.get("prior_v4_shader_sha256")==SHA
    assert p.get("late_coverage_cap")==.88 and p.get("default")==1. and p.get("native_compile_errors")==[]
    assert p.get("fresh_verified") is True and p.get("fresh_shader_sha256")==FINISH_SHA
    assert p.get("fresh_original_wires_preserved") is True and p.get("fresh_semantics_preserved") is True and p.get("fresh_default")==1.
    assert p.get("fresh_texture_bindings")==ground["organic_study"]["fresh_texture_bindings"]
    assert type(p.get("fresh_dependency_count")) is int and p["fresh_dependency_count"]>=9
    return True

GLADE_SHA="7e31d2605696f28ba63f1d574e4af325f1932e546537cef1913cd96971cb9a92"
GLADE_POLICY="habitat_organic_glade_finish_v6"
GLADE_BINDINGS={**FINISH_BINDINGS,"LanternOrganicGlade":SCALAR_CLASS}
def validate_glade(ground,rows,expected):
    assert ground.get("runtime_code_sha256")==GLADE_SHA and ground.get("prior_runtime_code_sha256")==FINISH_SHA and ground.get("ecology_policy")==GLADE_POLICY
    prior={**ground,"runtime_code_sha256":FINISH_SHA,"prior_runtime_code_sha256":SHA,"ecology_policy":FINISH_POLICY}
    assert validate_finish(prior,rows,expected)
    p=ground.get("organic_glade")
    assert isinstance(p,dict) and p.get("prior_receipt_sha256")=="80a74031770d4958788b7d70aca3f664e979e63ff81997b5a0754c3f7b4cf9ba" and p.get("prior_v5_shader_sha256")==FINISH_SHA
    assert p.get("late_coverage_cap")==.94 and p.get("default")==1. and p.get("native_compile_errors")==[]
    assert p.get("fresh_verified") is True and p.get("fresh_shader_sha256")==GLADE_SHA
    assert p.get("fresh_original_wires_preserved") is True and p.get("fresh_semantics_preserved") is True and p.get("fresh_default")==1.
    assert p.get("fresh_texture_bindings")==ground["organic_study"]["fresh_texture_bindings"]
    assert type(p.get("fresh_dependency_count")) is int and p["fresh_dependency_count"]>=9
    return True

UPLAND_SHA="52deb14a48b441f9a755ea028084a805e59f0d2f8ccd941fd9ce3480a86153d9"
UPLAND_POLICY="habitat_organic_upland_finish_v7"
UPLAND_BINDINGS={**GLADE_BINDINGS,"LanternOrganicUpland":SCALAR_CLASS}
def validate_upland(ground,rows,expected):
    assert ground.get("runtime_code_sha256")==UPLAND_SHA and ground.get("prior_runtime_code_sha256")==GLADE_SHA and ground.get("ecology_policy")==UPLAND_POLICY
    prior={**ground,"runtime_code_sha256":GLADE_SHA,"prior_runtime_code_sha256":FINISH_SHA,"ecology_policy":GLADE_POLICY}
    assert validate_glade(prior,rows,expected)
    p=ground.get("organic_upland")
    assert isinstance(p,dict) and p.get("prior_receipt_sha256")=="3cb5d0e593a80ebba7e27cc848b2fd706e42a0e2cf48f8aa8cd512bd3f72a668" and p.get("prior_v6_shader_sha256")==GLADE_SHA
    assert p.get("late_coverage_cap")==.94 and p.get("default")==1. and p.get("native_compile_errors")==[]
    assert p.get("fresh_verified") is True and p.get("fresh_shader_sha256")==UPLAND_SHA
    assert p.get("fresh_original_wires_preserved") is True and p.get("fresh_semantics_preserved") is True and p.get("fresh_default")==1.
    assert p.get("fresh_texture_bindings")==ground["organic_study"]["fresh_texture_bindings"]
    assert type(p.get("fresh_dependency_count")) is int and p["fresh_dependency_count"]>=9
    return True

UPLAND_SM5_SHA="c3ed43f832aea707d83f5159198ab193632246801eacf9b648ed1891f7db3f81"
UPLAND_SM5_POLICY="habitat_organic_upland_shared_sampler_v8"
def preview_receipt_sha():
    import json
    from pathlib import Path
    pin=json.loads(Path(__file__).with_name("OrganicSM5ReceiptPin.json").read_text(encoding="utf8"))
    assert pin["shader_sha256"]==UPLAND_SM5_SHA and hexsha(pin["receipt_sha256"]) and hexsha(pin["compiled_sm5_sha256"])
    return pin["receipt_sha256"]
def validate_upland_sm5(ground,rows,expected):
    assert ground.get("runtime_code_sha256")==UPLAND_SM5_SHA and ground.get("prior_runtime_code_sha256")==UPLAND_SHA and ground.get("ecology_policy")==UPLAND_SM5_POLICY
    prior={**ground,"runtime_code_sha256":UPLAND_SHA,"prior_runtime_code_sha256":GLADE_SHA,"ecology_policy":UPLAND_POLICY}
    assert validate_upland(prior,rows,expected)
    witness=ground["sampler_fix"]
    assert witness["prior_receipt_sha256"]=="a49cd0b2792fa4477eea9f4c1d99d3f8fec489c6b566d6bece3697ac70c8061d" and witness["prior_shader_sha256"]==UPLAND_SHA
    assert witness["fresh_verified"] is True and witness["fresh_shared_sampler_state_verified"] is True and witness["native_compile_errors"]==[] and witness["fxc_target"]=="ps_5_0"
    samplers=witness["role_shared_samplers"]
    assert set(samplers)=={"Lh"+name+role for name in ("Moss","Leaf","Needle") for role in ("Base","Normal","ORH")}
    for role in ("Base","Normal","ORH"):
        states=[samplers["Lh"+name+role] for name in ("Moss","Leaf","Needle")]
        assert states[0]==states[1]==states[2] and set(states[0])=={"address_x","address_y","filter","lod_group"}
    return True
