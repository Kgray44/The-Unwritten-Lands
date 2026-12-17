"""Derive a native storm and wading surface without modifying SpreadSea."""

from RainSea import IMPACTS
from Wash import RINGS


WAKE = """
// Shore.cpp writes a circular queue in world metres and server seconds.
// Reject old, simultaneous or implausibly distant pairs before inferring a
// trail. Isolated entries still get a splash and two expanding wave fronts.
float3 rings[4] = {WakeA.rgb, WakeB.rgb, WakeC.rgb, WakeD.rgb};
float disturbance = 0.;
float newestContact = max(max(WakeA.b,WakeB.b),max(WakeC.b,WakeD.b));
[branch] if (t-newestContact < 1.32 && closeDetail > 0. && depthM > 0.)
{
    float wadeRange = length(PositionCm.xyz-RainEyeCm.xyz)*.01;
    float wetDetail = closeDetail*smoothstep(.0,.056,depthM)*(1.-smoothstep(10.,22.,wadeRange));
    [loop] for (int r=0;r<4;++r)
    {
        float age = t-rings[r].z;
        float2 off = p-rings[r].xy;
        [branch] if (age>=0. && age<1.32 && dot(off,off)<5.29 && wetDetail>0.)
        {
            float3 stride = rings[r]-rings[(r+3)&3];
            float span = sqrt(dot(stride.xy,stride.xy)+.0001);
            float pair = (stride.z>.15 && stride.z<.86 && span<min(1.85,8.4*stride.z+.10))
                       ? smoothstep(.15,.47,span) : 0.;
            // The third subsequent contact can overwrite the reference.
            // Finish the directional part before the oldest slot changes.
            float trail = pair*(1.-smoothstep(.27,.51,age));
            float2 heading = stride.xy/span;
            float2 lateral = float2(-heading.y,heading.x);
            float2 wakeP = off-dir*(age*.14*saturate(speed*.10));
            float aft = -dot(wakeP,heading);
            float beam = dot(wakeP,lateral);
            float2 swirl = sin(float2(dot(wakeP,float2(7.4,-4.3)),dot(wakeP,float2(3.2,9.1)))
                             + float2(4.7,-6.1)*age + rings[r].z*float2(2.1,3.4));
            float2 shifted = wakeP + heading*(trail*age*.46) + swirl*(.021+.024*age);
            float radius = sqrt(dot(shifted,shifted)+.0009);
            float2 radial = shifted/radius;
            float2 frontR = radius-float2(.082,.015)-age*float2(1.41,.83);
            frontR.y += .057*swirl.y+.035*(patches.x-.5);
            float2 shell = exp2(-float2(47.,78.)*frontR*frontR);
            shell.y *= smoothstep(.04,.22,age);
            float strength = wetDetail*(1.-smoothstep(.08,1.32,age));
            float2 crestSlope = sin(frontR*float2(29.,42.))*shell;
            float shade = saturate(.52+.33*swirl.x+.26*swirl.y+.61*(field-.5));
            float bend = beam+.067*swirl.x;
            float wing = abs(bend)-(.14+.29*aft+.24*age);
            float lengthM = .32+min(span,1.35)*.70+age*.48;
            float swept = trail*smoothstep(-.17,.13,aft)*(1.-smoothstep(.36,1.,aft/lengthM));
            float sideWash = swept*exp2(-55.*wing*wing);
            float churn = swept*exp2(-8.*bend*bend) + exp2(-12.*radius*radius)*(1.-smoothstep(.04,.68,age));
            float2 turbulence = swirl*churn*.134 + lateral*(clamp(22.*bend,-1.,1.)*sideWash*.24);
            slope += strength*(radial*dot(crestSlope,float2(.31,.19)) + turbulence);
            float bubbles = saturate(.13+.54*froth+.74*shade);
            disturbance += strength*((.47*shell.x+.19*shell.y)*(.21+.68*shade)
                            + (.68*churn+.52*sideWash)*bubbles);
        }
    }
}
foam=saturate(foam+disturbance*WakeGain);
"""


