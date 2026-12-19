"""Add one private Cove static mesh. Leave the Landscape palette and material alone."""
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
    require({"-AuthorVerdantSpall","-unattended","-RenderOffscreen"} <=
            set(ue.SystemLibrary.get_command_line().split()), "Use approved lease launch")
    editor = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
    require(editor and hasattr(ue,"GeometryScript_NewAssetUtils"), "Geometry Script editor")
    available(Spall.FOLDER,Spall.NAME)
    rock = ASSETS.load_asset(Spall.ROCK)
    require(isinstance(rock,ue.Material) and rock.get_path_name()==Spall.ROCK+".M_LittoralBeds",
            "Original Landscape stone required")
    path = Spall.FOLDER+"/"+Spall.NAME
    levels, counts = [], []
    for level in range(len(Spall.SIZES)):
        shape = Spall.model(Flora,level)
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
    available(Spall.FOLDER,Spall.NAME)
    art, status = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        levels,path,options)
    require(art and art.get_path_name()==path+"."+Spall.NAME, f"Create {path} {status}")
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
        ue.log(f"VA_SPALL lod={i} triangles={triangles} vertices={art.get_num_vertices(i)} sections=1")
    require(ASSETS.save_loaded_asset(art,False), "Save "+path)
    ue.log("VA_SPALL_AUTHORED")


author()
