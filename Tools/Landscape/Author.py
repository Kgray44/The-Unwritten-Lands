"""One-shot UE 5.9 Geometry Script authoring. Never overwrite existing art."""
import os
import sys
from pathlib import Path
import unreal as u

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import Bloom
import Flora
from Flora import NAMES, STONE
sys.path.insert(0, str(HERE.parent))
from WindField import FIELD

ROOT = "/Game/UnwrittenLands/Landscape"
E = u.EditorAssetLibrary
M = u.MaterialEditingLibrary
P = u.MaterialProperty

COLOR = """
float3 w = Point.xyz*.01;
float2 span = fwidth(Tex);
float detail = 1.-smoothstep(.027,.18,span.x+span.y);
float bands = sin(dot(w,float3(23.,34.,9.)) + 2.*sin(w.z*7.+w.x*11.));
float3 pigment = Pigment.rgb;
float2 relief = 0.;
float midrib = frac(Tex.x)-.5;
float branch = step(1.5,Tex.x)*(1.-step(5.5,Tex.x));
if(Tex.x > 3.5 && Tex.x < 5.5) {
    // Lenticels and curling white bark, periodic around the trunk.
    float around = Tex.x*6.283185307;
    float seam = sin(61.*Tex.y+sin(4.*around)+1.6*sin(11.*Tex.y));
    float marks = smoothstep(.74,.99,seam)*saturate(2.*sin(3.*around+Tex.y*3.));
    float focus = 1.-smoothstep(.008,.057,span.y+.4*span.x);
    pigment *= 1.-.78*marks*focus;
    relief.y = .27*marks*focus;
}
else if(branch > .5) {
    float kink = .41*sin(4.2*Tex.y+Variation*7.);
    float plate = frac(Tex.x*21.+kink+.28*sin(Tex.y*13.))- .5;
    float crease = (1.-smoothstep(.04,.18,abs(plate)))*(1.-smoothstep(.013,.05,span.x));
    pigment *= 1.-.54*crease;
    relief.x = plate*crease*3.7;
}
else {
    float vein = abs(midrib);
    float lateral = abs(frac(12.*Tex.y-2.1*vein)-.5);
    pigment *= 1.+detail*(.18*(1.-smoothstep(.0,.06,vein))+.074*(1.-smoothstep(.0,.15,lateral)));
    relief = float2(.25*midrib,.14*(lateral-.25))*detail;
}
float tint = (Variation-.5)*.31;
float3 result = saturate(pigment * float3(1.+tint,1.+.4*tint,1.-.34*tint)
    * (.93+.14*bands*detail)*(1.-.21*saturate(Wetness)));
BackScatter = result*float3(1.17,1.04,.72)*saturate(Transmission)*(1.-branch);
FibreNormal = normalize(float3(relief,1.));
return result;
"""
BED = """
float3 w = Point.xyz*.01;
float grain = sin(w.x*19.+sin(w.y*17.))*sin(w.z*27.+w.y*9.);
float plane = w.z*6.3-w.y*.74 + .18*sin(w.x*1.13+w.z*.62)+.16*sin(w.y*3.2);
float seam = smoothstep(.68,.99,sin(plane+.31*sin(plane*2.7)+.06*grain));
float wash = saturate(1.-w.z*.42);
float saltBand = 1.-smoothstep(.18,1.6,abs(w.z-1.2));

float3 film = lerp(float3(1.,1.,1.),float3(.66,.70,.64),max(Wetness*.72,wash));
return Pigment.rgb*(.98+.1*grain-.29*seam+.09*sin(plane*.28)-.21*saltBand)*film;
"""
MASK = """
float2 st = float2(frac(Tex.x)-.5,Tex.y);
float edge = abs(st.x);
float2 width = fwidth(Tex);
float nearDetail = 1.-smoothstep(.042,.22,width.x+width.y);
if(Tex.x > 7.5) {
    float lane = st.y*6.1+st.x*.85;
    float2 v = float2((edge-.218)*3.6, (frac(lane)-.5)*1.48);
    float lobe = 1.-dot(v,v);
    return lerp(.344-edge,max(.061-edge,lobe),nearDetail);
}
if(Tex.x > 5.5) {
    float tip = sin(82.*st.y-9.*edge+sin(13.*st.y));
    return max(.06-edge, .27+.22*nearDetail*tip-edge);
}
return 1.;
"""
BEND = """
float speed=length(Wind.xy);
if (Flex<.001 || speed<.001) return 0.;
float2 dir=Wind.xy/max(.01,speed);
float2 side=float2(-dir.y,dir.x);
float2 centre=Point.xy;
float seconds=Clock+Epoch;
""" + FIELD + """
float t=seconds-dot(centre,dir)*.0008;
float pulse=.57+.23*sin(t*1.9)+.12*sin(4.72*t+Point.z*.017+Variation*5.);
float bend=Response*Flex*min(1.,speed*.071)*(.75+.5*front*Wind.z)*pulse;
return float3((dir+side*(.21*eddy+.09*ripple))*bend*7.,-.68*bend*bend);
"""


