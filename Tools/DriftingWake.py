"""Trial creek-only footfalls. Keep the tidal displacement and rain intact."""
from Estuary import displacement, shade
from RillMaterial import surface_code

WAKE = """
// The disturbance travels with the signed current, including backflow.
// Cap transport in steep runs. Keep the wave pulse even between foam patches.
float3 rings[4] = {WakeA.rgb, WakeB.rgb, WakeC.rgb, WakeD.rgb};
float disturbance = 0.;
[unroll] for (int r=0; r<4; ++r)
{
    float age = t-rings[r].z;
    [branch] if (age>=0. && age<1.2)
    {
        float2 off = p-rings[r].xy-flow*(.56*age/(1.+.65*speed));
        float d2 = dot(off,off);
        if (d2<4.)
        {
            float radius = sqrt(d2+.0001);
            float frontR = radius-.09-1.35*age;
            float envelope = exp2(-42.*frontR*frontR)*(1.-smoothstep(.08,1.2,age));
            slope += off/radius*(.23*sin(32.*frontR)*envelope*closeDetail);
            float crest = smoothstep(.015,.36,traces+.76*flecks);
            float shade = saturate(.46+.34*crest+.22*dot(dir,off/radius));
            float tail = frontR+.16;
            float ridge = .84*exp2(-246.*frontR*frontR)+.29*exp2(-315.*tail*tail);
            float lace = shade*ridge*smoothstep(.025,.25,water);
            disturbance += (1.-smoothstep(.08,1.2,age))*closeDetail*(.35+.5*froth)*lace;
        }
    }
}
foam = saturate(foam+disturbance*WakeGain);
"""


def candidate(source, rings):
    source=source.replace("\r","")
    if source!=shade(surface_code(rings)) or source.count(rings)!=1:
        raise ValueError("Reconcile authored estuary changes before deriving wake trial")
    return source.replace(rings,WAKE)


def create():
    import unreal as u
    from CoastMaterials import ROOT, MEL
    from Spindrift import assets, tools, finish
    from Wash import RINGS
    colour=u.MaterialProperty.MP_BASE_COLOR
    offset=u.MaterialProperty.MP_WORLD_POSITION_OFFSET
    node=lambda m,p:MEL.get_material_property_input_node(m,p)
    read=lambda m,p:node(m,p).get_editor_property("code").replace("\r","")
    base=assets.load_asset(ROOT+"/M_Estuary")
    assert read(base,offset)==displacement()
    code=candidate(read(base,colour),RINGS)
    name="M_CreekWake"
    if assets.does_asset_exist(ROOT+"/"+name):
        variant=assets.load_asset(ROOT+"/"+name)
        assert read(variant,colour)==code and read(variant,offset)==displacement()
        return variant
    variant=tools.duplicate_asset(name,ROOT,base)
    assert variant and variant!=base and node(variant,colour)!=node(base,colour)
    node(variant,colour).set_editor_property("code",code)
    return finish(variant)
