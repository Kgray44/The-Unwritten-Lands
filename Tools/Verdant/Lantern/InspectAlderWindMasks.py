"""Native read-only source vertex mask stratification, no asset mutation."""
from pathlib import Path
import json,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
manifest=json.loads((root/"Tools/Verdant/Lantern/Palette.json").read_text())
rows=[]
for role in ("Alder","Sapling"):
    for entry in manifest["palette"][role]:
        pkg=entry["package"];mesh=u.load_asset(pkg);assert isinstance(mesh,u.StaticMesh)
        dm=u.DynamicMesh()
        u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh,dm,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
        result=u.GeometryScript_MeshQueries.get_all_vertex_positions(dm,False)
        positions=next(x for x in (result if isinstance(result,tuple) else (result,)) if isinstance(x,u.GeometryScriptVectorList))
        verts=u.GeometryScript_List.convert_vector_list_to_array(positions)
        result=u.GeometryScript_VertexColors.get_mesh_per_vertex_colors(dm,True)
        colors=next(x for x in result if isinstance(x,u.GeometryScriptColorList))
        checks=[x for x in result if isinstance(x,bool)]
        color=u.GeometryScript_List.convert_color_list_to_array(colors)
        assert len(verts)==len(color) and checks and checks[0],(pkg,len(verts),len(color),checks)
        lower=min(v.z for v in verts);upper=max(v.z for v in verts);height=upper-lower
        # Quantify author mask per actual height stratum; no mesh positions
        # are written and no uniform-color assumption is accepted.
        tiers=[[0,[0.]*4,[1.]*4,[0.]*4] for _ in range(5)]
        for vert,col in zip(verts,color):
            tier=tiers[min(4,max(0,int(5*(vert.z-lower)/height)))];tier[0]+=1
            for i,v in enumerate((col.r,col.g,col.b,col.a)):
                tier[1][i]+=v;tier[2][i]=min(tier[2][i],v);tier[3][i]=max(tier[3][i],v)
        summary=[{"vertices":n,"mean_rgba":[x/max(n,1) for x in summ],"min_rgba":low,"max_rgba":high} for n,summ,low,high in tiers]
        rows.append({"package":pkg,"role":role,"vertices":len(verts),"source_z_cm":[lower,upper],"height_strata":summary})
        u.log(f"LANTERN_WIND_MASK asset={pkg} vertices={len(verts)} root_vertices={tiers[0][0]} crown_vertices={tiers[-1][0]}")
        dm.reset()
assert len(rows)>=17
(root/"Saved/LanternPrivate/native-alder-wind-masks.json").write_text(json.dumps(rows,indent=2))