def require(ok, detail):
    if not ok:
        raise RuntimeError("Landscape authoring stopped at " + detail)


def check_yield():
    signal = os.environ.get("UNWRITTEN_REVIEW_YIELD")
    if signal and Path(signal).is_file():
        raise InterruptedError("Yield between assets")


def material(stone):
    check_yield()
    name = "M_LittoralBeds" if stone else "M_Woodland"
    path = ROOT+"/"+name
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        require(isinstance(mat, u.Material), path)
        required = [P.MP_BASE_COLOR, P.MP_ROUGHNESS]
        if not stone:
            required.extend([P.MP_OPACITY_MASK, P.MP_WORLD_POSITION_OFFSET, P.MP_SUBSURFACE_COLOR, P.MP_NORMAL])
        require(all(M.get_material_property_input_node(mat, prop) for prop in required), path+" missing input")
        return mat
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, u.Material, u.MaterialFactoryNew())
    M.set_base_material_usage(mat, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES, True)
    mat.set_editor_property("two_sided", True)
    if not stone:
        mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
        mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        mat.set_editor_property("opacity_mask_clip_value", .015)

    def node(kind, **args):
        n = M.create_material_expression(mat, getattr(u, "MaterialExpression"+kind))
        for k, v in args.items():
            n.set_editor_property(k, v)
        return n

    def custom(label, code, output, **pins):
        c = node("Custom", description=label, code=code)
        for pin, expr in pins.items():
            M.add_custom_input(c, pin)
            src, channel = expr if isinstance(expr, tuple) else (expr, "")
            require(M.connect_material_expressions(src, channel, c, pin), path+"/"+label+"/"+pin)
        if code == COLOR:
            for key, sink in (("BackScatter", P.MP_SUBSURFACE_COLOR),("FibreNormal", P.MP_NORMAL)):
                M.add_custom_output(c, key, u.CustomMaterialOutputType.CMOT_FLOAT3)
                require(M.connect_material_property(c, key, sink), path+"/"+key)
        require(M.connect_material_property(c, "", output), path+"/"+label)

    pigment = node("VertexColor")
    pos = node("WorldPosition", world_position_shader_offset=
               u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    wet = node("ScalarParameter", parameter_name="Wetness", default_value=0.)
    args = dict(Point=pos, Pigment=pigment, Wetness=wet)
    if not stone:
        tex = node("TextureCoordinate")
        variation = node("PerInstanceRandom")
        args.update(Tex=tex, Variation=variation,
                    Transmission=node("ScalarParameter", parameter_name="Transmission", default_value=.53))
        custom("Leaflets and needles", MASK, P.MP_OPACITY_MASK, Tex=tex)
        custom("Shared wind", BEND, P.MP_WORLD_POSITION_OFFSET, Point=pos, Clock=node("Time"),
               Epoch=node("ScalarParameter", parameter_name="Epoch", default_value=0.),
               Response=node("ScalarParameter", parameter_name="Response", default_value=1.),
               Wind=node("VectorParameter", parameter_name="Wind", default_value=u.LinearColor(0,0,0,1)),
               Variation=variation, Flex=(pigment, "A"))
    custom("Strata" if stone else "Bark and foliage", BED if stone else COLOR, P.MP_BASE_COLOR, **args)
    custom("Damp surface", "return .81-.39*saturate(Wetness);", P.MP_ROUGHNESS, Wetness=wet)
    M.layout_material_expressions(mat)
    errors = M.recompile_material(mat)
    if errors:
        raise RuntimeError(f"{path} failed to compile {errors}")
    require(E.save_loaded_asset(mat, False), "save "+path)
    return mat


def lod_sizes(name):
    if name not in NAMES and name not in Bloom.SLOTS:
        import BeachArt
        if name in BeachArt.NAMES:
            return [1., .092]
    return list(Bloom.LEVELS) if name in Bloom.SLOTS else Flora.lod_sizes(name)


def model(name, level):
    if name not in NAMES and name not in Bloom.SLOTS:
        import BeachArt
        if name in BeachArt.NAMES:
            return BeachArt.model(name, level)
    return (Bloom if name in Bloom.SLOTS else Flora).model(name, level)


def set_authored_levels(mesh, name, editor):
    # Geometry Script stores all source descriptions but default reduction
    # can still rebuild a level from LOD0. Use the corresponding source model.
    for level in range(1,len(lod_sizes(name))):
        opt = editor.get_lod_reduction_settings(mesh,level)
        opt.set_editor_property("BaseLODModel",level)
        opt.set_editor_property("percent_triangles",1.)
        opt.set_editor_property("percent_vertices",1.)
        opt.set_editor_property("max_deviation",0.)
        editor.set_lod_reduction_settings(mesh,level,opt)


def check_render_levels(mesh, name):
    for level in range(len(lod_sizes(name))):
        actual = mesh.get_num_triangles(level)
        expected = len(model(name,level).faces)
        require(actual==expected, f"{name} LOD{level} rendered {actual} of {expected} triangles")


def asset(name, mat):
    path = ROOT+"/SM_"+name
    check_yield()
    sizes = lod_sizes(name)
    editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    if E.does_asset_exist(path):
        existing = E.load_asset(path)
        require(isinstance(existing, u.StaticMesh), path)
        require(editor.get_lod_count(existing)==len(sizes) and existing.get_material(0)==mat,
                path+" contains different art, inspect without replacing it")
        return
    levels = []
    for i in range(len(sizes)):
        shape = model(name, i)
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
    mesh, status = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(levels, path, options)
    if not mesh:
        raise RuntimeError(f"Cannot author {path} {status}")
    mesh.set_material(0, mat)
    for sign in ("positive", "negative"):
        mesh.set_editor_property(sign+"_bounds_extension", u.Vector(11, 11, 3))
    require(editor.get_lod_count(mesh)==len(sizes) and mesh.get_material(0)==mat, path+" levels or material")
    if len(sizes)>1:
        set_authored_levels(mesh, name, editor)
        require(editor.set_lod_screen_sizes(mesh, sizes), path+" level thresholds")
    check_render_levels(mesh,name)
    require(E.save_loaded_asset(mesh, False), "save "+path)
    u.log(f"LANDSCAPE saved {path} levels={len(sizes)}")


def planting(flowers=False):
    name = "DA_MeadowBloom" if flowers else "DA_WindwardPlanting"
    path = ROOT+"/"+name
    check_yield()
    replacements={slot:name for name,slot in Bloom.SLOTS.items()} if flowers else {}
    species = {key:E.load_asset(ROOT+"/SM_"+replacements.get(key,key)) for key in NAMES}
    require(all(isinstance(v, u.StaticMesh) for v in species.values()), "palette mesh classes")
    # Count the render data Unreal actually built, including any simplification
    # or vertex splits. These are shared asset counts, never frame or VRAM data.
    editor = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    for slot, mesh in species.items():
        check_yield()
        key=replacements.get(slot,slot)
        for level in range(editor.get_lod_count(mesh)):
            triangles = mesh.get_num_triangles(level)
            vertices = mesh.get_num_vertices(level)
            u.log(f"LANDSCAPE native mesh={key} lod={level} triangles={triangles} vertices={vertices}")
    if E.does_asset_exist(path):
        existing = E.load_asset(path)
        require(isinstance(existing, u.WindwardPlanting), path)
        mapped = {str(key):asset for key,asset in existing.get_editor_property("species").items()}
        require(mapped==species, path+" contains different assignments, inspect without replacing it")
        return
    factory = u.DataAssetFactory()
    factory.set_editor_property("data_asset_class", u.WindwardPlanting)
    palette = u.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, u.WindwardPlanting, factory)
    palette.set_editor_property("species", species)
    require(len(palette.get_editor_property("species"))==len(NAMES), path+" palette count")
    require(E.save_loaded_asset(palette, False), "save "+path)


