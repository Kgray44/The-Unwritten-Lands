"""Read source mesh triangles and derive private trunk-sectional geometry.

Run in the isolated D: native asset workspace, only when the shared native
slot is free. This is an offline geometry review, NOT a gameplay permit.
Never writes source assets or publishes native geometry/measurements.
"""
from pathlib import Path
import json,sys,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name!='Reach'
sys.path.insert(0,str(root/'Tools/Verdant/Lantern'))
from TrunkSection import inspect
manifest=json.loads((root/'Tools/Verdant/Lantern/Palette.json').read_text())
rows=[]
for role in ('Alder','Spruce'):
    for entry in manifest['palette'][role]:
        package=entry['package']; asset=u.load_asset(package);assert asset,package
        row={'role':role,'package':package}
        try:
            mesh=u.DynamicMesh()
            copy=u.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh if isinstance(asset,u.SkeletalMesh) else u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh
            copy(asset,mesh,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
            # Preserve vertex IDs: triangle lists reference the original vertex ordinals.
            raw=u.GeometryScript_MeshQueries.get_all_vertex_positions(mesh,False)
            positions=next(v for v in (raw if isinstance(raw,tuple) else (raw,)) if isinstance(v,u.GeometryScriptVectorList))
            verts=[(v.x,v.y,v.z) for v in u.GeometryScript_List.convert_vector_list_to_array(positions)]
            raw=u.GeometryScript_MeshQueries.get_all_triangle_indices(mesh,True)
            indices=next(v for v in (raw if isinstance(raw,tuple) else (raw,)) if isinstance(v,u.GeometryScriptTriangleList))
            tris=[(v.x,v.y,v.z) for v in u.GeometryScript_List.convert_triangle_list_to_array(indices)]
            assert verts and tris and all(0<=i<len(verts) for tri in tris for i in tri)
            # Fixed metric levels (including existing Bower clamp band region) rather
            # than relative fractions; preserve actual authored 1:1 source dimensions.
            heights=[25.003,50.003,75.003,100.003,125.003,150.003,175.003,200.003,250.003,300.003,400.003]
            row.update(source_vertices=len(verts),source_triangles=len(tris),sections=inspect(verts,tris,heights))
            mesh.reset()
        except Exception as e:
            row.update(status='UNVERIFIED',error=str(e))
        rows.append(row);u.log(f'LANTERN_TRUNK_SECTION asset={package} qualified={sum(s["state"]=="CLOSED_ROOT_CONTOUR" for s in row.get("sections",[]))}/11')
(root/'Saved/LanternPrivate/native-trunk-sections.json').write_text(json.dumps({'assets':rows,'caveat':'Mesh-plane contour geometry only; not proof of continuous surface, root connectivity or gameplay contact.'},indent=2))
