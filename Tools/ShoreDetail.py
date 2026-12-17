"""Scour through existing foam behind each stride and split the inside rim."""
import unreal as ue
from CoastMaterials import MEL, ROOT
from Spindrift import assets, tools, finish


def transform(code):
    # Bright surf used to saturate before any contact could appear.
    edits=(
        ("float disturbance = 0.;","float disturbance = 0., scour = 0.;"),
        ("float bubbles = saturate", """
            float channel=strength*saturate(1.5*churn+.82*sideWash+.73*shell.x+.38*shell.y);
            scour=max(scour,channel);
            float bubbles = saturate"""),
        ("foam=saturate(foam+disturbance*WakeGain);","""
float waterGap=saturate(1.83*scour*WakeGain);
float fringe=smoothstep(.26,.71,disturbance+.14*patches.z)*saturate(.5+.54*(patches.y-patches.x));
foam=saturate(foam*(1.-waterGap)+WakeGain*fringe);
"""),
        ("float3 sea = lerp(DeepWater.rgb, Shallows.rgb, shallows);",
         "float3 sea = lerp(DeepWater.rgb, Shallows.rgb, shallows)*(1.-.36*waterGap);"),
        ("float2 energy = life*visible*power*rainFall;","float2 energy = life*visible*power*sqrt(rainFall);"),
        ("foam = saturate(foam+.21*dot(energy,bowl));","""
        float2 rim=1.-smoothstep(.007,.029,abs(wave));
        float2 trough=1.-smoothstep(.01,.041,abs(wave+.038));
        float rainLip=dot(energy,rim*.165+bowl*.41);
        sea*=1.-min(.42,.41*dot(energy,trough));
        foam=saturate(foam+rainLip);
"""))
    for old,new in edits:
        if code.count(old)!=1:
            raise ValueError("Review shoreline near "+old)
        code=code.replace(old,new)
    return code


def create_shore_detail():
    if assets.does_asset_exist(ROOT+"/MI_ShoreDetail"):
        return assets.load_asset(ROOT+"/MI_ShoreDetail")
    source=assets.load_asset(ROOT+"/M_StormWake")
    prop=ue.MaterialProperty.MP_BASE_COLOR
    old=MEL.get_material_property_input_node(source,prop)
    code=transform(old.get_editor_property("code"))
    master=tools.duplicate_asset("M_ShoreDetail",ROOT,source)
    assert master and master!=source
    surface=MEL.get_material_property_input_node(master,prop)
    assert surface and surface!=old
    surface.set_editor_property("code",code)
    finish(master)
    original=assets.load_asset(ROOT+"/MI_StormWake")
    inst=tools.duplicate_asset("MI_ShoreDetail",ROOT,original)
    assert inst and inst!=original
    MEL.set_material_instance_parent(inst,master)
    MEL.update_material_instance(inst)
    assert assets.save_loaded_asset(inst,False)
    return inst
