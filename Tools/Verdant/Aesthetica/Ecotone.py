"""One opt-in woodland and meadow treatment on the verified Mulch material."""
if __package__:
    from . import Massif, Ridge
    from .Surfaces import replace_once
else:
    import Massif, Ridge
    from Surfaces import replace_once

# A switch avoids a constant dual page read on every high-potential clearing.
PARAMS = {"EcotoneMix": 1.}
START = "    float vlUnder = "
HAY = "                float vmBlend = vmGround*vlHay;\n"
END = "}\nfloat reservoir = saturate(GroundWetness);"
ROOM = """    // Only established soil. Retain the fitted bank and littoral material,
    // disturbed mineral and the bare wall. vlLayer already limits mixed
    // soil and sheltered fines. Veto true scree and the exposed end only.
    float ecRoom = step(.5,EcotoneMix)*vcDryLand
                 *(1.-smoothstep(.65,1.,stone))*(1.-smoothstep(.16,.67,veTalus))
                 *(1.-smoothstep(0.,.01,max(vrBank,max(gravel,soak))))
                 *(1.-smoothstep(0.,.05,max(vcMask,sandMask)))
                 *(1.-smoothstep(.12,.57,vlSite.w));
"""
# vlC is evaluated once per contributing cell at its fixed centre. Only
# suppress the extra habitat override on page 00. Keep the original four
# pages, including the actual moss- and breakage-driven humus on page 11.
CLEARING = """                vmBlend *= 1.-ecRoom*(1.-step(.31,vlMass));
"""
FLOOR = """
    // Needles gather in a compact acidic mat. Leaf mould is warmer, with
    // green understory in the gaps. Measured moss survives in damp pockets.
    // Use the altitude and east-west grade terms of the exposure model.
    // No live wind, weather, camera or destination changes the species mix.
    float ecLoad = vlSite.x+vlSite.y;
    float ecFir = vlSite.x/max(.09,ecLoad);
    float ecWind = smoothstep(.16,.61,.20+.41*smoothstep(12.,103.,heightM)
                             +.15*vcN.x/max(.35,vcN.z));
    float ecBreak = .54*field.x-.35*field.y+.32*bedTilt.x+.18*field.z;
    float ecGrowth = smoothstep(.08,.80,.34+.59*vkDamp+.17*vkOpen
                              -.22*ecWind-.18*veSite.y+.53*ecBreak);
    float ecWood = smoothstep(.024,.46,ecLoad*(1.+.53*ecBreak));
    float ecMoss = smoothstep(.13,.71,vlSite.z+.29*vkDamp-.15*ecWind
                            +.46*ecBreak-.38*vlBasin)*(.19+.73*ecWood);
    float3 ecMeadow = lerp(float3(.082,.081,.035),float3(.039,.096,.030),ecGrowth);
    float3 ecMould = lerp(float3(.088,.058,.026),float3(.052,.040,.023),ecFir);
    float3 ecFelt = lerp(float3(.040,.094,.026),float3(.026,.064,.030),ecFir);
    float3 ecCover = lerp(lerp(ecMeadow,ecMould,ecWood),ecFelt,ecMoss);
    // Keep the grain and cavities. Let resolved raised leaves, needles and
    // stems keep their own pigment while hollows pick up the new cover.
    float ecValue = clamp(.23+10.*dot(base,float3(.2126,.7152,.0722)),.35,1.64);
    float ecRaised = vlNear*smoothstep(.045,.225,vlBasin);
    float ecGain = ecRoom*vlLayer*(.84+ecWood*(.20*ecMoss-.15))
                 *(1.-ecRaised*(.31+.44*vlDrop));
    base = lerp(base,ecCover*ecValue,ecGain);
    rough = lerp(rough,.82+.07*ecMoss-.08*vlDrop,.33*ecGain);
    slope *= 1.+ecGain*(.18*ecGrowth-.24*ecMoss);
"""


def derive(source):
    code = Ridge.reviewed(source,Massif.BASE)
    code = replace_once(code,START,ROOM+START)
    code = replace_once(code,HAY,HAY+CLEARING)
    return replace_once(code,END,FLOOR+END)
