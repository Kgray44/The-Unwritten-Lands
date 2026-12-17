"""Derive the creek and ocean outlet materials, preserving their controls."""
from pathlib import Path
from Swash import motion
from Estuary import displacement


def water_code(block,result):
    source=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/CoastPlume.h"
    code=source.read_text().split("// "+block+"_BEGIN",1)[1].split("// "+block+"_END",1)[0]
    return (code.replace("const double ","float ").replace("std::","")
            .replace("distance","riverDistance").replace("Ramp(","smoothstep(")
            .replace("Mix(","lerp(").replace("return ",result+" = "))


def plume():
    return """
float X=RiverMouth.r, Y=RiverMouth.g, U=RiverJet.r, V=RiverJet.g, Rate=RiverJet.b;
float jet;
"""+water_code("JET","jet")


def surface(source,creek):
    if creek and source!=displacement():
        raise ValueError("Review the current creek offset graph")
    original=motion()
    if source.count(original)!=1:
        raise ValueError("Review the current tidal wave graph")
    wave=original.rstrip()
    assert wave.endswith("}")
    wave=wave[:-1]+"""
    [branch] if (RiverJet.b>0.) {
        float wave=swashZ;
"""+plume()+water_code("CREST","swashZ")+"""
    }
}
"""
    code=source.replace(original,wave)
    if creek:
        final="return float3(0.,0.,100.*shift);"
        assert code.count(final)==1
        code=code.replace(final,"""
[branch] if (RiverJet.b>0.) {
    float wave=swashZ;
"""+water_code("TIDAL","shift")+"}\n"+final)
    return code


def foam(source, porous=True):
    marker="float foam = saturate(FoamStrength*"
    assert source.count(marker)==1
    code=source.replace(marker,"""
// The outgoing thread cuts a dark lane through the breaker. Two
// broken foam streaks ride the mixing edges on their way offshore.
[branch] if (RiverJet.b>0. && BeachUV.x>-.9 && BeachUV.x<3.9) {
    float x=p.x,y=p.y;
"""+plume()+"""
    float seam=4.*jet*(1.-jet);
    // Share the moving, warped breaker field. Avoid a separate train of
    // regularly spaced chevrons as the jet widens out into deeper water.
    float fringeLace=saturate(.62*froth+.45*torn+.31*islands-.12);
    float mixing=seam*fringeLace*smoothstep(.14,.78,strand+.21*wfShiver)
        *(1.-smoothstep(.35,1.55,depthM));
    shoreFoam=shoreFoam*(1.-.66*jet)+mixing*(.28+.43*saturate(SwellGain));
}
"""+marker)
    if not porous:
        return code
    # Keep the master graph's existing wave displacement and distant surf.
    # Use the fast and slow moving ripple bands to open small gaps in the
    # white interiors before saturation. No new samples or additional clock.
    tail="}\n"+marker
    assert code.count(tail)==1
    return code.replace(tail,"""
    float shearMask=smoothstep(.0,.34,jet)*closeDetail;
    float streakField=patches.z-.53*patches.y+.21*patches.x+.52*whiteEdge;
    float gaps=1.-smoothstep(.12,.54,streakField+.07*wfShiver);
    float jetWhite=smoothstep(.23,.77,FoamStrength*shoreFoam);
    shoreFoam*=1.-.73*shearMask*jetWhite*gaps;
"""+tail)


LACE_BREAK=.72


