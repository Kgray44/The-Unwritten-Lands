"""Specialize the original filtered limits. No engine imports or asset writes."""
from hashlib import sha256

SURFACE_HASH = "15e832ea6ce94405b3ed9f83da60709563b4bf0410623e4c44144b968a6deada"
WIND_HASH = "05666065a855af2f518e253dd8030be695c13066ef62b3ff9fd7394afdc60344"
ARMS = ("control", "spray", "bark", "wind", "surface", "both")

WEIGHTS = """    float area = footprint.x+.24*footprint.y;
    float fine = saturate(1.68-83.*area);
    float group = saturate(1.52-15.*(footprint.x+1.3*footprint.y));
"""
NEEDLE = """    [branch] if (max(fine,group)==0.)
    {
        float outline = .030+saturate(4.*t*(1.-t))*(.240+.033*growth);
        float silhouette = 4.3*(outline*clamp(SprayWidth,.6,1.5)-r);
        float central = saturate(1.18-56.*r);
        CanopyCoverage = saturate(.5+max(central-.29,min(silhouette,.19)));
        float3 leaf = Palette.rgb*(.70+.17*t+.11*growth)*float3(.77,.90,.86);
        BackScatter = saturate(leaf*light*float3(.58,.54,.34)*saturate(NeedleTransmission));
        FiberNormal = normalize(float3(.23*x,0.,1.));
        return saturate(leaf*light);
    }
"""
SHARP = "    float sharp = 1.-smoothstep(.21,.88,footprint.x*27.+footprint.y*8.);\n"
BARK = """    [branch] if (sharp==0.)
    {
        return saturate(Palette.rgb*float3(.73,.79,.78)*light);
    }
"""
FADE = "float windFade = 1.-smoothstep(8500.,13500.,distance(centre,EyeCm.xy));\n"
CENTRE = "float2 centre = plantFrame.M[3].xy + plantFrame.PostTranslation.xy;\n"


def once(source, anchor, replacement):
    if source.count(anchor) != 1:
        raise ValueError("Expected a single reviewed shader anchor")
    return source.replace(anchor, replacement)


def canonical(code, expected):
    code = code.replace("\r\n", "\n")
    if sha256(code.encode()).hexdigest() != expected:
        raise ValueError("Review changed material before deriving an experiment")
    return code


def candidate(surface, wind, arm):
    if arm not in ARMS:
        raise ValueError("Use a single reviewed fir experiment")
    surface = canonical(surface, SURFACE_HASH)
    wind = canonical(wind, WIND_HASH)
    # Keep fwidth above the palette branch. Both footprints must have faded.
    # A tall, narrow footprint can lose group detail before fine goes to zero.
    if arm in ("spray", "surface", "both"):
        anchor = "    float r = abs(x);\n"
        surface = once(once(surface, WEIGHTS, ""), anchor, anchor+WEIGHTS+NEEDLE)
    if arm in ("bark", "surface", "both"):
        anchor = "    // Seamed trunk cylinders"
        surface = once(once(surface, SHARP, ""), anchor, SHARP+BARK+anchor)
    if arm in ("wind", "both"):
        # Test the exact existing horizontal root fade. Keep the full clock,
        # growth, gust path and final multiplication inside its transition.
        wind = once(once(wind, FADE, ""), CENTRE,
                    CENTRE+FADE+"[branch] if (windFade==0.) return float3(0.,0.,0.);\n")
    return surface, wind
