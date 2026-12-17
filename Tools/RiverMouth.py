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
        for pin in ([offset] if creek else [offset,color]):
            raw=node(src,pin).get_editor_property("code").replace("\r","")
            graphs[pin]=surface(raw,creek) if pin==offset else foam(raw)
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
            for pin in graphs:
                custom=node(mat,pin)
                assert custom!=node(src,pin)
                MEL.add_custom_input(custom,key)
                assert MEL.connect_material_expressions(value,"",custom,key)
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