def broken_lace(source):
    """Advect short streaks through shallow foam before footsteps and rain."""
    marker="float foam = saturate(FoamStrength*(shoreFoam + offshoreFoam));"
    if source.count(marker)!=1 or "float footprintJet=" in source:
        raise ValueError("Review the coastal foam bands")
    return source.replace(marker,marker+"""
// Short streaks in the outflow run across the incoming wind ripples.
// Use an unwarped footprint for filtering before the local branch.
float2 estuaryOffset=p.xy-RiverMouth.rg;
float nearby=1.-smoothstep(36.,196.,dot(estuaryOffset,estuaryOffset));
float footprintJet=max(fwidth(p.x),fwidth(p.y));
float breakup=saturate(OutletLaceBreak)*nearby*saturate(gale)
    *(1.-smoothstep(.35,1.45,depthM))*(1.-smoothstep(.012,.058,footprintJet));
[branch] if (RiverJet.b>.00001 && breakup>.001 && foam>.001) {
    float2 run=RiverJet.rg;
    float2 crossRun=float2(-run.y,run.x);
    float2 warped=estuaryOffset+.085*wfWarp+.115*drift+.061*(patches.xy-.5);
    float2 cellJet=float2(dot(warped,run)-t*.48,dot(warped,crossRun))*float2(8.5,25.);
    float2 gridJet=floor(cellJet);
    float2 blendJet=frac(cellJet);
    blendJet=blendJet*blendJet*(3.-2.*blendJet);
    uint4 grain=asuint((int4)(gridJet.x+float4(0.,1.,0.,1.)))*0x8da6b343u
               ^asuint((int4)(gridJet.y+float4(0.,0.,1.,1.)))*0xd8163841u;
    grain=(grain^(grain>>16u))*0x7feb352du;
    grain^=grain>>15u;
    float4 grain4=float4(grain>>8u)*(1./16777216.);
    float2 grain2=lerp(grain4.xz,grain4.yw,blendJet.x);
    float fibres=lerp(grain2.x,grain2.y,blendJet.y)-.5;
    float fleck=fibres+.47*(patches.z-patches.x)+.12*wfShiver;
    float bubbles=smoothstep(.12,.78,foam+.84*fleck);
    float gaps=smoothstep(.12,.43,-fleck);
    foam=lerp(foam,bubbles*(1.-.87*gaps),breakup*smoothstep(.016,.22,foam));
}""")


FOAM_JOIN=.94


def contact_foam(source):
    """Soften only the moving lip above the exposed river, before wake/rain."""
    marker="    foam=lerp(foam,bubbles*(1.-.87*gaps),breakup*smoothstep(.016,.22,foam));\n}"
    if source.count(marker)!=1 or "float overRiver=" in source:
        raise ValueError("Review the displaced outlet and lace")
    return source.replace(marker,marker+"""
// BeachUV.y is zero outside the channel. Inside, measure the actual
// interpolated wave against the uncovered stream, including runoff.
[branch] if (RiverJet.b>.00001 && BeachUV.y>1. && foam>.001) {
    float overRiver=.01*(DisplacedCm.z-PositionCm.z)-(BeachUV.y-2.+.03*saturate(RiverMouth.b));
    float softEdge=smoothstep(-.012,.11+.045*(patches.y-patches.z),overRiver);
    foam*=lerp(1.,softEdge,saturate(OutletFoamJoin));
}""")


BLEND_DEFAULTS={"OutletGradeBlend":.93,"OutletGlossBlend":.9}


def runoff(source):
    marker="float2 flow = (VertexData.rg-.5)*4.*(1.+.2*Runoff);"
    if source.count(marker)!=1:
        raise ValueError("Review the signed current inputs")
    return source.replace(marker,"""// Match CoastRunoff.h after interpolation. Unfitted channels have UV1=0.
float2 area = AreaUV.xy;
float wetScale=(1.+.2*Runoff)*(1.+.125*Runoff*area.y)/(1.+Runoff*area.x);
float2 flow = (VertexData.rg-.5)*4.*wetScale;""")


def creek_light(source):
    # ChannelUV.x stores depth relative to the original sea level, in
    # metres. Preserve the material on earlier islands without an outflow.
    normal="SurfaceNormal = normalize(float3(normal.xy-slope,max(normal.z,.25)));"
    rough="SurfaceRough = saturate(.115+.053*swift+.34*foam+.061*rain-.093*sparkle);"
    if source.count(normal)!=1 or source.count(rough)!=1:
        raise ValueError("Review the creek normal and roughness inputs")
    return runoff(source).replace(normal,"""
// The ocean shades shallow swash from its ripple field. Ease out the
// riverbed grade in the reflection while retaining all local ripples.
float tidalMix=step(.00001,RiverJet.b)*smoothstep(-.60,-.04,ChannelUV.x);
normal.xy*=1.-saturate(OutletGradeBlend)*tidalMix;
"""+normal).replace(rough,"""
float coastalRough=.104+.065*saturate(length(wind)/18.);
float baseRough=lerp(.115+.053*swift,coastalRough,tidalMix*saturate(OutletGlossBlend));
SurfaceRough=saturate(baseRough+.34*foam+.061*rain-.093*sparkle);""")


RING_JOIN=.86


def ring_clearance(source):
    """Pass the current vertex's separation from the shared wave to the pixel shader."""
    start="float rise=.03*Runoff*saturate(VertexData.b);"
    end="return float3(0.,0.,100.*shift);"
    if source.count(start)!=1 or source.count(end)!=1 or "RingClearance" in source:
        raise ValueError("Review inlet displacement")
    return source.replace(start,"RingClearance=1.;\n"+start).replace(end,"""
    if (RiverJet.b>.00001)
        RingClearance=lerp(1.,z+shift-swashZ,smoothstep(-.69,-.44,d));
"""+end)


