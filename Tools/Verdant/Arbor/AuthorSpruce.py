"""One-shot UE 5.9 full editor script. Only writes to the Arbor content root."""
from pathlib import Path
import os
import sys

import unreal as u

here = Path(__file__).resolve().parent
sys.path[:0] = [str(here), str(here.parents[1])]
command = set(u.SystemLibrary.get_command_line().lower().split())
if len(command & {"-arbora1","-arbormaple","-arborfloor","-arborneedle","-arborgrove","-arborshoots",
                  "-arborroots","-arborstandmaple","-arborbirch","-arborwindfall"}) > 1:
    raise ValueError("Use one native asset set per authoring window")
if command & {"-arborneedle","-arborshoots"}:
    import Needle as botanical
    import NeedleTissue as Tissue
    import Branchlets
    SPECIES, JOB, FLAG = "RedSpruceC", "A1C", "-arborneedle"
    if "-arborshoots" in command:
        FLAG = "-arborshoots"
elif "-arborwindfall" in command:
    import Windfall as botanical
    SPECIES, JOB, FLAG = "Blowdown", "3303", "-arborwindfall"
elif "-arborroots" in command:
    import Rooted as botanical
    SPECIES, JOB, FLAG = "RedSpruceD", "A1D", "-arborroots"
elif "-arborstandmaple" in command:
    import StandMaple as botanical
    import MapleTissue as Tissue
    SPECIES, JOB, FLAG = "SugarMaple", "A3M", "-arborstandmaple"
elif "-arborbirch" in command:
    import Birch as botanical
    import BirchTissue as Tissue
    SPECIES, JOB, FLAG = "PaperBirch", "A3B", "-arborbirch"
elif "-arborfloor" in command:
    import ForestFloor as botanical
    import FloorTissue as Tissue
    SPECIES, JOB, FLAG = "ForestFloor", "A2F", "-arborfloor"
elif "-arborgrove" in command:
    import GroveMaple as botanical
    import MapleTissue as Tissue
    SPECIES, JOB, FLAG = "SugarMaple", "A2G", "-arborgrove"
elif "-arbormaple" in command:
    import Maple as botanical
    import MapleTissue as Tissue
    SPECIES, JOB, FLAG = "SugarMaple", "A2", "-arbormaple"
else:
    import Spruce as botanical
    import Tissue
    SPECIES, JOB, FLAG = "RedSpruce", "A1", "-arbora1"

E = u.EditorAssetLibrary
M = u.MaterialEditingLibrary
P = u.MaterialProperty
F1 = u.CustomMaterialOutputType.CMOT_FLOAT1
F3 = u.CustomMaterialOutputType.CMOT_FLOAT3
ROOT = botanical.ROOT.rstrip("/")
assets = u.AssetToolsHelpers.get_asset_tools()
editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)


def require(ok, message):
    if not ok:
        raise RuntimeError("Arbor "+JOB+" " + message)


def boundary():
    if Path(os.environ["UNWRITTEN_REVIEW_YIELD"]).is_file():
        raise InterruptedError("Releasing authoring window between assets")


def save(asset):
    require(E.save_loaded_asset(asset, False), "save " + asset.get_path_name())
    if isinstance(asset,u.Texture2D):
        # PreSave resolves the temporary proxy. Only now inspect dimensions.
        size = asset.blueprint_get_size_x(), asset.blueprint_get_size_y()
        require(size==(Branchlets.SIZE,Branchlets.SIZE),"texture resolution")
        require(asset.get_editor_property("compression_settings")==u.TextureCompressionSettings.TC_MASKS
                and not asset.get_editor_property("srgb")
                and asset.get_editor_property("do_scale_mips_for_alpha_coverage")
                and abs(asset.get_editor_property("alpha_coverage_thresholds").w-.48)<1.e-5,
                "shoot texture encoding")
        u.log("ARBOR shoots 1024x1024 linear masks alpha=.48")
    u.log("ARBOR saved " + asset.get_path_name())


def packed_sprays():
    folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / ROOT[6:]
    source = folder/"SourceArt"/(Branchlets.NAME+".tga")
    source.parent.mkdir(parents=True,exist_ok=True)
    Branchlets.write(source)
    task = u.AssetImportTask()
    # Explicit factory avoids Interchange's absolute Factory_ node UID.
    # The legacy native TGA factory records the relative SourceArt path.
    factory = u.TextureFactory()
    for key,value in dict(filename=source.as_posix(),destination_path=ROOT,
                          factory=factory,replace_existing=False,automated=True,save=False).items():
        task.set_editor_property(key,value)
    assets.import_asset_tasks([task])
    tex, = task.get_objects()
    require(isinstance(tex,u.Texture2D) and tex.get_name()==Branchlets.NAME,"texture import")
    tex.set_editor_property("srgb",False)
    tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("alpha_coverage_thresholds",u.Vector4(0.,0.,0.,.48))
    tex.set_editor_property("do_scale_mips_for_alpha_coverage",True)
    return tex


