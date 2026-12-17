"""A separately editable turf normal trial over the existing alluvial bed."""

from Alluvium import derive


# Differentiate a tilted plane at each triangular sample, including the
# change of the normalized weights. Keep the original scalar field intact.
FINE = """
    if (i >= 2)
    {
        float3 gx = float3(bits & 255u)*(2./255.)-1.;
        float3 gy = float3((bits >> 8u) & 255u)*(2./255.)-1.;
        float3 tilt = gx*x + gy*y;
        float3 normWeight = weight*inv;
        float3 tiltRise = (-6.*inv)*w*w*(tilt-dot(tilt,normWeight));
        float3 deltaRise = .86*tiltRise - .62*rise;
        float2 correction = float2(dot(x,deltaRise),dot(y,deltaRise))
                          + .86*float2(dot(gx,normWeight),dot(gy,normWeight));
        loamDelta += (axis*correction.x+side*correction.y)*visible*(.11+.136*i);
    }
"""


def loam(source):
    code=source.replace("\r","")
    edits=(
        ("float2 slope = 0.;","float2 slope = 0.;\nfloat2 loamDelta = 0.;"),
        ("    frequency *= 4.57;",FINE+"    frequency *= 4.57;"),
        ("// Two independent scatters",
         """// Thin turf compresses high relief while retaining small variations.
float2 loamSlope = slope + loamDelta;
loamSlope *= rsqrt(1. + 4.5*dot(loamSlope,loamSlope));
slope = lerp(slope,loamSlope,turf*saturate(LoamRelief));
// Two independent scatters"""),
    )
    for token,replacement in edits:
        if code.count(token)!=1 or "LoamRelief" in code:
            raise ValueError("Review changed alluvium before deriving loam")
        code=code.replace(token,replacement)
    if not code.index("turf *= 1.-gravel;") < code.index("float2 loamSlope"):
        raise ValueError("Apply loam only after the gravel mask")
    return code


def create():
    return derive("Alluvium","Loam",loam,{"LoamRelief":1.})