def ring_fade(source):
    marker="[branch] if (drops>.001)"
    if source.count(marker)!=1 or "OutletRingFade" in source:
        raise ValueError("Review the creek rain layers")
    return source.replace(marker,"""// Retain the storm exposure and wading disturbance at the join.
// The incoming crest submerges the near side of each small rain ring.
// The width follows the local change in separation over about one
// ring radius. Keep a shallow gradient from erasing a broad strip.
float ringLip=clamp(.18*fwidth(RingClearance)/max(.001,footprint),.012,.088);
drops*=lerp(1.,smoothstep(-.003,ringLip,RingClearance),saturate(OutletRingFade));
"""+marker)


def river_motion(source):
    """Keep rain independent from rolling water and the wake of a planted boot."""
    marker="float2 area = AreaUV.xy;"
    wave="float frontR = radius-.09-1.35*age;"
    if source.count(marker)!=1 or source.count(wave)!=1 or "float rockHit=" in source:
        raise ValueError("Review fitted-flow and wake inputs")
    code=source.replace(marker,marker+"""
float rockHit=saturate(area.y-1.);
area.y=saturate(area.y);""")
    marker="float rain = saturate(RainIntensity);"
    if code.count(marker)!=1:
        raise ValueError("Review creek rain block")
    code=code.replace(marker,"""
// Incident pressure peaks on the upstream face. Two moving folds
// turn through the still pocket, even where the net current is zero.
float boil=rockHit*closeDetail*smoothstep(.01,.32,water);
[branch] if (boil>.001)
{
    float2 loop=sin(float2(23.*p.x-13.*p.y+4.1*t,27.*p.y+16.*p.x-5.6*t)
                    +2.7*float2(traces,flecks));
    slope+=boil*Relief*(loop.yx*.22+float2(-loop.y,loop.x)*.16);
    foam+=boil*WhiteWater*smoothstep(-.38,.84,loop.x*loop.y+.37*traces+.15);
}
"""+marker)
    return code.replace(wave,"""// Separate the outward bow and a slower return crest.
            float3 stepDelta=rings[r]-rings[(r+3)&3];
            float span=sqrt(dot(stepDelta.xy,stepDelta.xy)+.0001);
            float stride=stepDelta.z>.15 && stepDelta.z<.86 && span<min(1.85,8.4*stepDelta.z+.1)
                ? smoothstep(.14,.55,span)*(1.-smoothstep(.24,.49,age)) : 0.;
            float2 heading=stepDelta.xy/span;
            float aft=-dot(off,heading);
            float beam=dot(off,float2(-heading.y,heading.x));
            float broken=sin(18.*beam+7.*aft+3.7*age+rings[r].z)+.42*(traces-flecks);
            float wing=abs(beam+.028*broken)-(.088+.37*aft+.19*age);
            float swept=stride*smoothstep(-.09,.13,aft)*(1.-smoothstep(.23,.79,aft))
                       *exp2(-117.*wing*wing)*closeDetail;
            float frontR=radius-.082-1.35*age+.024*broken+.043*stride*aft;
            float second=radius-.039-.86*age-.034*broken;
            float echo=exp2(-107.*second*second)*smoothstep(.05,.19,age)*(1.-smoothstep(.38,.91,age));
            slope+=off/radius*(.134*echo*sin(46.*second)*closeDetail+.21*swept);
            disturbance+=smoothstep(.025,.25,water)*(.56*swept+.13*echo*closeDetail)*(.7+.29*broken);""")


def connect_rings(mat,offset,colour):
    import unreal as u
    from CoastMaterials import MEL
    interp=MEL.create_material_expression(mat,u.MaterialExpressionVertexInterpolator,-1150,2600)
    MEL.add_custom_output(offset,"RingClearance",u.CustomMaterialOutputType.CMOT_FLOAT1)
    assert MEL.connect_material_expressions(offset,"RingClearance",interp,"VS")
    MEL.add_custom_input(colour,"RingClearance")
    assert MEL.connect_material_expressions(interp,"",colour,"RingClearance")
    knob=MEL.create_material_expression(mat,u.MaterialExpressionScalarParameter,-1150,2780)
    knob.set_editor_property("parameter_name","OutletRingFade")
    knob.set_editor_property("group","Estuary")
    knob.set_editor_property("default_value",RING_JOIN)
    MEL.add_custom_input(colour,"OutletRingFade")
    assert MEL.connect_material_expressions(knob,"",colour,"OutletRingFade")


