"""Author an editable, double-sided fulled wool material in an empty slot."""
import traceback
import unreal as u

folder = "/Game/UnwrittenLands/Characters"
name = "M_SaltWool"


def reflection(mat):
    """Separate the broad dry nap from scattered wet highlights."""
    lib = u.MaterialEditingLibrary
    prop = u.MaterialProperty.MP_SPECULAR
    if lib.get_material_property_input_node(mat,prop):
        raise RuntimeError("Preserve existing specular input")
    def node(kind,x,y,**values):
        expr = lib.create_material_expression(mat,getattr(u,"MaterialExpression"+kind),x,y)
        for key,value in values.items():
            expr.set_editor_property(key,value)
        return expr
    # Underlayers hold water longer between fibres. Keep the brass response
    # and the geometry unchanged. Fade the narrow bands at follow distance.
    value = node("Custom",-380,1050,description="Wet glints between wool fibres",code="""
float2 cm=Cut.xy*float2(78.,112.);
float wet=saturate(Cloth.r);
float resolved=1.-smoothstep(.27,.81,length(fwidth(cm)));
float stroke=sin(5.3*cm.x+.41*cm.y+.74*sin(2.38*cm.y));
float glint=resolved*smoothstep(.58,.98,stroke);
float nap=lerp(DryNap,SoakedNap,wet)+.08*wet*glint;
return lerp(saturate(nap),.5,Cloth.b);
""")
    for pin,source in (("Cloth",node("VertexColor",-760,960)),
                       ("Cut",node("TextureCoordinate",-760,1160)),
                       ("DryNap",node("ScalarParameter",-760,1260,parameter_name="DryNap",default_value=.14)),
                       ("SoakedNap",node("ScalarParameter",-760,1380,parameter_name="SoakedNap",default_value=.23))):
        lib.add_custom_input(value,pin)
        assert lib.connect_material_expressions(source,"",value,pin)
    assert lib.connect_material_property(value,"",prop)
    assert lib.get_material_property_input_node(mat,prop)==value


def tune_nap():
    """One-time upgrade on the original tracked wool material only."""
    from pathlib import Path
    from hashlib import sha256
    path = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    path /= folder.removeprefix("/Game/")+"/"+name+".uasset"
    def original():
        if sha256(path.read_bytes()).hexdigest()!="a5563605b4479d62ca834c805f115d600cd75b713f1484c4e6afc1d3564e58e6":
            raise ValueError("Preserving edited or upgraded wool")
    original()
    mat = u.EditorAssetLibrary.load_asset(folder+"/"+name)
    reflection(mat)
    u.MaterialEditingLibrary.recompile_material(mat)
    original()
    if not u.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError("Wool save failed")
    u.log("EMBODY_WOOL PASS nap "+sha256(path.read_bytes()).hexdigest())


def author():
    assets = u.EditorAssetLibrary
    lib = u.MaterialEditingLibrary
    assert not assets.does_asset_exist(folder + "/" + name), "Existing wool preserved"
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)

    def node(kind, **props):
        expr = lib.create_material_expression(mat, getattr(u, "MaterialExpression"+kind))
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def dye(label, rgb):
        return node("VectorParameter", parameter_name=label, default_value=u.LinearColor(*rgb, 1))

    def connect(label, target, code, **extra):
        expr = node("Custom", description=label, code=code)
        for pin, source in dict(Cloth=colors, Cut=uv, **extra).items():
            lib.add_custom_input(expr, pin)
            assert lib.connect_material_expressions(source, "", expr, pin)
        assert lib.connect_material_property(expr, "", target)

    colors = node("VertexColor")
    uv = node("TextureCoordinate")
    # Per-particle saturation, ambient folds and hardware in R/G/B. Derivative
    # filters suppress moire when the camera moves into the normal follow view.
    connect("Fuller's wool, bound edges and lozenge braid", u.MaterialProperty.MP_BASE_COLOR, """
float2 q=Cut.xy;
float2 cm=q*float2(78.,112.);
float wet=saturate(Cloth.r);
float f=saturate(1.-length(fwidth(cm))*.8);
float2 bands=abs(frac(cm*float2(.173,.014))-.5);
float twill=sin((cm.y+bands.x*5.78)*27.)*sin(cm.x*24.)*saturate(1.-length(fwidth(cm))*6.);
float broken=sin(1.68*cm.x+sin(cm.y*.34))+cos(2.76*cm.y+.91*cm.x)+sin(7.5*cm.y+sin(12.*cm.x));
float2 edge=float2(min(q.x,1.-q.x)*78.,(1.-q.y)*112.);
float hem=min(edge.x,edge.y);
float piping=saturate(1.-abs(hem-1.35)*3.)+.75*saturate(1.-abs(hem-5.5)*3.);
float along=edge.x<edge.y ? cm.y : cm.x;
float diamond=abs(frac(along/5.6)-.5)*3.+abs(hem-3.45);
float braid=1.-smoothstep(.17,.51,abs(diamond-1.34));
float stitch=(1.-smoothstep(.1,.38,abs(hem-.52)))*smoothstep(.13,.29,frac(along*1.12));
float wear=.045*sin(cm.y*.32+.2*sin(cm.x))+.024*broken*f+.09*twill+.12*pow(q.y,5.);
float3 dye=lerp(Lining.rgb,Wool.rgb,step(0.,Side));
dye*=lerp(.58,1.,smoothstep(.7,6.,hem));
dye=lerp(dye,Braid.rgb,saturate(.78*piping+.65*braid+.75*stitch*f));
dye*=Cloth.g*(1.+wear)*(1.-.51*wet);
float3 brass=Metal.rgb*Cloth.g*(1.+.072*broken);
return saturate(lerp(dye,brass,Cloth.b));
""", Wool=dye("Juniper", (.038, .092, .087)), Lining=dye("Lining", (.063, .044, .034)),
            Braid=dye("Old flax", (.338, .204, .087)), Metal=dye("Patinated brass", (.54, .268, .084)),
            Side=node("TwoSidedSign"))
    connect("Wool nap and rain", u.MaterialProperty.MP_ROUGHNESS,
            "return lerp(.92-.38*Cloth.r,.38,Cloth.b);")
    connect("Cast pin", u.MaterialProperty.MP_METALLIC, "return .78*Cloth.b;")
    reflection(mat)
    lib.layout_material_expressions(mat)
    assert not lib.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    u.log("EMBODY_WOOL PASS")


if __name__ == "__main__":
    try:
        assert all(flag in u.SystemLibrary.get_command_line().split() for flag in ("-unattended", "-AuthorSaltWool"))
        if "-FitWetNap" in u.SystemLibrary.get_command_line().split():
            tune_nap()
        else:
            author()
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("EMBODY_WOOL FAIL")
    finally:
        u.SystemLibrary.quit_editor()
