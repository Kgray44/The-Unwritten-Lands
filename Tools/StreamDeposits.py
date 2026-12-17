"""An editable sediment layer derived from the selected Windward soil."""

from Alluvium import derive


def deposits(source):
    """Reuse the two filtered fine bands. Keep the sand, turf and wet masks."""
    code=source.replace("\r","")
    if "SedimentVariety" in code:
        raise ValueError("Expected the Loam graph")
    edits=(
        ("float2 loamDelta = 0.;",
         "float2 loamDelta = 0.;\nfloat2 bedTilt = 0.;\nfloat variety = saturate(SedimentVariety);"),
        ("float3 tiltRise = (-6.*inv)*w*w*(tilt-dot(tilt,normWeight));",
         """float weightedTilt = dot(tilt,normWeight);
        if (i==2) bedTilt.x = visible*weightedTilt;
        else bedTilt.y = visible*weightedTilt;
        float3 tiltRise = (-6.*inv)*w*w*(tilt-weightedTilt);"""),
        ("float bar = smoothstep(-.32,.23,field.y+.58*field.z-.27*field.x);",
         """// Meter-scale deposits pass through a mix of compacted fines
    // and coarse mineral patches. Leave the wetted boundary untouched.
    float coarse = smoothstep(-.24,.29,field.y-.46*field.x+.21*bedTilt.x);
    float2 beds = (.27*field.zw + 1.14*bedTilt)*lerp(float2(.90,.48),float2(1.17,1.04),coarse);
    float2 mineralBand = lerp(field.zw,beds,variety);
    float bar = smoothstep(-.32,.23,field.y+.58*mineralBand.x-.27*field.x);
    float sedimentGrain = grain + dot(mineralBand-field.zw,float2(.39,.37))*GrainContrast;
    // Match the fine-angle change to the sand's existing reduced relief.
    float2 bedNormal = slope + loamDelta*(1.-.63*sandMask);
    bedNormal *= (.68+.39*coarse)*rsqrt(1.+2.8*dot(bedNormal,bedNormal));
    slope = lerp(slope,bedNormal,gravel*variety);"""),
        ("halfSize *= .58+.49*h.w;",
         """halfSize *= .58+.49*h.w;
        // Give chips a mixture of flat and round profiles. Size and
        // placement use different parts of the hash. Stay inside the cell.
        float chipped = gravel*variety*(1.-blade);
        float2 chipSize = float2(.087+.068*h.x,.052+.060*h.y);
        halfSize = lerp(halfSize,chipSize,chipped);"""),
        ("float d2 = dot(loc,loc)+blade*.47*loc.x;",
         """float d2 = dot(loc,loc)+blade*.47*loc.x;
        float facet = abs(.72*loc.x-.41*loc.y+.18*h.x);
        d2 += chipped*.68*max(0.,facet-.46);"""),
        ("saturate(GravelCover)*lerp(.14,1.,deposit)",
         "saturate(GravelCover)*lerp(.14+.23*variety*j,1.,deposit)"),
        ("clamp(SlateContrast,0.,1.5)*field.w+.41*field.z+.33*field.y",
         "clamp(SlateContrast,0.,1.5)*mineralBand.y+.41*mineralBand.x+.33*field.y"),
        (".90+.47*grain-.37*soak",".90+.47*sedimentGrain-.37*soak"),
        (".82-.42*soak+.12*field.w",".82-.42*soak+.12*mineralBand.y"),
    )
    for token,replacement in edits:
        if code.count(token)!=1:
            raise ValueError("Review edited Loam before deriving stream deposits: "+token)
        code=code.replace(token,replacement)
    return code


def create():
    return derive("Loam","StreamDeposits",deposits,{"SedimentVariety":1.})