def surface(texture=None):
    mat = assets.create_asset("M_"+SPECIES, ROOT, u.Material, u.MaterialFactoryNew())
    require(mat, "create master")
    M.set_base_material_usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, True)
    masked = hasattr(Tissue,"MASK")
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED if masked else u.BlendMode.BLEND_OPAQUE)
    mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("opacity_mask_clip_value", .48 if texture else .50)

    def node(kind, **args):
        n = M.create_material_expression(mat, getattr(u, "MaterialExpression"+kind))
        for key, value in args.items():
            n.set_editor_property(key, value)
        return n

    def scalar(key, value):
        return node("ScalarParameter", parameter_name=key, default_value=value)

    def custom(label, code, output, kind=F3, extra=(), **pins):
        expr = node("Custom", description=label, code=code, output_type=kind)
        for key, value in pins.items():
            M.add_custom_input(expr, key)
            source, channel = value if isinstance(value, tuple) else (value, "")
            require(M.connect_material_expressions(source, channel, expr, key), label+"/"+key)
        for key, fmt, prop in extra:
            M.add_custom_output(expr, key, fmt)
            require(M.connect_material_property(expr, key, prop), label+"/"+key)
        require(M.connect_material_property(expr, "", output), label)

    uv = node("TextureCoordinate")
    pigment = node("VertexColor")
    variation = node("PerInstanceRandom")
    extra_pins = {}
    if texture:
        extra_pins["Needles"] = node("TextureObject",texture=texture,
                                     sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    if masked:
        custom("Filtered branchlets", Tissue.MASK, P.MP_OPACITY_MASK, F1,
               UV=uv, Randomness=variation, **extra_pins)
    if JOB in ("A2","A2G","A3M"):
        extra_pins["PlateDepth"] = scalar("PlateDepth", .7)
    labels = {"A1":"Red spruce plates and needles", "A2":"Maple ridges and palmate veins",
              "A3B":"Birch lenticels and serrate blades",
              "A1C":"Fine plated bark and short spruce shoots", "A2F":"Pinnae, cushions, lichen and gills"}
    custom(labels["A2" if JOB in ("A2G","A3M") else JOB], Tissue.SURFACE, P.MP_BASE_COLOR,
           extra=(("Glow", F3, P.MP_SUBSURFACE_COLOR), ("Fibre", F3, P.MP_NORMAL),
                  ("Grain", F1, P.MP_ROUGHNESS)),
           UV=uv, Pigment=pigment, Randomness=variation, Facing=node("TwoSidedSign"),
           Transmission=scalar("Transmission", .22 if texture else .52),
           Wetness=scalar("Wetness", 0.), **extra_pins)
    contact = {}
    if JOB in ("A2","A2G","A3M","A3B"):
        contact["ShaftLockCm"] = scalar("ShaftLockCm",215.)
    if JOB=="A2F":
        contact.update((key,scalar(key,0.)) for key in Tissue.SCALARS)
        contact.update((key,node("VectorParameter", parameter_name=key,
                                 default_value=u.LinearColor(0.,0.,0.,0.))) for key in Tissue.VECTORS)
    custom("Coast gust and response", Tissue.SWAY, P.MP_WORLD_POSITION_OFFSET,
           Wind=node("VectorParameter", parameter_name="Wind", default_value=u.LinearColor(0,0,0,1)),
           Clock=node("Time"), Epoch=scalar("Epoch", 0.), Response=scalar("Response", 1.),
           Flex=(pigment, "A"), Randomness=variation, EyeCm=node("CameraPositionWS"),
           LocalCm=(node("LocalPosition"), "XYZ"), HeightCm=scalar("HeightCm", 1000.),
           Compliance=scalar("Compliance", .85), **contact)
    M.layout_material_expressions(mat)
    errors = M.recompile_material(mat)
    require(not errors, "master compile " + str(errors))
    return mat


def instance(master, name):
    mat = assets.create_asset("MI_"+SPECIES+"_"+name, ROOT, u.MaterialInstanceConstant,
                              u.MaterialInstanceConstantFactoryNew())
    M.set_material_instance_parent(mat, master)
    h = botanical.HABITS[name]
    if JOB in ("A1","A1C"):
        params = {"HeightCm":h.height*(1-h.lost_top), "Compliance":h.stiffness}
    else:
        params = {"HeightCm":h.height, "Compliance":h.compliance}
        if JOB in ("A2","A2G","A3M"):
            params["PlateDepth"] = min(1.,h.radius/27.)
        if JOB=="A2G":
            params["ShaftLockCm"] = botanical.LOCK
        if JOB=="A3M":
            params["ShaftLockCm"] = botanical.lock(name)
        if JOB=="A3B":
            params["ShaftLockCm"] = h.lock
    for key, value in params.items():
        require(M.set_material_instance_scalar_parameter_value(mat, key, value), key)
    M.update_material_instance(mat)
    return mat


def mesh(name, mat):
    levels, triangles = [], []
    sizes = botanical.sizes(name) if JOB=="3303" else botanical.SIZES
    for lod in range(len(sizes)):
        boundary()
        shape = botanical.model(name, lod)
        triangles.append(len(shape.faces))
        data = u.GeometryScriptSimpleMeshBuffers(
            vertices=[u.Vector(*p) for p in shape.points],
            triangles=[u.IntVector(*v) for v in shape.faces],
            normals=[u.Vector(*v) for v in shape.normals],
            vertex_colors=[u.LinearColor(*v) for v in shape.colors],
            uv0=[u.Vector2D(*v) for v in shape.uv])
        geometry = u.DynamicMesh()
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(geometry, data)
        levels.append(geometry)
    options = u.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_tangents=True)
    path = ROOT+"/SM_"+SPECIES+"_"+name
    art, status = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        levels, path, options)
    require(art, f"creation {path} {status}")
    art.set_material(0, mat)
    if JOB=="3303":
        art.set_editor_property("allow_cpu_access", True)
    padding = botanical.padding(name) if JOB=="A2F" else botanical.PADDING
    for sign in ("positive", "negative"):
        art.set_editor_property(sign+"_bounds_extension", u.Vector(*padding))
    require(editor.get_lod_count(art)==len(levels) and art.get_material(0)==mat, path)
    for level in range(1, len(levels)):
        reduction = editor.get_lod_reduction_settings(art, level)
        for key, value in (("BaseLODModel", level), ("percent_triangles", 1.),
                           ("percent_vertices", 1.), ("max_deviation", 0.)):
            reduction.set_editor_property(key, value)
        editor.set_lod_reduction_settings(art, level, reduction)
    require(editor.set_lod_screen_sizes(art, sizes), path+" screen sizes")
    require(editor.get_simple_collision_count(art)==0, path+" unexpected collision")
    for level, expected in enumerate(triangles):
        actual = art.get_num_triangles(level)
        sections = art.get_num_sections(level)
        u.log(f"ARBOR {name} lod={level} triangles={actual} vertices={art.get_num_vertices(level)} "
              f"sections={sections} expected={expected}")
        require(actual==expected and sections==1, path+" geometry mismatch")
    return art


