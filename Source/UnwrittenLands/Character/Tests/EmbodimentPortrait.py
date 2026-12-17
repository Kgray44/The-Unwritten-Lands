"""One-time native authoring from EmbodimentPortraitBake.py. Never touch a map."""
from pathlib import Path
import json

ROOT = "/Game/UnwrittenLands/Characters/Portrait"
TEXTURE = "T_WandererPortrait"
MATERIAL = "M_WandererPortrait"
MESH = "SM_WandererHead"


HAZEL = "M_HazelFace"
WILLOW = "M_WillowFace"
LINDEN = "M_LindenFace"
IRIS = "M_IrisFace"
SABLE = "M_SableFace"
SMILE = "M_SmileFace"
CHESTNUT = "M_ChestnutFace"
LARK = "M_LarkFace"


def portrait_material(u, tools, texture, name=MATERIAL):
    lib = u.MaterialEditingLibrary
    mat = tools.create_asset(name, ROOT, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    mat.set_editor_property("opacity_mask_clip_value", .31)

    def node(kind, **props):
        expr = lib.create_material_expression(mat, getattr(u, "MaterialExpression" + kind))
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def connect(label, target, code, **pins):
        expr = node("Custom", description=label, code=code)
        for pin, (source, output) in pins.items():
            lib.add_custom_input(expr, pin)
            assert lib.connect_material_expressions(source, output, expr, pin), pin
        assert lib.connect_material_property(expr, "", target), label

    sample = node("TextureSample", texture=texture)
    colors = node("VertexColor")
    wet = node("ScalarParameter", parameter_name="HairWetness", default_value=0.)
    drift = node("VectorParameter", parameter_name="HairDrift", default_value=u.LinearColor(0, 0, 0, 0))
    props = u.MaterialProperty
    def vector(name, r=0., g=0., b=0.):
        return node("VectorParameter", parameter_name=name, default_value=u.LinearColor(r, g, b, 1.)), ""

    chart = node("TextureCoordinate")
    side = node("TwoSidedSign")
    surface = {"Regions": (colors, ""), "Damp": (wet, "")}
    # Keep the earlier response at zero and expose the new finish in the
    # Material Instance editor. It never changes world lighting or exposure.
    adaptive = name in (IRIS, SABLE, SMILE, CHESTNUT, LARK)
    diffuse = node("ScalarParameter", parameter_name="FiberDiffusion",
                   default_value=1. if adaptive or name in ("M_BriarFace", HAZEL, WILLOW, LINDEN) else 0.)
    finish = {"Softness": (diffuse, "")}
    local = node("PreSkinnedPosition")
    acting = vector("FaceMotion")
    detail = {}
    skin_code = mask_code = sweep_code = offset = volume_code = ""
    roughness = """
float silk = saturate(Softness);
float dry = lerp(.608, .584+.096*silk, Regions.r);
float sheen = lerp(.463, .362+.198*silk, Regions.r);
return lerp(lerp(dry, sheen, rain), .165, Regions.g);
"""
    gloss = finish
    reflection = normal_detail = ""
    fiber, arc = {}, {}
    if adaptive or name in (HAZEL, WILLOW, LINDEN):
        from EmbodimentHazel import HAZEL_SKIN, HAZEL_MASK, HAZEL_SWEEP
        interp = node("VertexInterpolator")
        assert lib.connect_material_expressions(local, "", interp, "")
        detail = dict(RestCm=(interp, ""), Acting=acting,
                      Width=(node("ScalarParameter", parameter_name="BrowHalfWidthCm", default_value=.305), ""),
                      BrowStrength=(node("ScalarParameter", parameter_name="BrowDensity", default_value=.94), ""))
        skin_code, mask_code, sweep_code, offset = HAZEL_SKIN, HAZEL_MASK, HAZEL_SWEEP, "comb + "
        if adaptive or name in (WILLOW, LINDEN):
            from EmbodimentWillow import WILLOW_SKIN, WILLOW_ROUGHNESS, WILLOW_SWEEP
            skin_code += WILLOW_SKIN
            sweep_code = WILLOW_SWEEP
            roughness = WILLOW_ROUGHNESS
            gloss = dict(Bind=(interp, ""), Chart=(chart, ""))
            if adaptive or name == LINDEN:
                from EmbodimentLinden import LINDEN_ARC, LINDEN_GLOSS, LINDEN_NORMAL, LINDEN_REFLECTION
                arc = dict(Inset=(node("ScalarParameter", parameter_name="TempleInsetCm", default_value=.52), ""))
                fiber = dict(Diffusion=(node("ScalarParameter", parameter_name="LockDiffusion", default_value=1.), ""))
                gloss.update(fiber)
                sweep_code += LINDEN_ARC
                reflection, normal_detail = LINDEN_REFLECTION, LINDEN_NORMAL
                roughness = WILLOW_ROUGHNESS.replace("return lerp(", LINDEN_GLOSS+"return lerp(")
                assert roughness.count(LINDEN_GLOSS)==1
    if name in (CHESTNUT,LARK):
        # Height alone would collapse the highest locks onto a single
        # offset. At the part, measure distance from the moving pole in
        # the scalp plane. Blend back into the lower rows above the ear.
        crown = ""
        scale = ""
        if name==LARK:
            arc["LayerMotion"] = (node("ScalarParameter",parameter_name="LayerMotion",default_value=1.),"")
            scale = " * saturate(LayerMotion)"
            crown = """
    float radius = length(LocalCm.xy);
    row = lerp(row, min(radius/8.6,1.4),smoothstep(11.5,16.5,LocalCm.z));
"""
            normal_detail += """
// Small groups break up the broad sheet of reflected light, including
// the base. Fade before the spacing falls below a few screen pixels.
float resolvedGroup = 1.-smoothstep(1.8,5.4,fwidth(px.x));
float bend = .57*px.x + .79*sin(.071*px.y+.08*px.x);
tilt += Regions.r * resolvedGroup * (.066+.025*Regions.b) * sin(bend);
"""

        arc["Flow"] = (node("TextureObjectParameter",parameter_name="HairFlow",texture=texture),"")
        arc["FullCut"] = (node("ScalarParameter",parameter_name="UseHairFlow",default_value=0.),"")
        # Map both layers in continuous head space. Never multiply this
        # displacement by the old mask, which pins most of the crown.
        volume_code = """
float3 bodyMotion = 0.;
if (FullCut > .5 && Strand > .0)
{
    float azimuth = atan2(LocalCm.y,LocalCm.x+.00001)*.15915494309;
    float row = clamp((17.-LocalCm.z)*.25,0.,6.);
""" + crown + """    float2 fieldUV = float2(azimuth+(.5/24.),(row+.5)/14.);
    float3 baseField = Texture2DSampleLevel(Flow,FlowSampler,fieldUV,0).rgb;
    float3 endsField = Texture2DSampleLevel(Flow,FlowSampler,fieldUV+float2(0.,.5),0).rgb;
    // Loose strands leave the surrounding layer smoothly near their
    // roots. They share its motion before bending out into the breeze.
    float release = Loose*smoothstep(.01,.34,Weight);
    float3 localMove = lerp(baseField,endsField,release)""" + scale + """;
    bodyMotion = (localMove.x*Front.xyz+localMove.y*right+localMove.z*Axis.xyz)*Strand;
    follow = 0.;
}
"""
        sweep_code += """
comb += bodyMotion;
"""
        # Optional contact for Wren only. Evaluate in the head's frame
        # after the existing offsets. Lift along the side rather than
        # pinning a whole spring when the tucked hair grazes the jaw.
        arc["Contact"] = (node("ScalarParameter", parameter_name="JawContact", default_value=0.), "")
        sweep_code += """
if (Contact > 0. && freeTip > 0. && Weight > .005 && LocalCm.z < 4.)
{
    float3 shifted = comb + hair*Weight;
    float3 q = LocalCm + float3(dot(shifted,Front.xyz),dot(shifted,right),dot(shifted,Axis.xyz));
    float side = sign(LocalCm.y);
    float jaw = min(6.60+.17*q.z,min(6.+.455*(q.z+3.),5.34+.785*(q.z+4.)));
    float edgeX = max(0.,q.x-4.55);
    // Compress the layer gradually. Projecting every intersecting point
    // directly onto the face folds neighbouring ribbons onto each other.
    float gap = .60*(jaw-.085*edgeX*edgeX+.055-side*q.y)+.42;
    float taper = saturate((gap+.10)*5.);
    float push = min(1.72,max(gap-.10,0.)+.10*taper*taper);
    float mask = freeTip*smoothstep(.005,.10,Weight)*smoothstep(1.6,3.4,LocalCm.x)
               * smoothstep(3.5,4.65,abs(LocalCm.y))*(1.-smoothstep(2.5,4.,LocalCm.z));
    comb += right*(side*mask*push*saturate(Contact));
}
"""
        # Only affect hair. The original atlas stores separate color islands
        # for the bob and loose locks. Both use the same dye and coverage.
        detail["CombContrast"] = (node("ScalarParameter", parameter_name="CombContrast", default_value=.86), "")
        skin_code += """
// Reuse the filtered atlas sample and comb. Unresolved subpixel locks
// fade to the average dye. The slower grain follows the loose lock UVs,
// in units of the same 2048 texel chart as the Willow skin.
float strength = saturate(CombContrast)*Regions.r;
float dye = strength*smoothstep(.035,.175,intensity);
lock *= lerp(float3(1.,1.,1.),float3(.80,.91,.98),dye);
float resolveComb = 1.-smoothstep(2.2,6.0,fwidth(a));
float group = sin(.451*a+.56*comb+.39*sin(.043*b));
float fibers = group*(.186+.067*comb) + .086*(.5-group*group);
lock *= 1.+strength*Regions.b*resolveComb*fibers*(1.-.28*rain);
"""
        if name==LARK:
            skin_code += """
// Carry a coarser group through the inner locks, even when wet.
float waveBand = sin(.246*a+.77*group+.59*sin(.035*b+.022*a));
lock *= 1.+strength*(1.-smoothstep(4.,9.,fwidth(a)))*(.148-.042*Regions.b)*waveBand;
"""
    gaze = node("VectorParameter", parameter_name="Gaze", default_value=u.LinearColor(0,0,0,0))
    pupil = "float pupil = smoothstep(.285,.35,r);"
    rotations = "float2 s = sin(Angles.xy), c = cos(Angles.xy);"
    if adaptive:
        # Two unused components of existing vector uniforms, one extra
        # material connection. Retain the iris rim and all non-eye regions.
        arc.update(Vergence=(gaze, "A"))
        pupil = """float pupilShift = clamp(Acting.b,-.08,.131);
float pupil = smoothstep(.285+pupilShift,.35+pupilShift,r);"""
        rotations = """float2 gazeXY = float2(Angles.x-sign(LocalCm.y)*clamp(Vergence,0.,.05),Angles.y);
float2 s = sin(gazeXY), c = cos(gazeXY);"""
    connect("Complexion, limbal ring, iris and layered hair", props.MP_BASE_COLOR, """
float rain = saturate(Damp);
// Keep the atlas variation of the cheeks, lips and brow under the complexion.
float3 skin = Pigment.rgb * Complexion.rgb / float3(.70,.42,.27) * (.946 - .04*rain);
// Both irises are painted on a 512px inset. Modulate only within the
// limbal ring, retaining the original radial striae as luminance.
float2 tile = Chart.xy * 2048.0 - float2(512.0,368.0);
float r = min(length(tile-float2(361.5,152.5)), length(tile-float2(148.5,363.5))) / 59.5;
""" + pupil + """
float ring = 1.0 - .71*smoothstep(.78,.976,r);
float detail = clamp(dot(Pigment.rgb,float3(12.,18.,4.)),.40,1.65);
float3 iris = IrisTint.rgb * detail * ring * lerp(float3(1.11,.86,.54),1.0,smoothstep(.35,.63,r));
float3 globe = lerp(lerp(float3(.0018,.0012,.001),iris,pupil),
                    Pigment.rgb * .75, smoothstep(.99,1.09,r));
// Differentiate overlapping locks. Soaked fibers absorb more light.
float intensity = dot(Pigment.rgb,float3(.45,.42,.13));
float value = .17 + 2.15*intensity/(intensity+.043);
float grain = .055*sin(Chart.x*2310.+.31*sin(Chart.y*166.)) + .032*sin(Chart.x*580.+Chart.y*11.);
float back = saturate(-SignOfFace);
float3 lock = HairTint.rgb * value * (1.0 - .48*rain) * (1.0+.09*Regions.b+grain) * (1.-.54*back);
// The brow, upper fringe and fine lower lashes use independent texture islands.
// Tone down individual lower lashes while preserving the eyelid at small sizes.
float lower = smoothstep(.275,.299,Chart.y);
float3 brow = lerp(HairTint.rgb * (1.28 + 4.*intensity), Complexion.rgb, .065+.34*lower);
// Fine strands retain dye in the highlights. Keep this separate from the
// scalp shadow and from the iris and skin tints.
float strand = saturate(Softness) * Regions.b;
float fiber = sin(Chart.x*6575. + 1.22*sin(Chart.y*74.));
lock *= 1. + strand * (.035 + .083*fiber*(1.-smoothstep(.00024,.0012,fwidth(Chart.x))));
brow *= 1. - .11*lower*saturate(Softness);
""" + skin_code + """float3 base = lerp(skin, lock, Regions.r);
base = lerp(base, globe, Regions.g);
return saturate(lerp(base, brow, Regions.b*(1.0-Regions.r)));
""", Pigment=(sample, ""), Chart=(chart, ""),
            Complexion=vector("SkinTone", .424, .246, .151), IrisTint=vector("IrisColor", .062, .048, .023),
            HairTint=vector("HairColor", .033, .016, .009), SignOfFace=(side, ""), **surface, **finish, **detail)
    connect("Cut strands and clear cornea", props.MP_OPACITY_MASK, """
// Preserve opaque skin across the margins of small UV charts at distant mips.
float coverage = saturate(dot(Regions.rgb, float3(1,1,1)));
float fine = Regions.b*(1.-Regions.r);
float lash = smoothstep(.175,.183,Chart.y);
float lower = smoothstep(.275,.299,Chart.y);
float mask = CoverageAlpha * (1.-fine*(.265 + .19*lash + (.16-.058*saturate(Softness))*lower));
""" + mask_code + """return lerp(1.0, mask, coverage*(1.0-Regions.r*Regions.b));
""", CoverageAlpha=(sample, "A"), Regions=(colors, ""), Chart=(chart, ""), **finish)
    reflection_pins = {}
    if name in (SABLE, SMILE, CHESTNUT, LARK):
        # UE maps this low dielectric specular range to micro-occlusion at
        # grazing angles. Evaluate the path across the underlying ribbons
        # before their fine normal detail, so comb noise cannot modulate it.
        reflection_pins = dict(
            CardNormal=(node("VertexNormalWS"), ""),
            ToViewer=(node("CameraVectorWS"), ""),
            Depth=(node("ScalarParameter", parameter_name="FiberDepth", default_value=1.2), ""))
        reflection += """
// Approximate transmission through overlapping fibers as 1/(1+optical depth).
// Excess path length is sec(theta)-1 on either side. Limit it for a finite
// tuft at the silhouette. Depth zero restores the original Iris reflection.
float facingCos = clamp(abs(dot(CardNormal.xyz,ToViewer.xyz)),.16,1.);
hair *= facingCos / (facingCos + clamp(Depth,0.,3.)*(1.-facingCos));
"""
    connect("Soft backlit fibers and moist eye surface", props.MP_SPECULAR, """
float previous = lerp(.14, .31 + .06*Damp, saturate(SignOfFace));
float brushed = lerp(.052, .092 + .045*saturate(Damp), saturate(SignOfFace));
float hair = lerp(previous, brushed, saturate(Softness));
""" + reflection + """return lerp(lerp(.34,hair,Regions.r), .53, Regions.g);
""", SignOfFace=(side, ""), **surface, **finish, **fiber, **reflection_pins)
    connect("Damp skin, slick hair and eye gloss", props.MP_ROUGHNESS, """
float rain = saturate(Damp);
""" + roughness, **surface, **gloss)
    connect("Grain along the brushed fibers", props.MP_NORMAL, """
// Hair atlas columns follow the comb. Filter narrow filaments as the
// material recedes. Other regions retain their smooth fitted normals.
float2 px = Chart.xy*2048.;
float resolved = 1.-smoothstep(.6,3.4,fwidth(px.x));
float ripple = .4*sin(px.y*.13) + .55*sin(px.x*.42);
float fine = sin(2.8*px.x+ripple) + .43*cos(5.9*px.x+.22*px.y);
float tilt = Regions.r * (.178+.044*Damp) * resolved * fine;
""" + normal_detail + """return normalize(float3(tilt,.18*tilt,1.));
""", Chart=(chart, ""), **surface, **fiber)
    smile_code, lids = "", {}
    if name in (SMILE, CHESTNUT, LARK):
        lids = {"LidLiftCm": (node("ScalarParameter", parameter_name="SmileLiftCm", default_value=.08), "")}
        smile_code = """
// Follow the fitted lower lid in head space, including the roots of the
// lashes across the UV seam. Leave the moving upper lid and eyes alone.
float smileD = y - 3.04;
float smileH = LocalCm.z - (3.57 + .045*smileD + .126*smileD*smileD);
float lidBand = (1.-saturate(Strand+Eye))*smoothstep(7.6,8.32,LocalCm.x)
              * (1.-smoothstep(.70,1.32,abs(smileD)))
              * smoothstep(-.85,-.15,smileH)*(1.-smoothstep(.11,.21,smileH));
expression += (Axis.xyz + Front.xyz*.375) * (clamp(LidLiftCm,0.,.10)*smile*(1.-blink)*lidBand);
"""
    connect("Spring-driven locks, clumping, gaze and blink", props.MP_WORLD_POSITION_OFFSET, """
float t = frac((Seconds + Angles.z) / 13.7) * 13.7;
float d = min(min(abs(t-2.17), abs(t-5.48)), min(abs(t-5.81), abs(t-10.93)));
float blink = 1.0 - smoothstep(.024, .122, d);
float narrowing = saturate(Motion.x);
float smile = saturate(Motion.y);
blink = lerp(narrowing + .036*smile, 1., blink);
float3 right = cross(Axis.xyz,Front.xyz);
float damp = saturate(Damp);
float cling = damp * saturate(Clump);
float nape = 1.0-smoothstep(-8.,2.,LocalCm.x);
float3 temple = lerp(LeftTip.xyz,RightTip.xyz,smoothstep(-3.,3.,LocalCm.y));
float3 follow = lerp(temple,Drift.xyz,nape);
""" + volume_code + """// Break up the smooth contour. Each loose lock trails the scalp, then
// drops closer to the neck in rain. Suppress inward motion near the eyes.
float3 rim = normalize(Front.xyz*LocalCm.x + right*LocalCm.y + .001*Axis.xyz);
float phase = dot(LocalCm.xyz, float3(.73,.84,.27));
float curl = (.24+.21*sin(phase)) * (1.-cling);
float freeTip = Strand * Loose;
float3 hair = follow * (.77+freeTip*.31+.092*sin(phase));
hair -= rim * min(0.,dot(hair,rim)) * .83;
hair += rim * (freeTip*curl - cling*(.28+freeTip*.43));
float change = freeTip*clamp(LengthCm,-1.,2.);
hair -= Axis.xyz * ((change + cling*.87) * (1.-.85*nape));
// Relax the inner brow. Keep the lash line attached to the eyelids.
float brow = (1.-Strand)*Loose*(1.-step(.175,Chart.y));
float arch = brow*(1.-smoothstep(1.1,4.85,abs(LocalCm.y)));
float3 browLift = Axis.xyz*((.46-.19*narrowing+.042*smile)*arch+.045*brow) + Front.xyz*(.11*arch);
// Lift the corners of the lips and cheek pads on a voluntary greeting.
// Work in the head's own coordinates, away from the eyeball and jaw hinge.
float skin = 1.-saturate(Strand+Loose+Eye);
float y = abs(LocalCm.y);
float cheek = skin * smoothstep(5.4,8.3,LocalCm.x);
float corner = cheek * smoothstep(.4,2.15,y) * (1.-smoothstep(2.45,4.2,y))
             * (1.-smoothstep(.35,2.,abs(LocalCm.z+2.43)));
float pad = cheek * (1.-smoothstep(.15,2.7,abs(y-3.9)))
          * (1.-smoothstep(.42,2.45,abs(LocalCm.z-.67)));
float3 expression = Axis.xyz * ((.081+.318*smile)*corner + .15*smile*pad);
expression += smile * (right*sign(LocalCm.y)*.16*corner + Front.xyz*(.083*pad-.074*corner));
""" + smile_code + """// Rotate the two eyes independently about their fitted local pivots.
float3 p = LocalCm.xyz - float3(7.84,sign(LocalCm.y)*3.046,4.119);
""" + rotations + """
float3 v = float3(c.y*p.x-s.y*p.z,p.y,s.y*p.x+c.y*p.z);
float3 delta = float3(c.x*v.x-s.x*v.y,s.x*v.x+c.x*v.y,v.z)-p;
float3 rotateEye = delta.x*Front.xyz + delta.y*right + delta.z*Axis.xyz;
""" + sweep_code + """return """ + offset + """expression + browLift + Weight * lerp(-Axis.xyz * (.93*blink), hair, Strand)+Eye*rotateEye;
""", Seconds=(node("Time"), ""), Axis=(node("ObjectOrientation"), ""),
            Chart=(chart, ""), Strand=(colors, "R"), Weight=(colors, "A"), Drift=(drift, ""), Damp=(wet, ""),
            Motion=acting, LeftTip=vector("TempleL"), RightTip=vector("TempleR"), Loose=(colors, "B"),
            Clump=(node("ScalarParameter", parameter_name="RainClumping", default_value=.76), ""),
            LengthCm=(node("ScalarParameter", parameter_name="TipLengthCm", default_value=.45), ""),
            Eye=(colors, "G"), LocalCm=(local, ""),
            Angles=(gaze, ""),
            Front=(node("VectorParameter", parameter_name="Facing", default_value=u.LinearColor(1,0,0,0)), ""), **arc, **lids)
    lib.layout_material_expressions(mat)
    assert not lib.recompile_material(mat)
    return mat


def remove_clear_shell(data):
    """Omit a transparent outer eye layer before generating either mesh LOD.

    Its small alpha island shares the atlas with the iris. Distant mips pull
    opaque texels across its edge, intermittently obscuring the inner globe.
    The inner globe already carries the complete iris and corneal highlight.
    """
    hidden = {i for i, (rgba, (u, v)) in enumerate(zip(data["colors"], data["uv"]))
              if rgba[1] == 1 and u*2048 > 955 and v*2048 > 810}
    assert len(hidden) == 524
    keep = [i for i in range(len(data["vertices"])) if i not in hidden]
    index = {v: i for i, v in enumerate(keep)}
    triangles = []
    for face in data["faces"]:
        if face[0] in hidden:
            assert all(i in hidden for i in face)
        else:
            triangles.append([index[i] for i in face])
    assert len(triangles) == len(data["faces"])-980
    for field in ("vertices", "colors", "normals", "uv"):
        data[field] = [data[field][i] for i in keep]
    data["faces"] = triangles


def author_rowan(u, ash=False, elm=False, wren=False, lark=False, finch=False):
    from EmbodimentTresses import append_ash, append_elm, append_rowan, append_wren

    name = "SM_FinchFace" if finch else "SM_LarkFace" if lark else "SM_WrenFace" if wren else "SM_ElmFace" if elm else "SM_AshFace" if ash else "SM_RowanFace"
    assets = u.EditorAssetLibrary
    if assets.does_asset_exist(ROOT + "/" + name):
        raise RuntimeError("Preserving existing " + name)
    mat = assets.load_asset(ROOT + "/" + LINDEN)
    assert isinstance(mat,u.Material)
    source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Local/Anatomy"
    data = json.loads((source / "PortraitMesh.json").read_text(encoding="ascii"))
    assert len(data["faces"])==19734
    remove_clear_shell(data)
    if lark or finch:
        from EmbodimentLark import append_lark
        append_lark(data)
        if finch:
            from EmbodimentFinch import tailor
            tailor(data)
        assert len(data["vertices"])==27293 and len(data["faces"])==37564
    elif ash or elm or wren:
        (append_wren if wren else append_elm if elm else append_ash)(data)
        assert len(data["vertices"])==22589 and len(data["faces"])==32444
    else:
        append_rowan(data)
        assert len(data["vertices"])==21689 and len(data["faces"])==31644
    mesh = build_face(u,lod_data=data,name=name,mat=mat)
    assert assets.save_loaded_asset(mesh,False)
    u.log("EMBODY_PORTRAIT PASS "+mesh.get_path_name())


def author_finish(u, name):
    assets = u.EditorAssetLibrary
    if assets.does_asset_exist(ROOT + "/" + name):
        raise RuntimeError("Preserving existing " + name)
    assert assets.does_asset_exist(ROOT + "/SM_BriarFace")
    texture = assets.load_asset(ROOT + "/" + TEXTURE)
    assert isinstance(texture, u.Texture2D)
    mat = portrait_material(u, u.AssetToolsHelpers.get_asset_tools(), texture, name)
    assert assets.save_loaded_asset(mat, False)
    u.log("EMBODY_PORTRAIT PASS " + mat.get_path_name())


def author(u, windward=False, briar=False):
    assets = u.EditorAssetLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    material_name = "M_WindwardFace" if windward else MATERIAL
    mesh_name = "SM_WindwardFace" if windward else MESH
    if briar:
        material_name, mesh_name = "M_BriarFace", "SM_BriarFace"
    reuse = windward or briar
    slots = (material_name, mesh_name) if reuse else (TEXTURE, MATERIAL, MESH)
    for name in slots:
        if assets.does_asset_exist(ROOT + "/" + name):
            raise RuntimeError("Preserving existing portrait asset " + name)
    source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / "Local/Anatomy"
    data = json.loads((source / "PortraitMesh.json").read_text(encoding="ascii"))
    assert len(data["faces"]) == 19734
    from EmbodimentTresses import append_briar, append_locks, append_windward
    remove_clear_shell(data)
    cut = append_briar if briar else append_windward if windward else append_locks
    cut(data)
    if reuse:
        texture = assets.load_asset(ROOT + "/" + TEXTURE)
        assert isinstance(texture, u.Texture2D), "Author the original atlas first"
    else:
        texture = import_atlas(u, tools, source)
    mat = portrait_material(u, tools, texture, material_name)
    mesh = build_face(u, lod_data=data, name=mesh_name, mat=mat)
    for asset in ((mat, mesh) if reuse else (texture, mat, mesh)):
        assert assets.save_loaded_asset(asset, False), asset
    u.log("EMBODY_PORTRAIT PASS " + mesh.get_path_name())


def import_atlas(u, tools, source):
    # Explicit TextureFactory keeps only UE's project-relative source metadata.
    task = u.AssetImportTask()
    task.set_editor_property("filename", (source / (TEXTURE + ".png")).as_posix())
    task.set_editor_property("destination_path", ROOT)
    task.set_editor_property("factory", u.TextureFactory())
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", False)
    tools.import_asset_tasks([task])
    texture, = task.get_objects()
    assert isinstance(texture, u.Texture2D) and texture.get_name() == TEXTURE
    texture.set_editor_property("srgb", True)
    return texture


def build_face(u, lod_data, name, mat):
    data = lod_data
    buffers = u.GeometryScriptSimpleMeshBuffers(
        vertices=[u.Vector(*p) for p in data["vertices"]],
        triangles=[u.IntVector(*f) for f in data["faces"]],
        normals=[u.Vector(*n) for n in data["normals"]],
        vertex_colors=[u.LinearColor(*c) for c in data["colors"]],
        uv0=[u.Vector2D(*t) for t in data["uv"]])
    lods = []
    for count in (len(data["faces"]), 9500):
        dynamic = u.DynamicMesh()
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic, buffers)
        if lods:
            u.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(
                dynamic, count, u.GeometryScriptSimplifyMeshOptions())
        u.log(f"EMBODY_PORTRAIT LOD{len(lods)} tris={dynamic.get_triangle_count()}")
        lods.append(dynamic)
    opts = u.GeometryScriptCreateNewStaticMeshAssetOptions(
        enable_collision=False, enable_nanite=False, enable_recompute_tangents=True)
    mesh, status = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh_lods(
        lods, ROOT + "/" + name, opts)
    assert mesh, status
    mesh.set_material(0, mat)
    for direction in ("positive", "negative"):
        mesh.set_editor_property(direction + "_bounds_extension", u.Vector(4, 4, 4))
    sm = u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
    assert sm.get_lod_count(mesh) == 2 and sm.set_lod_screen_sizes(mesh, [1., .051])
    return mesh


