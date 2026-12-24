"""Fresh native wood-only DF qualification using actual mesh source and SDF readback."""
import hashlib,json,os,re
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.parent.parent==Path(r"D:\UnwrittenLands") and root.name=="Project" and re.fullmatch(r"WildwoodStudioWoodOcclusionAuthor-[a-f0-9]{8,40}",root.parent.name)
assert os.environ.get("UNWRITTEN_STUDIO_WOOD_FRESH")=="1"
assert hasattr(u,"StudioWoodReadback"),"Actual native SDF inspector required"
author=root/"Saved/StudioWoodAuthor.json"
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
a=json.loads(author.read_text());assert a["status"]=="WOOD_ONLY_AUTHOR_PASS_FRESH_DF_UNVERIFIED" and len(a["rows"])==6
for row in a["private_files"]:
    p=root/row["package"];assert p.stat().st_size==row["bytes"] and sha(p)==row["sha256"]
from collections import Counter
rows=[]
for r in a["rows"]:
    m=u.load_asset(r["asset"]);assert isinstance(m,u.StaticMesh)
    dm=u.DynamicMesh()
    _,outcome=u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(m,dm,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.SOURCE_MODEL,lod_index=0),False)
    assert outcome==u.GeometryScriptOutcomePins.SUCCESS
    _,ids,ok=u.GeometryScript_Materials.get_all_triangle_material_i_ds(dm)
    assert ok and dict(Counter(u.GeometryScript_List.convert_index_list_to_array(ids)))=={0:r["wood_triangles"]}
    assert [x.material_interface.get_path_name() for x in m.get_editor_property("static_materials")]==[r["actual_material"]]
    proof=u.StudioWoodReadback.verify_wood_distance_field(m)
    assert proof is True
    rows.append({**r,"native_df":True})
for row in a["private_files"]:
    p=root/row["package"];assert p.stat().st_size==row["bytes"] and sha(p)==row["sha256"]
(root/"Saved/StudioWoodFresh.json").write_text(json.dumps({"status":"WOOD_ONLY_NATIVE_DF_PASS_RUNTIME_UNQUALIFIED","author_sha256":sha(author),"rows":rows,"private_files":a["private_files"],"publication_authority":False},indent=2))
u.log("STUDIO_WOOD_FRESH COMPLETE meshes=6 actual_df=6")