def author():
    require({FLAG,"-unattended","-renderoffscreen"} <= command,
            "requires private unattended editor")
    require(editor and hasattr(u, "GeometryScript_NewAssetUtils"), "editor or Geometry Script absent")
    if JOB=="3303":
        botanical.author(u, command, editor, boundary, mesh, save)
        return
    if JOB=="A1D":
        # Reuse pinned A1C instances in a private project. Only new meshes
        # may be saved. No second master, shoot texture or material set.
        pending=[]
        for name in botanical.HABITS:
            boundary()
            path=ROOT+"/MI_RedSpruceC_"+name
            require(not E.does_asset_exist(ROOT+"/SM_"+SPECIES+"_"+name),"occupied "+name)
            mat=E.load_asset(path)
            require(isinstance(mat,u.MaterialInstanceConstant) and mat.get_path_name()==path+".MI_RedSpruceC_"+name,
                    "missing A1C instance "+name)
            pending.append(mesh(name,mat))
            u.log("ARBOR A1D uses "+mat.get_path_name())
        boundary()
        for obj in pending:
            save(obj)
        u.log("ARBOR A1D PASS")
        return
    if FLAG=="-arborshoots":
        require(not E.does_asset_exist(ROOT+"/"+Branchlets.NAME), "occupied texture")
        boundary()
        art = packed_sprays()
        boundary()
        save(art)
        u.log("ARBOR A1C texture PASS")
        return
    names = ["M_"+SPECIES]+[prefix+"_"+SPECIES+"_"+n for n in botanical.HABITS for prefix in ("MI","SM")]
    if JOB=="A1C":
        names.append(Branchlets.NAME)
    for n in names:
        require(not E.does_asset_exist(ROOT+"/"+n), "occupied, preserve "+n)
    boundary()
    texture = packed_sprays() if JOB=="A1C" else None
    master = surface(texture)
    pending = [texture,master] if texture else [master]
    for name in botanical.HABITS:
        boundary()
        mat = instance(master, name)
        pending.extend((mat, mesh(name, mat)))
    # Do not persist partial sets on generation/validation failure.
    boundary()
    for obj in pending:
        save(obj)
    u.log("ARBOR "+JOB+" PASS")


if FLAG in command:
    author()
