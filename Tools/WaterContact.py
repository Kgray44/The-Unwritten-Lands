"""Shared pixel response for the native Windward creek and coastal masters."""
from hashlib import sha256

# Reviewed stock graphs before continuous contact. Never replace an edited graph.
PREVIOUS = {
    "M_RiverOutlet": "a1c18f05e28512fbbe9a8b2399edbd85fe1cdf3894612e1385b76d68fe21e710",
    "M_RiverSurf": "9cf3aed3bf3a6e6e7b65a98e977e772458cf61db7d381a233f824df61802da3b",
}

PINS = [prefix+str(n) for n in range(8) for prefix in ("LegPoint","LegFlow")]
PHASES = ["LegPhase"+str(i) for i in range(3)]
CONTACT_073 = {
    "M_RiverOutlet": "111d16573d38aa59b2c39293e6d470676aedcba92f11ed71cb884e670451d870",
    "M_RiverSurf": "20feebeffd37a1e2690797d2a9fbc5c2f74fe6f96f493bc3542c830a438e83d1",
}

BOIL = """
// Follow the same folded, advected packets as the stream. The slow
// overturn continues when opposing currents meet in a still pocket.
float boil=rockHit*closeDetail*smoothstep(.01,.32,water);
[branch] if (boil>.001)
{
    float curl=sin(dot(p,float2(6.2,-8.7))+.94*t+2.1*flecks-.87*traces);
    float fold=sin(dot(p,float2(11.3,5.1))-1.58*t+1.51*curl+1.22*traces);
    float tongue=sin(dot(p,float2(-18.7,9.8))+2.36*t+2.1*fold-.88*curl);
    float crest=smoothstep(.16,1.36,.44*fold+.29*tongue+.86*flecks+.64*traces);
    float2 roll=float2(.62*curl+.38*tongue,fold-.41*curl);
    slope+=boil*Relief*(.21*roll+.17*side*(traces-.35)+.12*dir*crest);
    foam+=boil*WhiteWater*(.09+.63*crest+.48*ribbons+.29*traces);
}
"""

# XY in metres, radius in metres. Flow is water minus leg velocity in
# m/s. Each leg carries its own wet fraction. No history slot can expire
# or be overwritten by another player's footstep.
CONTACT = """
float2 wadeSlope=0.;
float wadeFoam=0.;
[branch] if (LegCount>.5 && CONTACT_MASK>.001)
{
    float3 limb[8]={POINTS};
    float3 slip[8]={FLOWS};
    float limbPhase[8]={LegPhase0.r,LegPhase0.g,LegPhase0.b,LegPhase1.r,
                       LegPhase1.g,LegPhase1.b,LegPhase2.r,LegPhase2.g};
    float2 wadePosition=POSITION;
    [loop] for (int leg=0;leg<min(8,(int)LegCount);++leg)
    {
        float2 d=wadePosition-limb[leg].xy;
        float d2=dot(d,d);
        [branch] if (d2<3.24 && slip[leg].z>.001)
        {
            float r=max(.045,limb[leg].z);
            float dist=sqrt(d2+.000016);
            float2 radial=d/dist;
            float2 current=slip[leg].xy;
            float pace=length(current);
            float2 axis=pace>.012 ? current/max(.012,pace) : float2(1.,0.);
            float2 across=float2(-axis.y,axis.x);
            float run=dot(d,axis), beam=dot(d,across);
            float push=saturate(pace/(.48+pace));
            float front=saturate(-dot(axis,radial));
            float amount=slip[leg].z*CONTACT_MASK;
            float rim=dist-r;
            float collar=exp2(-rim*rim/(.0016+.12*r*r));
            float head=collar*(.22+.78*front);
            float aft=max(0.,run);
            float trail=smoothstep(-.4*r,1.1*r,run)*(1.-smoothstep(.09,.48+1.24*push,aft));
            float age=limbPhase[leg];
            float meander=sin(8.4*run-1.61*age+.66*sin(13.*beam+age));
            float offset=beam+.034*meander*trail;
            float arc=abs(offset)-(.88*r+.29*aft+.013*meander);
            float seam=exp2(-arc*arc/(.0013+.006*aft))*trail;
            float pocket=exp2(-offset*offset/(.004+.58*r*r+.013*aft))*trail;
            float roll=sin(17.*run-2.3*age+1.46*meander+sin(21.*beam+.79*age));
            float turn=sin(23.*beam+8.*run+.98*age+1.7*roll);
            float wash=smoothstep(-.35,1.2,roll+.65*turn+.31*meander);
            float ringPhase=26.*rim-1.86*age+.36*turn;
            float ripple=sin(ringPhase)*exp2(-5.1*abs(rim));
            wadeSlope+=amount*(radial*(.19*push*ripple+.28*push*head)
                         +push*(across*(sign(offset)*.25*seam+.15*turn*pocket)+axis*(.15*roll*pocket)));
            wadeFoam+=amount*push*(.055*collar+.58*head+(.15+.48*wash)*seam+.33*wash*pocket);
            REDIRECT
        }
    }
}
"""

REDIRECT = """
            // Cancel penetration, accelerate the shoulders and turn
            // the sheltered centre back toward the split.
            float bend=amount*saturate(r*r/(d2+.00001))*(1.-smoothstep(2.*r,4.4*r,dist));
            wadeDelta+=bend*(current-2.*dot(current,radial)*radial)
                       -amount*(1.18*pocket*current-.17*pocket*turn*across*min(pace,1.6));
"""


def once(code, old, new):
    if code.count(old)!=1:
        raise ValueError("Review changed water graph at "+old[:40])
    return code.replace(old,new)