if __name__ == "__main__":
    import traceback
    import sys
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import unreal as ue
    options = ue.SystemLibrary.get_command_line().split()
    assert "-unattended" in options and "-AuthorWanderer" in options
    try:
        assert len(set(options) & {"-AuthorLarkFinish", "-AuthorFinch", "-AuthorLark", "-AuthorWren", "-AuthorChestnut", "-AuthorSmile", "-AuthorSable", "-AuthorIris", "-AuthorElm", "-AuthorAsh", "-AuthorRowan", "-AuthorLinden", "-AuthorWillow", "-AuthorHazel", "-AuthorBriarFace", "-AuthorWindwardFace"}) <= 1
        if "-AuthorLarkFinish" in options:
            author_finish(ue,LARK)
        elif "-AuthorChestnut" in options:
            author_finish(ue, CHESTNUT)
        elif "-AuthorSmile" in options:
            author_finish(ue, SMILE)
        elif "-AuthorSable" in options:
            author_finish(ue, SABLE)
        elif "-AuthorIris" in options:
            author_finish(ue, IRIS)
        elif {"-AuthorRowan","-AuthorAsh","-AuthorElm","-AuthorWren","-AuthorLark","-AuthorFinch"}.intersection(options):
            author_rowan(ue,ash="-AuthorAsh" in options,elm="-AuthorElm" in options,wren="-AuthorWren" in options,
                         lark="-AuthorLark" in options,finch="-AuthorFinch" in options)
        elif "-AuthorLinden" in options:
            author_finish(ue, LINDEN)
        elif "-AuthorWillow" in options:
            author_finish(ue, WILLOW)
        elif "-AuthorHazel" in options:
            author_finish(ue, HAZEL)
        else:
            author(ue, windward="-AuthorWindwardFace" in options, briar="-AuthorBriarFace" in options)
    except Exception:
        ue.log_error(traceback.format_exc())
        ue.log("EMBODY_PORTRAIT FAIL")
    finally:
        ue.SystemLibrary.quit_editor()
