"""One-time native authoring. No writes to the mannequin or parent material."""
import traceback
import unreal as u

args = u.SystemLibrary.get_command_line().split()
assert "-unattended" in args and "-AuthorTrailCloth" in args
root = "/Game/UnwrittenLands/Characters"
near = "-AuthorCoastalView" in args
wanderer = "-AuthorWandererBase" in args
name = "M_WandererBase" if wanderer else ("M_CoastalView" if near else "M_CoastalLayers")

# The reference pose stays fixed under animation. No world-space swimming
# of the cuffs, seam stitches, boot caps and hems. Distances are cm.
surface = """
float z = RestCm.z;
float side = abs(RestCm.x);
float front = RestCm.y;
float arms = smoothstep(20., 30., side);
float jacket = max(arms, smoothstep(82.,83.,z));
float boots = 1.-smoothstep(24.,25.,z);
float soles = 1.-smoothstep(2.8,3.2,z);
float gloves = smoothstep(44.,46.,side);
float belt = (1.-smoothstep(2.1,2.4,abs(z-96.))) * (1.-arms);
float collar = smoothstep(137.,142.,z);
float hood = smoothstep(147.,149.,z);
float cap = smoothstep(163.,164.,z + .13*front);
float strap = (1.-smoothstep(1.4,1.9,abs(side-11.+.072*(z-128.)))) *
    smoothstep(98.,102.,z) * (1.-smoothstep(139.,142.,z)) * smoothstep(1.,6.,abs(front));
float cuff = saturate(1. - abs(z-24.)*.32) + arms*saturate(1.-abs(side-44.)*.4);
float edge = max(1.-smoothstep(.1,.45,abs(z-83.6)), 1.-smoothstep(.15,.45,abs(z-27.)));
float sheen = max(max(boots, gloves),max(belt,strap));
float3 cloth = lerp(Twill.rgb, Jacket.rgb, jacket);
cloth = lerp(cloth, Jacket.rgb*.66, smoothstep(122.,124.,z));
cloth = lerp(cloth, Trim.rgb, sheen);
cloth = lerp(cloth, Jacket.rgb*1.6, collar);
cloth = lerp(cloth, Lining.rgb, hood);
cloth = lerp(cloth, Jacket.rgb*.8, cap);
cloth = lerp(cloth, Trim.rgb*.38, soles);
cloth *= 1.-.32*cuff;
float3 p = RestCm.xyz;
float fading = saturate(1.-length(fwidth(p))*.65);
float weave = sin(16.*p.z+2.*p.x)*sin(18.*p.x+1.5*p.y)*fading;
float wear = sin(.83*z+.53*side+sin(1.5*front))*.045 + .055*weave;
float stitches = smoothstep(.0,.45,sin(5.7*(side+front)))*edge*fading;
float tread = smoothstep(.1,.4,sin(front*2.7))*soles;
float damp = lerp(saturate(Moisture),saturate(Immersion),boots);
return saturate(cloth*(1.+wear-.38*damp-.25*tread)+stitches*float3(.12,.085,.05));
"""


if wanderer:
    surface = surface.replace("smoothstep(44.,46.,side)", "smoothstep(33.,35.,side)")


def create():
    lib = u.MaterialEditingLibrary
    assets = u.EditorAssetLibrary
    assert not assets.does_asset_exist(root + "/" + name), "Existing material preserved"
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, root, u.Material, u.MaterialFactoryNew())
    lib.set_base_material_usage(mat, u.MaterialUsage.MATUSAGE_SKELETAL_MESH, True)

    def node(kind, **properties):
        value = lib.create_material_expression(mat, getattr(u, "MaterialExpression"+kind))
        for prop, setting in properties.items():
            value.set_editor_property(prop, setting)
        return value

    def tint(key, rgb):
        return node("VectorParameter", parameter_name=key, default_value=u.LinearColor(*rgb, 1))

    def output(prop, label, code, **pins):
        shader = node("Custom", description=label, code=code)
        for pin, source in pins.items():
            lib.add_custom_input(shader, pin)
            assert lib.connect_material_expressions(source, "", shader, pin)
        assert lib.connect_material_property(shader, "", prop)

    position = node("VertexInterpolator")
    assert lib.connect_material_expressions(node("PreSkinnedPosition"), "", position, "")
    rain = node("ScalarParameter", parameter_name="FabricWetness", default_value=0.)
    water = node("ScalarParameter", parameter_name="BootWetness", default_value=0.)
    output(u.MaterialProperty.MP_BASE_COLOR, "Coastal layers", surface,
           RestCm=position, Jacket=tint("StormBlue", (.067, .126, .152)),
           Twill=tint("Charcoal", (.06, .055, .046)), Trim=tint("Chestnut", (.144, .054, .023)),
           Lining=tint("Lining", (.163, .138, .106)), Moisture=rain, Immersion=water)
    output(u.MaterialProperty.MP_ROUGHNESS, "Damp cloth and leather",
           "return lerp(.59-.3*Immersion,.83-.32*Moisture,smoothstep(24.,25.,RestCm.z));",
           RestCm=position, Moisture=rain, Immersion=water)
    if wanderer:
        mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)

        def switch(key):
            return node("ScalarParameter", parameter_name=key, default_value=0.)

        # Hide only covered regions. The hand cut follows the sloping cuff,
        # not a horizontal band through the bent forearm. Keep the leather
        # gloves on the original skeleton, including the articulated fingers.
        output(u.MaterialProperty.MP_OPACITY_MASK, "Coverage and eye clearance", """
float z = RestCm.z, x = abs(RestCm.x);
float wrist = .5*(x-45.47)+.618*(RestCm.y-14.37)-.605*(z-105.44);
float hand = step(35.,x)*step(-4.,wrist);
float top = max(hand,step(148.,z));
float layer = lerp(1.,max(top,1.-step(34.,z)),Coat);
layer *= lerp(1.,step(35.,z),Boots);
layer *= lerp(1.,1.-step(153.,z),Face);
return layer * lerp(1.,step(15.,distance(Eye,Point))*(1.-step(143.,z)),NearView);
""", Eye=node("CameraPositionWS"), Point=node("WorldPosition"), RestCm=position,
               Coat=switch("TunicOn"), Boots=switch("BootsOn"), Face=switch("HeadOn"), NearView=switch("NearView"))
    elif near:
        mat.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
        # Remove the neck and face in the reference pose. A second guard
        # handles sleeves and the upper chest as a stride passes the eye.
        output(u.MaterialProperty.MP_OPACITY_MASK, "Near eye clearance",
               "return step(15.,distance(Eye,Point)) * (1.-step(143.,RestCm.z));",
               Eye=node("CameraPositionWS"), Point=node("WorldPosition"), RestCm=position)
    lib.layout_material_expressions(mat)
    assert not lib.recompile_material(mat)
    assert assets.save_loaded_asset(mat, False)
    u.log("EMBODY_LAYERS PASS "+name)


if __name__ == "__main__":
    try:
        create()
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("EMBODY_LAYERS FAIL")
    finally:
        u.SystemLibrary.quit_editor()
