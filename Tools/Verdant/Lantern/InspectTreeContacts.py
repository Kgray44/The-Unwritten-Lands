"""Private native lower trunk radial samples: screening, NOT collider qualification."""
from pathlib import Path
import json,math,statistics,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=='D:' and root.name!='Reach'
manifest=json.loads((root/'Tools/Verdant/Lantern/Palette.json').read_text())
base='/Game/UnwrittenLands/'
paths=[('proxy',base+'Environment/SM_FirNanite'),('rock',base+'Environment/SM_BoulderFit'),('rock-source',base+'Environment/SM_Boulder'),
       ('stock',base+'Verdant/Arbor/SM_RedSpruceF_Spire'),('stock',base+'Verdant/Arbor/SM_SugarMaple_Vault'),('stock',base+'Verdant/Arbor/SM_PaperBirch_Lantern')]
for role in ('Alder','Spruce','SpruceSapling','Sapling','Stone','Moss'):
    paths.extend((role,entry['package']) for entry in manifest['palette'][role])
rows=[]
for role,p in paths:
    asset=u.load_asset(p); assert asset,p
    b=asset.get_bounds(); e=b.box_extent; o=b.origin; h=2*e.z
    row={'role':role,'package':p,'bounds_cm':[2*e.x,2*e.y,h],'origin_cm':[o.x,o.y,o.z]}
    if role not in ('rock','rock-source','Stone','Moss'):
        try:
            mesh=u.DynamicMesh()
            copy=u.GeometryScript_MeshAssetFunctions.copy_mesh_from_skeletal_mesh if isinstance(asset,u.SkeletalMesh) else u.GeometryScript_MeshAssetFunctions.copy_mesh_from_static_mesh
            copy(asset,mesh,u.GeometryScriptCopyMeshFromAssetOptions(),u.GeometryScriptMeshReadLOD())
            raw=u.GeometryScript_MeshQueryFunctions.get_all_vertex_positions(mesh,True)
            args=raw if isinstance(raw,tuple) else (raw,)
            positions=next(v for v in args if isinstance(v,u.GeometryScriptVectorList))
            vertices=u.GeometryScript_ListUtilityFunctions.convert_vector_list_to_array(positions)
            radius_rows=[]
            fractions=(.02,.04,.06,.10,.15,.20,.30); bands=[h*f for f in fractions]
            band=max(1.,h*.008); bins=[[] for _ in bands]
            # Sample the source mesh deterministically once. Bound Python work
            # for very high-poly source assets; record the stride explicitly.
            stride=max(1,len(vertices)//250000)
            row['source_vertices']=len(vertices);row['vertex_stride']=stride
            for k in range(0,len(vertices),stride):
                v=vertices[k]; z=v.z
                if z<bands[0]-band or z>bands[-1]+band: continue
                for i,level in enumerate(bands):
                    if abs(z-level)<=band: bins[i].append(math.hypot(v.x,v.y));break
            for z,local in zip(bands,bins):
                if local:
                    local.sort(); n=len(local)
                    radius_rows.append({'height_cm':z,'vertices':n,'p10_radius_cm':local[int((n-1)*.1)],'median_radius_cm':statistics.median(local)})
            assert radius_rows,'No lower trunk samples'
            row['radial_samples']=radius_rows
            mesh.reset()
        except Exception as exc:
            row['geometry_status']='UNVERIFIED';row['error']=str(exc)
    rows.append(row)
result={'assets':rows,'caveat':'Root-pivot radial vertex percentiles are a screening measurement, not collision, grapple or attachment proof.'}
(root/'Saved/LanternPrivate/native-contacts.json').write_text(json.dumps(result,indent=2))
u.log(f'LANTERN_CONTACT_AUDIT assets={len(rows)} radial={sum(bool(r.get("radial_samples")) for r in rows)}')
