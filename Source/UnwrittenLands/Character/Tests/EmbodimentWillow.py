"""Layered highlights, wet comb and eyelids for the existing Briar portrait."""

# Keep detail in head space so it follows the brow, jaw and eyelid. Filter
# narrow accents out before the camera pulls back to the standard follow view.
WILLOW_SKIN = """
float2 mouth = float2(lateral*.47,(z+2.4-.17*pow(saturate(.44*lateral),2.))*1.37);
float lips = (1.-smoothstep(.34,1.08,dot(mouth,mouth)))*face;
skin *= 1.+float3(.056,-.096,-.062)*lips;
float cheekTint = smoothstep(.24,.91,pad)*face;
skin *= 1.+float3(.066,-.039,-.017)*cheekTint;
// Preserve a small edge of warm skin against the sclera. Shape a darker
// upper rim and soften the lower lid over the original skin texture.
float socket = face*cornerFade;
float crease = 1.-smoothstep(.05,.16,abs(z-upperLine-.27));
float tear = 1.-smoothstep(.01,.095,abs(z-lowerLine+.025));
skin *= 1.+socket*(float3(.07,.018,.009)*tear-.165*crease)*detailFade;
float2 ir = tile-float2(361.5,152.5);
float2 irOther = tile-float2(148.5,363.5);
ir = dot(ir,ir)<dot(irOther,irOther) ? ir : irOther;
float2 radial = ir/max(1.,length(ir));
float ridges = sin(dot(radial,float2(47.,13.))+.6*sin(radial.y*31.))
             + .57*sin(dot(radial,float2(-24.,49.))+r*4.);
float optic = pupil*(1.-smoothstep(.66,.95,r));
float ridgeFade = 1.-smoothstep(.07,.21,fwidth(r));
float irisLight = saturate(1.1-.44*radial.y);
globe *= 1.+optic*(float3(.19,.145,.073)*irisLight+.17*ridgeFade*ridges);
// A faint lid shadow and a warm transition at the two eye corners. Work
// from the bind position rather than pinning the shadow to the turning UV.
float lid = smoothstep(4.04,4.64,RestCm.z+.14*eyeOffset*eyeOffset);
float corners = smoothstep(.71,1.32,abs(eyeOffset))*smoothstep(1.03,1.39,r);
globe *= (1.-.27*lid)*(1.-float3(.05,.19,.16)*corners);
// Longer channels break up the broad bands on the part. Suppress narrow
// filaments at a distance to keep them from pulsing during locomotion.
float a = Chart.x*2048.;
float b = Chart.y*2048.;
float combFade = 1.-smoothstep(.35,1.95,fwidth(a));
float channels = .113*sin(a*.73+.66*sin(b*.047))+.056*sin(a*1.53+b*.019);
float split = sin(a*2.63+.51*sin(a*.6+b*.04));
lock *= 1.+(channels+.11*split*combFade)*(1.-smoothstep(1.2,5.,fwidth(a)));
"""

WILLOW_SWEEP = """
float fringe = freeTip*smoothstep(10.4,12.6,LocalCm.x)
             * (1.-smoothstep(4.3,6.3,abs(LocalCm.y)))
             * (1.-smoothstep(8.4,10.35,LocalCm.z));
float3 comb = fringe*(Axis.xyz*(1.31-.15*cling)-Front.xyz*.8);
"""

WILLOW_ROUGHNESS = """
float2 q = float2(abs(Bind.y)*.47,(Bind.z+2.4)*1.41);
float lip = (1.-smoothstep(.21,1.24,dot(q,q)))*smoothstep(6.4,8.,Bind.x);
float height = smoothstep(1.,6.,Bind.z);
float nose = (1.-smoothstep(.24,1.46,abs(Bind.y)))*smoothstep(9.,10.,Bind.x);
float breakup = smoothstep(.11,.87,.5+.5*sin(Bind.z*5.+sin(Bind.y*9.)));
float skin = lerp(.652,.515,rain)-.027*height-.055*nose-.089*lip+.032*(breakup-.5);
float comb = Chart.x*2048.;
float channel = sin(comb*.65+.46*sin(Chart.y*51.))*(1.-smoothstep(.6,4.,fwidth(comb)));
float strandGloss = lerp(.692,.528,rain)+.062*channel;
return lerp(lerp(skin,strandGloss,Regions.r),.197,Regions.g);
"""
