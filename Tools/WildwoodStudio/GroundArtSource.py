"""Exact source provenance for 13 new optional ground-layer candidates."""
from pathlib import Path
import hashlib,json,math
from FBXSourceTransform import inspect
from TextureSourceHeader import image_dimensions
MANIFEST="d745f347f400ec740e8715f01b43c92dc65df5c20a08bba094f1539eb3e8a620"
PLAN="284c222b5d384f8a80da8fddecc84365bf94981a2eaa02d42a09f1d21709ba2a"
FBX="879e47489c90564a995d1718787da7461a734ba5f89792ea9f28e78453a0d8b2"
NATIVE_ROOT="/Game/Foundry/StudioGroundArtCC0"
MPC="/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind"
MPC_SHA="743ead334fb1d0061f27ceca8042bd0a0b976e28cb9fa227a28fb3f82ff92555"
ROLES={"dry_branches_medium_01":(3,False,0.),"grass_medium_02":(5,True,1.),"celandine_01":(5,True,2.)}
TEXTURES={"T_Diffuse":"diff_2k.jpg","T_Normal":"nor_gl_2k.jpg","T_ARM":"arm_2k.jpg"}
def sha(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def load(path):return json.loads(path.read_text(encoding="utf-8-sig"))
def exact(path,row):
    assert path.resolve()==path and path.is_file() and path.stat().st_size==row["bytes"] and sha(path)==row["sha256"],path
def texture_path(root,aid,name):return root/aid/"textures"/(aid+"_"+TEXTURES[name])
def validate(root):
    root=Path(root);assert root.resolve()==root
    assert sha(root/"manifest.json")==MANIFEST and sha(root/"native-candidate-plan.json")==PLAN and sha(root/"fbx-candidate.json")==FBX
    raw=load(root/"manifest.json");plan=load(root/"native-candidate-plan.json");fbx=load(root/"fbx-candidate.json")
    assert raw["license"]=="CC0 1.0 Universal" and plan["source_manifest_sha256"]==MANIFEST and fbx["source_plan_sha256"]==PLAN
    assert {x["id"] for x in raw["assets"]}==set(ROLES)=={x["id"] for x in fbx["assets"]}
    result=[]
    for row in raw["assets"]:
        aid=row["id"];folder=root/aid;other=next(x for x in fbx["assets"] if x["id"]==aid)
        assert sha(folder/"provider-info.json")==row["provider_info_sha256"] and sha(folder/"provider-files.json")==row["provider_files_sha256"]
        for q in row["files"]:exact(folder/q["path"],{**q,"bytes":q["size"]})
        exact(folder/other["file"],other)
        for name in TEXTURES:assert image_dimensions(texture_path(root,aid,name))==[2048,2048]
        gltf=load(folder/(aid+"_2k.gltf"));assert len(gltf["materials"])==1
        assert gltf["materials"][0]["pbrMetallicRoughness"]["metallicFactor"]==0 and gltf["materials"][0]["doubleSided"]
        assert all("COLOR_0" not in p["attributes"] and p.get("mode",4)==4 for m in gltf["meshes"] for p in m["primitives"])
        actual=inspect(folder/other["file"]);assert actual==other["native_fbx_source"] and actual["source_unit_scale_cm"]==1.
        g={x["node"]:x for x in row["node_meshes"]};models=actual["models"]
        assert len(g)==len(models)==ROLES[aid][0] and {x["node"] for x in models}==set(g)
        specs=[]
        for m in models:
            independent=g[m["node"]];dim=independent["span_local_gltf_metres_xyz"]
            expected=[dim[0]*100.,dim[2]*100.,dim[1]*100.]
            assert m["triangles"]==independent["index_count"]//3
            assert all(abs(a-b)<.02 for a,b in zip(m["source_dimensions_cm"],expected))
            assert all(abs(a-b)<.001 for a,b in zip(m["source_rotation_deg"],[-90.,0.,0.]))
            assert all(abs(x-100.)<.001 for x in m["source_model_scale"])
            specs.append({**m,"independent_gltf_dimensions_cm":expected,"native_bounds_expected_cm":expected})
        result.append({"id":aid,"living":ROLES[aid][1],"stem":ROLES[aid][2],"meshes":specs})
    assert sum(len(x["meshes"]) for x in result)==13
    return result
