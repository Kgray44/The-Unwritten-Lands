"""Optional photographed micro-colony candidate; V1 stays authoritative.

Bank V3 rendered a smooth gray-green sheet: nearly pure moss removed real
litter. Use true moss texture only in small interrupted gaps below raised
litter relief. Actual geometry moss remains the primary silhouette/detail.
No geometry displacement, tint, source texture replacement or default change.
"""
from StudioGroundMaterial import coverage as baseline_coverage,height_weights as baseline_height,smooth
from StudioGroundEcology import noise,hlsl_noise
from StudioGroundEcologyV3 import HLSL as V3_HLSL,LAYERS,TILE_METRES,PARAMS as V3_PARAMS

PARAMS={**V3_PARAMS,"StudioGreenMossMax":.48}
def colony(x,y):
    broad=.72*noise(x*.25,y*.25)+.28*noise(x*.70+37.1,y*.70-19.7)
    # 0.42 and 0.19 m independent signed-world detail cells break broad
    # habitat lobes into visually interrupted colonies, never a carpet.
    detail=.66*noise(x*2.4+13.4,y*2.4-71.8)+.34*noise(x*5.2-11.6,y*5.2+29.3)
    return smooth(.42,.61,broad)*smooth(.50,.68,detail)

def raised_litter(weights,h):
    # Source-relative quantiles; never pretend different scans' height
    # maps are physically comparable absolute millimetres.
    return (weights[1]*smooth(.38,.55,h[1])+
            weights[2]*smooth(.43,.60,h[2])+
            weights[3]*smooth(.245,.36,h[3]))

def role_weights(m,c,r,e,x,y,h):
    w=list(baseline_height(baseline_coverage(m,c,r,e),h[:5]))
    rock_raw=.72*noise(x*.19+78.4,y*.19-31.5)+.28*noise(x*.53-9.1,y*.53+73.7)
    rock=.30*smooth(.20,.55,r)*smooth(.36,.70,e)*(1.-smooth(.22,.55,m))*smooth(.46,.62,rock_raw)
    # At high raised litter, moss influence falls to a small fraction.
    # All genuine V1 normals/AO/roughness also retain at least 52% of
    # their original weighted contribution even at ideal micro-patch core.
    relief=raised_litter(w,h)
    wet=smooth(.55,.90,m)*smooth(.40,.86,c)*(1.-.60*e)
    green=.48*wet*colony(x,y)*(1.-.92*relief)
    w=[v*(1.-rock) for v in w];w[4]+=rock
    return tuple(v*(1.-green) for v in w)+(green,)

def hlsl():
    lines=V3_HLSL.splitlines()
    i=next(i for i,l in enumerate(lines) if l.startswith("float greenPatch="))
    # V3 computed rockPatch but has not yet altered the 5 V1 weights.
    lines[i:i+1]=[
        *hlsl_noise("MC1","UV0*4.8+float2(13.4,-71.8)"),
        *hlsl_noise("MC2","UV0*10.4+float2(-11.6,29.3)"),
        "float broadColony=smoothstep(.42,.61,.72*M1N+.28*M2N);",
        "float detailColony=smoothstep(.50,.68,.66*MC1N+.34*MC2N);",
        "float raisedLitter=MossLitterW*smoothstep(.38,.55,MossLitterP.b)+LeafW*smoothstep(.43,.60,LeafP.b)+NeedleW*smoothstep(.245,.36,NeedleP.b);",
        "float greenPatch=clamp(StudioGreenMossMax,0.,.48)*smoothstep(.55,.90,m)*smoothstep(.40,.86,c)*(1.-.60*e)*broadColony*detailColony*(1.-.92*raisedLitter);"]
    return "\n".join(lines)+"\n"
HLSL=hlsl()
