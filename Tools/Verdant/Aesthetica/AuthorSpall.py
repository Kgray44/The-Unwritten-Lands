"""Author the Cove mesh or the two additional scarps in a fresh private project."""
from pathlib import Path
import sys
import unreal as ue

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parents[1]/"Landscape")]
from Author import ASSETS, PROJECT, STAGE, available, require
import Flora
import Spall


def author():
    require(PROJECT.parent == STAGE and (PROJECT/"VASurfaces.uproject").is_file(), "Private project only")
    args = set(ue.SystemLibrary.get_command_line().split())
    original = "-AuthorVerdantSpall" in args
    extra = "-AuthorVerdantScarpFaces" in args
    require(original!=extra and {"-unattended","-RenderOffscreen"}<=args, "Use approved lease launch")
    if extra:
        import ScarpFaces
        folder,names,tag = ScarpFaces.FOLDER,ScarpFaces.ADDITIONS,"VA_SCARP_FACES"
        require(names==("SM_SlipBed","SM_Splinters"), "Unexpected Scarp inputs")
    else:
        folder,names,tag = Spall.FOLDER,(Spall.NAME,),"VA_SPALL"
    editor = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    require(editor and hasattr(ue,"GeometryScript_NewAssetUtils"), "Geometry Script editor")
    for mesh_name in names:
        available(folder,mesh_name)
    rock = ASSETS.load_asset(Spall.ROCK)
    require(isinstance(rock,ue.Material) and rock.get_path_name()==Spall.ROCK+".M_LittoralBeds",
            "Original Landscape stone required")
    for mesh_name in names:
        available(folder,mesh_name)
        shapes = [ScarpFaces.model(Flora,mesh_name,k) if extra else Spall.model(Flora,k)
                  for k in range(len(Spall.SIZES))]
        build(editor,rock,folder,mesh_name,shapes,tag)
    ue.log(tag+"_AUTHORED")


def build(editor,rock,folder,mesh_name,shapes,tag):
    path = folder+"/"+mesh_name
    levels, counts = [], []
    for shape in shapes:
        buffers = ue.GeometryScriptSimpleMeshBuffers(
            vertices=[ue.Vector(*p) for p in shape.points],
            triangles=[ue.IntVector(*t) for t in shape.faces],
            normals=[ue.Vector(*n) for n in shape.normals],
            vertex_colors=[ue.LinearColor(*c) for c in shape.colors],
            uv0=[ue.Vector2D(*uv) for uv in shape.uv])
        mesh = ue.DynamicMesh()
        ue.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh,buffers)
        levels.append(mesh)
        counts.append(len(shape.faces))
    options = ue.GeometryScriptCreateNewStaticMeshAssetOptions(enable_collision=False,
        enable_nanite=False, enable_recompute_normals=False, enable_recompute_tangents=True)
    available(folder,mesh_name)
    art, status = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        levels,path,options)
    require(art and art.get_path_name()==path+"."+mesh_name, f"Create {path} {status}")
    art.set_material(0,rock)
    # Match the original Scarp's conservative authoring bounds and LOD policy.
    for sign in ("positive","negative"):
        art.set_editor_property(sign+"_bounds_extension",ue.Vector(11,11,3))
    require(editor.get_lod_count(art)==2 and art.get_material(0)==rock, path)
    opt = editor.get_lod_reduction_settings(art,1)
    for name,value in (("BaseLODModel",1),("percent_triangles",1.),("percent_vertices",1.),("max_deviation",0.)):
        opt.set_editor_property(name,value)
    editor.set_lod_reduction_settings(art,1,opt)
    require(editor.set_lod_screen_sizes(art,list(Spall.SIZES)), "Screen sizes")
    require(editor.get_simple_collision_count(art)==0, "Unexpected collision")
    for i,count in enumerate(counts):
        triangles = art.get_num_triangles(i)
        require(triangles==count and art.get_num_sections(i)==1, "Unexpected render geometry")
        label = tag if mesh_name==Spall.NAME else tag+" "+mesh_name
        ue.log(f"{label} lod={i} triangles={triangles} vertices={art.get_num_vertices(i)} sections=1")
    require(ASSETS.save_loaded_asset(art,False), "Save "+path)


author()
