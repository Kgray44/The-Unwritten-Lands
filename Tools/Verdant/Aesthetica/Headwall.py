"""Isolate dry terrain coverage and Gneiss normals on the CorriesB controls."""
if __package__:
    from . import Ridge,DriftLayer
    from .Surfaces import replace_once
else:
    import Ridge,DriftLayer
    from Surfaces import replace_once

# Dry residual mineral over the parent rock, not an added pile of talus.
# Use existing grain and height at metre and close scales. This changes
# only the fraction of already blended soil that retains the root mat.
ROOT = "float3 vkSoil = lerp(vkGrit,lerp(vkTurf,vkDuff,vkPeat),vkMat);"
THIN = """
float vhThin = smoothstep(.072,.17,veSlope)*smoothstep(.045,.265,veSite.y);
float vhDry = vcDryLand*(1.-smoothstep(0.,.018,max(BankUV.x,BankUV.y)))
             *(1.-smoothstep(.50,.85,vkDamp));
float vhBare = (1.-smoothstep(.34,.72,max(vkH.x,vkH.y)))*(1.-.28*vkDamp);
float vhMix = .78*vhThin*vhDry*vhBare*(1.-veFines)*(1.-veTalus);
float vhGrain = clamp(.58*field.x-.46*field.y+.38*bedTilt.x+.96*vaHigh*vaAmount,-.56,.56);
vkMat *= 1.-saturate(vhMix+vhMix*(1.-vhMix)*vhGrain);
"""


def regolith(litter):
    return replace_once(Ridge.reviewed(litter,DriftLayer.BASE),ROOT,THIN+ROOT)


# Work in metres. Differentiate the normalized compact kernel sum, including
# its denominator. Footprint and surface masks are held fixed, not geometry.
# Preserve all pigment, film, roughness and the original normal texture.
MEAN = "field[i] = keep*dot(weight,h)/max(.001,dot(weight,float4(1.,1.,1.,1.)));"
SLOPE = """float vhSum = dot(weight,float4(1.,1.,1.,1.));
    float vhInv = rcp(max(.001,vhSum));
    float vhMean = dot(weight,h)*vhInv;
    field[i] = keep*vhMean;
    float4 vhD = w*w*(h-vhMean*step(.001,vhSum));
    float3 vhDirection = float3(dot(x,vhD),dot(y,vhD),dot(z,vhD));
    vhBed -= (6.*frequency*keep*vhInv*vhDepth[i])*vhDirection;"""

HEIGHT = """float height = dot(field,float4(.034,.015,.005,.0019))
             -.007*split+.002*quartz+.0026*moss-.0009*speck;"""
OLD = "float3 gradient = (u*ddx(height)+v*ddy(height))*invArea;"
NORMAL = """// Differentiate the profile of each seam at this pixel. Preserve
// the original widths and attenuation. Material edges of moss, quartz
// and flecks do not themselves displace the substrate.
float3 vhSpan = .84*width+.46*pixel;
float3 vhT = saturate((abs(distances)-.16*width)/vhSpan);
float3 vhProfile = -sign(distances)*6.*vhT*(1.-vhT)/vhSpan;
vhProfile *= 1.-smoothstep(.62,3.15,pixel/width);
float vhA = .53+.47*broken;
float vhFirst = step(veins.y*broken,veins.x*vhA);
float3 vhCut = vhProfile*float3(-.007*vhFirst*vhA,-.007*(1.-vhFirst)*broken,
                                .002*smoothstep(-.13,.22,field.y+.71*field.z));
float3 vhSeam = (u*dot(vhCut,ddx(distances))+v*dot(vhCut,ddy(distances)))*invArea;
float3 gradient = (vhBed-n*dot(n,vhBed))*(area*invArea)+vhSeam;"""


def foliation(gneiss):
    body = Ridge.reviewed(gneiss,Ridge.ROCK)
    body = replace_once(body,"float frequency = 1.34;", """float frequency = 1.34;
float3 vhBed = 0.;
const float4 vhDepth = float4(.034,.015,.005,.0019);""")
    body = replace_once(body,MEAN,SLOPE)
    body = replace_once(body,HEIGHT,"")
    return replace_once(body,OLD,NORMAL)