CONTACT_086 = "f2016b9dccea07ac6033b09dc3dec8705b03bff0fcf540ee9ca17527f8e8759d"


def creek_entrainment(code):
    # Slip is local to each leg in m/s. The stationary ford trial retained
    # .3125 of the .67 master gain. Restore full whitewater in faster flow.
    return once(code,"wadeFoam+=amount*push*(",
                "wadeFoam+=amount*push*lerp(.4664,1.,smoothstep(.55,1.65,pace))*(")


def block_for(river):
    block=CONTACT.replace("POINTS",",".join(k+".rgb" for k in PINS[::2]))
    block=block.replace("FLOWS",",".join(k+".rgb" for k in PINS[1::2]))
    block=block.replace("POSITION","p" if river else "DisplacedCm.xy*.01")
    if river:
        block=creek_entrainment(block)
    return block.replace("CONTACT_MASK","wadeMask").replace("REDIRECT",REDIRECT if river else "")


def contact(code, river):
    if "float2 wadeSlope" in code:
        raise ValueError("Contact already installed")
    block=block_for(river)
    if river:
        marker="float speed = length(flow);"
        head="""float2 wadeDelta=0.;
float wadeMask=smoothstep(.01,.27,VertexData.b)*(1.-smoothstep(.018,.081,max(fwidth(p.x),fwidth(p.y))));
"""
        code=once(code,marker,head+block+"flow+=wadeDelta*min(1.,2.4/max(.01,length(wadeDelta)));\n"+marker)
        return once(code,"float3 normal = cross(ddy(PositionCm),ddx(PositionCm));",
                    """slope+=wadeSlope*Relief;
foam=saturate(foam+wadeFoam*WakeGain);
float3 normal = cross(ddy(PositionCm),ddx(PositionCm));""")
    marker="SurfaceNormal = normalize(float3(-slope * WaveRelief"
    return once(code,marker,"float wadeMask=closeDetail;\n"+block+
                "slope+=wadeSlope;\nfoam=saturate(foam+wadeFoam*WakeGain);\n"+marker)


def connect(mat, node, phases_only=False):
    import unreal as u
    from CoastMaterials import MEL
    for i,key in enumerate(["LegCount"]+PINS+PHASES):
        if phases_only and key not in PHASES:
            continue
        cls=u.MaterialExpressionVectorParameter if i else u.MaterialExpressionScalarParameter
        pin=MEL.create_material_expression(mat,cls,-1960,3120+i*160)
        pin.set_editor_property("parameter_name",key)
        pin.set_editor_property("group","Water contact")
        pin.set_editor_property("default_value",u.LinearColor(0.,0.,0.,0.) if i else 0.)
        MEL.add_custom_input(node,key)
        assert MEL.connect_material_expressions(pin,"",node,key)


def clear_film(code):
    """Only reduce light scattered off the interface. Preserve volumetric tint and foam."""
    if sha256(code.encode()).hexdigest()!="f7ad21d3710d9c62fafe41df2e17771d4f941b483529ee4677a799354cf18da4":
        raise ValueError("Expected the 093 water contact graph")
    return once(code,"return lerp(float3(.023,.081,.083),",
                "return lerp(float3(.023,.081,.083)*saturate(ClearFilmDiffuse),")


def upgrade(only=None):
    import unreal as u
    from CoastMaterials import MEL,ROOT
    from Spindrift import assets
    jobs=[]
    if only is not None and only not in PREVIOUS:
        raise ValueError("Unknown water material")
    for name in PREVIOUS if only is None else [only]:
        mat=assets.load_asset(ROOT+"/"+name)
        node=MEL.get_material_property_input_node(mat,u.MaterialProperty.MP_BASE_COLOR)
        old=node.get_editor_property("code").replace("\r","")
        installed="float2 wadeSlope" in old
        names={str(k).casefold() for k in MEL.get_material_expression_input_names(node)}
        if any((k.casefold() in names)!=installed for k in ["LegCount"]+PINS):
            raise ValueError("Partial water contact wiring on "+name)
        phased="float limbPhase[8]" in old
        if any((k.casefold() in names)!=phased for k in PHASES):
            raise ValueError("Partial water phase wiring on "+name)
        if installed and phased and block_for(name=="M_RiverOutlet") in old:
            continue
        jobs.append((mat,node,updated(name,old),installed,phased))
    for mat,node,code,installed,phased in jobs:
        if not phased:
            connect(mat,node,installed)
        node.set_editor_property("code",code)
        assert not MEL.recompile_material(mat)
    for mat,node,code,installed,phased in jobs:
        assert assets.save_loaded_asset(mat,False)
        assert node.get_editor_property("code").replace("\r","")==code
    u.log(f"GENESIS_LIMBS authored={len(jobs)}")


def updated(name,old):
    river=name=="M_RiverOutlet"
    actual=sha256(old.encode()).hexdigest()
    if river and actual==CONTACT_086:
        return creek_entrainment(old)
    if actual==CONTACT_073[name]:
        start=old.index("\nfloat2 wadeSlope=0.;")
        end=old.index("flow+=wadeDelta*" if river else "slope+=wadeSlope;",start)
        return old[:start]+block_for(river)+old[end:]
    digest=PREVIOUS[name]
    if actual!=digest:
        raise ValueError("Unexpected edited graph "+name)
    if river:
        start=old.index("\n// Incident pressure peaks")
        end=old.index("float rain = saturate(RainIntensity);",start)
        old=old[:start]+BOIL+old[end:]
    return contact(old,river)
