"""Opt-in Cove duff. Reuse the same filtered soil and the original loose scatter."""
if __package__:
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    from Surfaces import replace_once
    from Ridge import reviewed

BASE = "022b3396e7c54f0eb0ebecfeef028689691d1c0a0318bebfeae9368a4084b2cc"
PARAMS = {"HumusMix": 1.}

# End at the first outcrop slope. Require dry substrate clear of the
# entire active wash, the sand transition and the existing bank masks.
GATE = """
float vhLand = saturate(HumusMix)*veRegion*(1.-stone)*(1.-veApron)
             *(1.-smoothstep(.018,.035,veSlope))
             *smoothstep(3.86,4.23,coastHeight)*smoothstep(veLine,veLine+.64,heightM)
             *(1.-smoothstep(0.,.0025,max(BankUV.x,BankUV.y)));
float2 vhStraw = 0.;
"""

# F1 Duff has ochre needles, neutral chips and iron-rich silt. Preserve
# the coloured fragments instead of repainting the whole tile green.
# The low-frequency albedo and relief are correlated. Subtract some of
# this broad value change and let the nonperiodic gradient fields vary
# the mat, without moving any height samples under wetness or prints.
DUFF = """
float vhFlake = saturate(22.*max(vaBase.g-1.46*vaBase.b-.017,vaBase.b-.53*vaBase.r-.002));
float vhMoss = saturate(.27+.56*veWetSoil+.32*green+.39*field.x+.21*field.y
                       +.49*bedTilt.x+.37*bedTilt.y-.13*humus+.55*vaHigh);
float3 vhTint = lerp(float3(.99,.74,.48),float3(.815,1.034,.49),vhMoss);
float vhValue = clamp(.014+.90*vaBase.r-.19*vaHigh+.254*(vaPack.r-.89),.023,.23);
float vhGrain = clamp(1.+.71*bedTilt.y+.62*bedTilt.x+.24*field.w+.15*field.z+.28*field.y,.52,1.48);
float3 vhBed = lerp(vhTint*vhValue*vhGrain,vaBase,.93*vhFlake);
// The old scatter already filtered subpixel widths, density and reach.
// Its colour was then buried under the duff layer. Retain dry grass in
// the same positions as its existing sloped normals and contact shade.
float3 vhDry = float3(.123,.100,.043)*vhStraw.y + float3(.092,.046,.016)*vhStraw.x;
vhBed += .72*(vhDry-vhBed*vhStraw.y);
vaFloor = lerp(vaFloor,vhBed,vhLand);
vaCover = lerp(vaCover,vhMoss*(1.-vhFlake),vhLand);
"""


def derive(source):
    code = reviewed(source,BASE)
    loose = "float loose = strength*saturate(LooseCover)*(1.-vcMask);"
    code = replace_once(code,loose,GATE+loose)
    stamp = "        float mark = shape*mask;"
    code = replace_once(code,stamp,stamp+"\n        vhStraw = lerp(vhStraw,float2(h.x,1.),mark*blade);")
    base = "base = lerp(base,vaFloor,vaAmount);"
    code = replace_once(code,base,DUFF+base)
    # Reach eligible turf below the 4.5 m geological cutoff as it recedes.
    return replace_once(code,"float veDistant = veEarth*(1.-veNear);",
                         "float veDistant = max(veEarth,vhLand)*(1.-veNear);")