def connect_area(mat,colour):
    import unreal as u
    from CoastMaterials import MEL
    uv=MEL.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-1400,2420)
    uv.set_editor_property("coordinate_index",1)
    MEL.add_custom_input(colour,"AreaUV")
    assert MEL.connect_material_expressions(uv,"",colour,"AreaUV")


def connect_blend(mat,colour,jet):
    import unreal as u
    from CoastMaterials import MEL
    for i,(key,value) in enumerate(BLEND_DEFAULTS.items()):
        knob=MEL.create_material_expression(mat,u.MaterialExpressionScalarParameter,-1400,2060+180*i)
        knob.set_editor_property("parameter_name",key)
        knob.set_editor_property("group","Estuary")
        knob.set_editor_property("default_value",value)
        MEL.add_custom_input(colour,key)
        assert MEL.connect_material_expressions(knob,"",colour,key)
    MEL.add_custom_input(colour,"RiverJet")
    assert MEL.connect_material_expressions(jet,"",colour,"RiverJet")
    connect_area(mat,colour)


def create():
    import unreal as u
    from CoastMaterials import MEL,ROOT
    from Spindrift import assets,tools,finish
    prop=u.MaterialProperty
    offset=prop.MP_WORLD_POSITION_OFFSET
    color=prop.MP_BASE_COLOR
    node=MEL.get_material_property_input_node
    def derive(name,old,creek):
        src=assets.load_asset(ROOT+"/"+old)
        graphs={}
        for pin in (offset,color):
            raw=node(src,pin).get_editor_property("code").replace("\r","")
            if pin==offset:
                code=surface(raw,creek)
                graphs[pin]=ring_clearance(code) if creek else code
            else:
                graphs[pin]=river_motion(ring_fade(creek_light(raw))) if creek else contact_foam(broken_lace(foam(raw)))
        if assets.does_asset_exist(ROOT+"/"+name):
            mat=assets.load_asset(ROOT+"/"+name)
            for pin,expected in graphs.items():
                assert node(mat,pin).get_editor_property("code").replace("\r","")==expected
            return mat
        mat=tools.duplicate_asset(name,ROOT,src)
        assert mat and mat!=src
        for index,key in enumerate(("RiverMouth","RiverJet")):
            value=MEL.create_material_expression(mat,u.MaterialExpressionVectorParameter,-1400,1600+index*210)
            value.set_editor_property("parameter_name",key)
            value.set_editor_property("group","Estuary")
            value.set_editor_property("default_value",u.LinearColor(0.,0.,0.,0.))
            for pin in ([offset] if creek else graphs):
                custom=node(mat,pin)
                assert custom!=node(src,pin)
                MEL.add_custom_input(custom,key)
                assert MEL.connect_material_expressions(value,"",custom,key)
            if creek and key=="RiverJet":
                connect_blend(mat,node(mat,color),value)
                connect_rings(mat,node(mat,offset),node(mat,color))
        if not creek:
            for i,(key,value) in enumerate((("OutletLaceBreak",LACE_BREAK),("OutletFoamJoin",FOAM_JOIN))):
                knob=MEL.create_material_expression(mat,u.MaterialExpressionScalarParameter,-1400,2180+i*180)
                knob.set_editor_property("parameter_name",key)
                knob.set_editor_property("group","Estuary")
                knob.set_editor_property("default_value",value)
                MEL.add_custom_input(node(mat,color),key)
                assert MEL.connect_material_expressions(knob,"",node(mat,color),key)
        for pin,code in graphs.items():
            node(mat,pin).set_editor_property("code",code)
        return finish(mat)
    river=derive("M_RiverOutlet","M_CreekFacets",True)
    ocean=derive("M_RiverSurf","M_Lace",False)
    name="MI_RiverSurf"
    if assets.does_asset_exist(ROOT+"/"+name):
        instance=assets.load_asset(ROOT+"/"+name)
        assert instance.get_editor_property("parent")==ocean
    else:
        instance=tools.duplicate_asset(name,ROOT,assets.load_asset(ROOT+"/MI_Lace"))
        MEL.set_material_instance_parent(instance,ocean)
        MEL.update_material_instance(instance)
        assert assets.save_loaded_asset(instance,False)
    return river,instance
