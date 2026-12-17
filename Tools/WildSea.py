"""Derive a new material in the Unreal Editor without editing the source."""
import unreal as u
from CoastMaterials import MEL, ROOT
from Spindrift import assets, tools, finish
from WindField import FIELD


def transform(code):
    code=code.replace("\r\n","\n")
    # Keep the displacement waves and their analytical slopes intact. Local
    # variation belongs to the wind chop, foam and fine surface detail.
    start=code.index("float gust =")
    end=code.index("float force =",start)
    assert "sin(0.42" in code[start:end]
    code=code[:start]+"""
float gust, wfShear, wfShiver;
{
    float2 centre=PositionCm.xy;
    float2 side=across;
    float seconds=t-.35;
""" + FIELD + """
    float wfStrength=saturate(GustGain)*smoothstep(0.,3.,speed);
    gust=wfStrength*front;
    wfShear=wfStrength*eddy;
    wfShiver=wfStrength*ripple;
}
float2 wfWarp=float2(.47*wfShear+.16*wfShiver,.42*wfShiver-.29*wfShear);
""" + code[end:]
    edits=(
        ("force *= 1.0 + gale*.53;",
         "force *= (1.0+gale*.53)*clamp(.67+.48*gust+.17*wfShear+.14*wfShiver,.36,1.18);"),
        ("float2 wet = uv + drift*","float2 wet = uv + wfWarp*.39 + drift*"),
        ("float2 wetUV = uv + 0.24*drift;", "float2 wetUV = uv + 0.24*drift + wfWarp;"),
        ("float4 visibleBand =", """
// Disturb long straight wave trains locally. Cross seas do not share
// a uniform strength or a single wavefront across the whole bay.
windPhase += float4(wfShiver, wfShear, -wfShiver, -wfShear)*float4(.63,.89,1.19,1.68);
float4 wfPacket = clamp(1.+float4(wfShear,-wfShiver,wfShiver,-wfShear)*.76,.24,1.48);
float4 visibleBand ="""),
        ("cos(windPhase)*visibleBand","cos(windPhase)*wfPacket*visibleBand"),
        ("float strand = sin(uv.y*3.2 + .66*sin(uv.x*.79-t*2.4) + patches.y*3.0);",
         "float strand = .54*patches.x+.27*patches.y+.19*patches.z+.15*wfShiver+.13*wfShear;"),
        ("smoothstep(.11,.86,strand)", "smoothstep(.34,.66,strand)"),
        ("offshoreFoam += gale*crestFace*torn", """
float wfBreak = smoothstep(.25,.82,.04+.56*gust+.29*wfShear+.21*wfShiver+.34*field);
offshoreFoam *= lerp(1.,.27+wfBreak,gale);
offshoreFoam += gale*crestFace*torn*(.11+1.20*wfBreak)"""),
    )
    for token,replacement in edits:
        if code.count(token)!=1:
            raise RuntimeError("Check water edits near "+token)
        code=code.replace(token,replacement)
    return code


def create_wild_sea():
    name="M_WildSea"
    if not assets.does_asset_exist(ROOT+"/"+name):
        original=assets.load_asset(ROOT+"/M_BreakingSea")
        prop=u.MaterialProperty.MP_BASE_COLOR
        old=MEL.get_material_property_input_node(original,prop)
        code=transform(old.get_editor_property("code"))
        master=tools.duplicate_asset(name,ROOT,original)
        assert master and master!=original
        node=MEL.get_material_property_input_node(master,prop)
        assert node and node!=old
        node.set_editor_property("code",code)
        finish(master)
    master=assets.load_asset(ROOT+"/"+name)
    name="MI_WildSea"
    if not assets.does_asset_exist(ROOT+"/"+name):
        old=assets.load_asset(ROOT+"/MI_BreakingSea")
        inst=tools.duplicate_asset(name,ROOT,old)
        assert inst and inst!=old
        MEL.set_material_instance_parent(inst,master)
        MEL.update_material_instance(inst)
        assert assets.save_loaded_asset(inst,False)
    return assets.load_asset(ROOT+"/"+name)