if "-LandscapeAuthor" in u.SystemLibrary.get_command_line():
    cmd = u.SystemLibrary.get_command_line()
    require("-LandscapeAuthor" in cmd and "-unattended" in cmd, "command line")
    require(u.get_editor_subsystem(u.StaticMeshEditorSubsystem) is not None,
            "StaticMeshEditorSubsystem unavailable, start the full editor with -ExecutePythonScript")
    require(hasattr(u,"WindwardPlanting") and hasattr(u,"GeometryScript_NewAssetUtils"),
            "enable GeometryScripting and build the WindwardPlanting editor module first")
    if "-LandscapeFlowers" in cmd:
        # A new library only. Leave even the original test assignments alone.
        files=["DA_MeadowBloom"]+["SM_"+key for key in Bloom.SLOTS]
        require(not any(E.does_asset_exist(ROOT+"/"+p) for p in files),
                "flower asset already present, inspect manually")
        require(E.does_asset_exist(ROOT+"/DA_WindwardPlanting"),"missing original library")
        woodland=E.load_asset(ROOT+"/M_Woodland")
        require(isinstance(woodland,u.Material),"missing woodland material")
        for species in Bloom.SLOTS:
            asset(species,woodland)
        planting(flowers=True)
        u.log("LANDSCAPE alternate blooms PASS")
    else:
        mats = (material(False), material(True))
        for species in NAMES:
            asset(species, mats[species in STONE])
        planting()
        u.log("LANDSCAPE author PASS")
