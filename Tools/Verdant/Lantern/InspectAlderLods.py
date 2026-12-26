"""Read-only actual source Alder native LOD/material slot audit, no mutation.
Native regular LOD/impostor layout is separate from Nanite GPU cluster choice.
"""
from pathlib import Path
import json,unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.drive.upper()=="D:" and root.name=="Wildwood-Lantern-Hollow"
manifest=json.loads((root/"Tools/Verdant/Lantern/Palette.json").read_text())
sub=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
rows=[]
for role in ("Alder","Sapling"):
    for entry in manifest["palette"][role]:
        p=entry["package"];mesh=u.load_asset(p);assert isinstance(mesh,u.StaticMesh)
        count=sub.get_lod_count(mesh);screens=list(sub.get_lod_screen_sizes(mesh))
        settings=sub.get_nanite_settings(mesh);slots=mesh.get_editor_property("static_materials")
        lods=[]
        for lod in range(count):
            sections=[]
            for sec in range(mesh.get_num_sections(lod)):
                slot=sub.get_lod_material_slot(mesh,lod,sec)
                assert 0<=slot<len(slots),(p,lod,sec,slot)
                mat=slots[slot].material_interface;assert mat
                sections.append({"section":sec,"slot":slot,"material":mat.get_path_name(),"blend":str(mat.get_blend_mode())})
            lods.append({"lod":lod,"screen_size":float(screens[lod]),"vertices":sub.get_number_verts(mesh,lod),"sections":sections})
        rows.append({"asset":p,"role":role,"nanite_enabled":bool(settings.get_editor_property("enabled")),"lods":lods})
assert len(rows)==17
(root/"Saved/LanternPrivate/native-alder-lods.json").write_text(json.dumps(rows,indent=2))
u.log(f"LANTERN_ALDER_LOD_AUDIT source_meshes={len(rows)} native_lods={sum(len(x['lods']) for x in rows)} read_only=1")
