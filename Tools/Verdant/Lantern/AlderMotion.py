"""Root-anchored progressive deformation policy for actual BlackAlder mesh art.
This is a portable reference and proposed graph implementation, not native
shader/mesh verification. The authored SimpleWind graph supplies source
offset and branch mask; no invented texture or alternative geometry.
"""
from math import sin,cos,pi,sqrt,atan2

def authored_turns(x,y):
    # Exact native Sine/Cosine period1 graph phase .85 + (1-input).
    return (.60-atan2(y,x)/(2.*pi))%1.
def authored_downwind(value):
    phase=2.*pi*(1.-value+.85)
    return sin(phase),-cos(phase)
def clamp(v,a=0.,b=1.):return max(a,min(b,v))
def smooth(a,b,x):
    x=clamp((x-a)/(b-a));return x*x*(3.-2.*x)

def controls(local_z,bottom,height,radial_fraction,source_branch_mask,wind_ratio):
    """Weights for original source WPO and independent crown/twig flutter."""
    assert height>0
    z=clamp((local_z-bottom)/height)
    root=smooth(.025,.16,z)
    bend=root*z*z
    # Fine motion only on authored branch/leaf channel, away from root.
    crown=smooth(.14,.42,z)*smooth(.08,.35,radial_fraction)*clamp(source_branch_mask)
    energy=clamp(wind_ratio,0.,2.)/2.
    return bend,crown*sqrt(energy)

def offset(local_position,bottom,height,radius,source_branch_mask,wind_ratio,
           source_wpo,direction,time,seed):
    x,y,z=local_position
    bend,flutter=controls(z,bottom,height,sqrt(x*x+y*y)/max(1.,radius),source_branch_mask,wind_ratio)
    if wind_ratio<=0:return (0.,0.,0.)
    # Spatial phase is continuous along branches, with different crown sides
    # and neighboring mesh instances never moving as a single rigid object.
    phase=2.*pi*(.77*time+.15*x/max(1.,radius)+.19*y/max(1.,radius)+seed)
    flex=height*.0034*flutter*sin(phase)
    flutter_normal=height*.0025*flutter*sin(phase*1.37+.7)
    return (bend*source_wpo[0]+flex*direction[0]-flutter_normal*direction[1],
            bend*source_wpo[1]+flex*direction[1]+flutter_normal*direction[0],
            bend*source_wpo[2]+height*.0013*flutter*cos(phase))

# Custom expression source code to be wired only onto an exact private clone
# of author MF_SimpleWind after native graph and source mask inspection.
# Every input is an engine material expression, never a guessed global uniform.
SHADER_INPUTS=("AuthorWPO","LocalPosition","BoundsMin","BoundsMax","AuthorBranchMask","WindRatio","Direction","Clock","InstancePhase")
SHADER=r"""
float height=max(1.0,BoundsMax.z-BoundsMin.z);
float radius=max(1.0,max(abs(BoundsMin.x),max(abs(BoundsMax.x),max(abs(BoundsMin.y),abs(BoundsMax.y)))));
float2 localXY=LocalPosition.xy;
float z=saturate((LocalPosition.z-BoundsMin.z)/height);
float root=smoothstep(0.025,0.16,z);
float bend=root*z*z;
float crown=smoothstep(0.14,0.42,z)*smoothstep(0.08,0.35,length(localXY)/radius)*saturate(AuthorBranchMask);
float energy=clamp(WindRatio,0.0,2.0)*0.5;
float flutter=crown*sqrt(energy);
float phase=6.283185307179586*(0.77*Clock+0.15*localXY.x/radius+0.19*localXY.y/radius+InstancePhase);
float flex=height*0.0034*flutter*sin(phase);
float normal=height*0.0025*flutter*sin(phase*1.37+0.7);
// Author source Direction is the horizontal rotation axis; axis cross +Z gives downwind.
float2 axis=Direction.xy*rsqrt(max(0.00000001,dot(Direction.xy,Direction.xy)));
float2 direction=float2(axis.y,-axis.x);
float3 fine=float3(flex*direction.x-normal*direction.y,flex*direction.y+normal*direction.x,height*0.0013*flutter*cos(phase));
return WindRatio>0.0 ? bend*AuthorWPO+fine : float3(0,0,0);
""".strip()

def validate_graph_plan(audit,plan):
    """Exact native node/edge plan; no fuzzy class/name matching on write."""
    simple=next(g for g in audit["graphs"] if g["package"].endswith("/MF_SimpleWind"))
    assert simple["runtime_sha256"]==simple["source_sha256"]==plan["simple_sha256"]
    nodes={n["node"]:n for n in simple["nodes"]}
    for key in ("output","branch","direction","strength"):
        selector=plan[key]
        assert selector["node"] in nodes
        assert nodes[selector["node"]]["class"]==selector["class"],key
    output=nodes[plan["output"]["node"]]
    assert output["class"]=="MaterialExpressionFunctionOutput"
    assert any(p==plan["output"]["input"] and src==plan["output"]["source"] and out==plan["output"]["source_pin"] for p,src,out in output["inputs"])
    assert plan["branch"]["class"] in ("MaterialExpressionVertexColor","MaterialExpressionComponentMask","MaterialExpressionMultiply","MaterialExpressionSaturate","MaterialExpressionReroute")
    assert plan["strength"]["class"]=="MaterialExpressionCollectionParameter"
    assert plan["direction_units"] in ("turns","radians","degrees")
    assert 0.<float(plan["author_strength_default"])<100.
    return True
