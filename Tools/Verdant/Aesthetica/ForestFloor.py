"""Separate Mulch derivative for the continuous forest floor. No placement or weather authority."""
if __package__:
    from . import Massif, Ridge
    from .Surfaces import replace_once
else:
    import Massif, Ridge
    from Surfaces import replace_once

PARAMS = {"ForestFloorMix": 1.}
NEAR = "float vlNear = 1.-smoothstep(.005,.016,vlWidth);"
PAGE = "                float vmBlend = vmGround*vlHay;\n"
END = "}\nfloat reservoir = saturate(GroundWetness);"

# Ground space is in metres. A 960 texel patch spans .84 m. At the last
# nonzero sample even the Jacobian's longest axis is < .016/.60 = 26.67
# mm. Bound it by the Frobenius norm, including almost parallel screen
# gradients. Keep the 32 texel (28 mm) apron and mip residency guard.
FOOTPRINT = """
float ffRoom = step(.5,ForestFloorMix)*vcDryLand
             *(1.-smoothstep(.65,1.,stone))*(1.-smoothstep(.16,.67,veTalus))
             *(1.-smoothstep(0.,.01,max(vrBank,max(gravel,soak))))
             *(1.-smoothstep(0.,.05,max(vcMask,sandMask)))
             *(1.-smoothstep(.12,.57,vlSite.w));
float ffArea = abs(vlX.x*vlY.y-vlX.y*vlY.x);
float ffWidth = sqrt(max(.36*(dot(vlX,vlX)+dot(vlY,vlY)),ffArea));
vlNear = lerp(vlNear,1.-smoothstep(.005,.016,ffWidth),ffRoom);
"""
# Keep measured leaf, needle and peat pages. Suppress only the potential
# woodland override at sparse fixed cell centres, never by observer ID.
THATCH = """                vmBlend *= 1.-ffRoom*(1.-step(.31,vlMass));
"""
# Optional extra inputs in the offline contact study replace only this block.
# Blue already includes measured shade in the V3 moss model. Neither term
# is geometric canopy closure, a sun shadow or a source of illumination.
CLIMATE = """    // Broad leaves travel farther than needles. Moss is a useful shade
    // indicator only if there was enough moisture to sustain it.
    float ffCatch = .86*smoothstep(.09,.77,vlSite.x+.83*vlSite.y+.08*vlSite.w);
    float ffBed = smoothstep(.13,.84,vlSite.z)*smoothstep(0.,.36,ffLoad);
    float ffShelter = lerp(ffCatch,ffBed,.57*smoothstep(.19,.59,veSite.z));
    float ffLichen = veSite.y*(1.-vlSite.z)*(.3+.44*ffExposure);
    float ffRenewal = ffWood*(1.-ffWood)*2.;
"""
DETAIL = """
    // Terrain and parent-dependent cover, stable across mip levels. The
    // coarse and fine lobes use the same rotated, filtered ground fields.
    float ffLoad = vlSite.x+vlSite.y;
    float ffFir = vlSite.x/max(.09,ffLoad);
    float ffExposure = smoothstep(.16,.61,.20+.41*smoothstep(12.,103.,heightM)
                                 +.15*vcN.x/max(.35,vcN.z));
    float ffPatch = .54*field.x-.35*field.y+.32*bedTilt.x+.18*field.z;
    float ffWood = smoothstep(.024,.46,ffLoad*(1.+.53*ffPatch));
"""+CLIMATE+"""    float ffRenew = smoothstep(.08,.80,.30+.57*vkDamp+.17*vkOpen+.17*ffRenewal
                              -.22*ffExposure-.18*veSite.y+.53*ffPatch);
    float ffScatter = .33*field.z+.30*field.w+.45*bedTilt.y;
    float ffRaised = vlNear*smoothstep(.045,.225,vlBasin);
    float ffHollow = smoothstep(.18,.75,.36+.35*ffPatch+.61*ffScatter-.96*vlBasin);
    float ffDew = saturate(.67*vkDamp+.33*vlSite.z+.13*ffShelter);
    float ffColony = smoothstep(.16,.73,vlSite.z+.24*ffDew-.15*ffExposure
                     +.41*ffPatch+.26*ffScatter+.18*ffHollow-.39*vlBasin);
    float ffMoss = ffColony*(.19+.73*ffWood)*(1.-.57*ffRaised);
    float ffRot = ffWood*ffDew*ffHollow*(1.-ffRaised);
    float ffCrust = ffLichen*smoothstep(.36,.64,.38+ffScatter+.35*ffPatch)
                  *(1.-ffMoss)*(1.-ffHollow);
    float3 ffMeadow = lerp(float3(.082,.081,.035),float3(.039,.096,.030),ffRenew);
    float3 ffMould = lerp(float3(.088,.058,.026),float3(.052,.040,.023),ffFir);
    float3 ffFelt = lerp(float3(.048,.073,.021),float3(.026,.064,.030),ffFir);
    ffFelt *= 1.+.22*ffScatter+.15*ffHollow;
    float3 ffCover = lerp(ffMeadow,ffMould,ffWood);
    ffCover = lerp(ffCover,float3(.056,.035,.019),.73*ffRot);
    ffCover = lerp(ffCover,ffFelt,ffMoss);
    ffCover = lerp(ffCover,float3(.135,.139,.087),.57*ffCrust);
    float ffValue = clamp(.23+10.*dot(base,float3(.2126,.7152,.0722)),.35,1.64);
    float ffSupport = ffRoom*vlLayer;
    float ffGain = ffSupport*(.84+ffWood*(.20*ffMoss-.15))
                 *(1.-ffRaised*(.31+.44*vlDrop));
    base = lerp(base,ffCover*ffValue,ffGain);
    rough = lerp(rough,.82+.07*ffMoss-.08*vlDrop-.062*ffRot,.37*ffGain);
    slope *= 1.+ffGain*(.18*ffRenew-.24*ffMoss+.12*ffCrust);
    // Local cavity response only. Leave sun, shadow maps, rain and prints
    // to their existing owners. Intact raised tissue receives less AO.
    SurfaceAO *= 1.-ffGain*ffHollow*(.09*ffShelter+.07*ffRot);
"""


def derive(source):
    body = Ridge.reviewed(source,Massif.BASE)
    body = replace_once(body,NEAR,NEAR+FOOTPRINT)
    body = replace_once(body,PAGE,PAGE+THATCH)
    return replace_once(body,END,DETAIL+END)