STRIKES = """
        // A dark, short-lived bowl followed by an expanding rim and a
        // weaker returning slope. Both layers die before cell boundaries.
        float2 radius = sqrt(qx*qx+qy*qy+.000016);
        float2 wave = radius-(.046+.181*age);
        float2 life = smoothstep(0.,.063,age)*(1.-smoothstep(.28,.95,age));
        float2 visible = 1.-smoothstep(.018,.067,footprintM/float2(.56,.79));
        float2 band = 1.-smoothstep(.022,.092,abs(wave));
        float2 bowl = (1.-smoothstep(.12,.37,age))*(1.-smoothstep(.02,.086,radius));
        float2 energy = life*visible*power*rainFall;
        float2 kick = (.238*sin(61.*wave)*band+.42*bowl)*energy/radius;
        float2 first = float2(qx.x,qy.x)*kick.x;
        float2 second = float2(.8*qx.y-.6*qy.y,.6*qx.y+.8*qy.y)*kick.y;
        slope += first+second;
        // Break up reflected highlights locally. Keep the short bright
        // flecks on fresh strikes so expanding rings do not turn white.
        rainRough += dot(energy,.074*band+.11*bowl);
        foam = saturate(foam+.21*dot(energy,bowl));
    }
}
"""


def transform(code):
    """Preserve the spectrum, chop, material inputs and independent WPO."""
    code = code.replace("\r\n", "\n")
    opacity = "SurfaceOpacity = lerp(0.032, 0.89, foam);"
    if code.count(RINGS) != 1 or code.count(opacity + "\n" + IMPACTS) != 1:
        raise RuntimeError("Review edited SpreadSea wake or rain inputs")
    rain = IMPACTS[:IMPACTS.index("// Each ring fades")].rstrip() + "\n" + STRIKES
    rain = rain.replace("1.-.63*smoothstep", "1.-.20*smoothstep")
    rain = rain.replace("footprintM < .045", "footprintM < .053")
    return code.replace(RINGS, WAKE).replace(opacity + "\n" + IMPACTS, rain + opacity + "\n")


def create_storm_wake():
    """Return MI_StormWake, preserving the original surface and its overrides."""
    import unreal as ue
    from CoastMaterials import MEL, ROOT
    from SeaPackets import transform as apply_packets
    from Spindrift import assets, tools, finish

    def load(name, kind):
        item = assets.load_asset(ROOT + "/" + name)
        if not isinstance(item, kind):
            raise RuntimeError("Missing or unexpected asset " + name)
        return item

    name = "MI_StormWake"
    if assets.does_asset_exist(ROOT + "/" + name):
        return load(name, ue.MaterialInstanceConstant)
    original = load("MI_SpreadSea", ue.MaterialInstanceConstant)
    master_name = "M_StormWake"
    if assets.does_asset_exist(ROOT + "/" + master_name):
        master = load(master_name, ue.Material)
    else:
        source = load("M_SpreadSea", ue.Material)
        prop = ue.MaterialProperty.MP_BASE_COLOR
        old = MEL.get_material_property_input_node(source, prop)
        if not isinstance(old, ue.MaterialExpressionCustom):
            raise RuntimeError("Expected a custom SpreadSea surface")
        code = apply_packets(transform(old.get_editor_property("code")))
        master = tools.duplicate_asset(master_name, ROOT, source)
        if not master or master == source:
            raise RuntimeError("Cannot duplicate M_SpreadSea")
        surface = MEL.get_material_property_input_node(master, prop)
        if not surface or surface == old:
            raise RuntimeError("Expected an independent surface graph")
        surface.set_editor_property("code", code)
        finish(master)
    instance = tools.duplicate_asset(name, ROOT, original)
    if not instance or instance == original:
        raise RuntimeError("Cannot duplicate MI_SpreadSea")
    MEL.set_material_instance_parent(instance, master)
    MEL.update_material_instance(instance)
    if not assets.save_loaded_asset(instance, False):
        raise RuntimeError("Cannot save " + name)
    return instance
