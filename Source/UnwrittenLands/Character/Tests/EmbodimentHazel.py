"""Optional Hazel finish for the Briar mesh, all distances in head-local cm."""

# Use interpolated bind positions to keep the color on the same patch of skin
# as the lids, cheeks and mouth deform. The globe and hair keep their own UVs.
HAZEL_SKIN = """
float lateral = abs(RestCm.y);
float z = RestCm.z;
float face = smoothstep(6.4,8.,RestCm.x);
float detailFade = 1. - smoothstep(.075,.26,max(fwidth(RestCm.y),fwidth(z)));

// Build a tapered brow on the forehead itself. Vary the two arches slightly.
// Lift the inside by a fraction of a millimetre on the voluntary smile.
float root = 1.53 + .04*sign(RestCm.y);
float span = saturate((lateral-root)/4.08);
float peak = lateral-3.96;
float sweep = saturate((lateral-3.61)*.54);
float inner = 1.-smoothstep(1.5,4.8,lateral);
float arc = 5.76-.091*peak*peak-.265*sweep*sweep+.032*sign(RestCm.y)
          + (.055*Acting.y-.25*Acting.x)*inner;
float off = z-arc;
float stem = lateral-.24*off-.12*sin(3.5*lateral+RestCm.y);
float stroke = lerp(stem*32.-off*27., off*41.-stem*6.,smoothstep(.03,.76,span));
float fiberEdge = .62*sin(stroke+1.25*sin(stem*7.))+.38*sin(1.67*stroke+RestCm.y*4.);
float widthCm = clamp(Width,.14,.44) * (1.-.79*span*span) * (.84+.16*smoothstep(0.,.24,span));
float edge = abs(off) + .041*detailFade*fiberEdge;
float edgeFilter = clamp(.65*fwidth(off),.045,.39);
float density = 1.-smoothstep(.53*widthCm-edgeFilter,widthCm+edgeFilter,edge);
density *= smoothstep(root,root+.5,lateral-.32*off+.061*fiberEdge*detailFade)
         * (1.-smoothstep(5.17,5.67,lateral));
float3 rootColor = HairTint.rgb * (1.19+.32*detailFade*fiberEdge);
skin = lerp(skin,rootColor,saturate(BrowStrength)*density*face);

// Soften the transition between the lash roots and socket. The two curves
// follow the open mesh before the blink offsets. Leave the globe clear.
float eyeOffset = lateral-3.04;
float upperLine = 4.51+.052*eyeOffset-.255*eyeOffset*eyeOffset;
float lowerLine = 3.57+.045*eyeOffset+.126*eyeOffset*eyeOffset;
float cornerFade = 1.-smoothstep(.97,1.51,abs(eyeOffset));
float lashRoot = 1.-smoothstep(.032,.175,abs(z-upperLine));
float rim = 1.-smoothstep(.02,.16,abs(z-lowerLine));
skin *= 1.-face*cornerFade*(.40*lashRoot+.145*rim);
// Cheek and nose warmth, with the original complexion and atlas underneath.
float2 cheekUV = float2(lateral-3.88,z-1.86)*float2(.39,.55);
float pad = saturate(1.-dot(cheekUV,cheekUV));
float nose = (1.-smoothstep(.14,1.18,lateral))*(1.-smoothstep(.14,1.45,abs(z-.52)));
skin *= 1.+float3(.062,-.058,-.046)*face*(pad*pad+.76*nose);
// Keep the eye whites and pupil independent from the editable iris.
// A warmer central band breaks up the transition into the darker outside.
float limbal = smoothstep(.72,.97,r);
float amber = (1.-smoothstep(.37,.68,r))*smoothstep(.29,.36,r);
globe *= 1. + (float3(.37,.15,.045)*amber + float3(.16,.17,.16)*(1.-limbal)*pupil);
// Distinguish highlights on neighboring broad locks.
float comb = sin(Chart.x*918.+sin(Chart.y*21.));
lock *= .98 + .081*comb + .046*fiber*detailFade;
"""

# The original brow cards are still present on the shared mesh. Clip them
# here so they cannot double the new brows or cast detached brow shadows.
HAZEL_MASK = """
mask *= 1.-fine*(1.-step(.175,Chart.y));
"""

# Ease the lowest center pieces toward their roots. Keep weight for the
# ends and let them separate from the sweep when the hair gets wet.
HAZEL_SWEEP = """
float fringe = freeTip*smoothstep(10.4,12.6,LocalCm.x)
             * (1.-smoothstep(4.3,6.3,abs(LocalCm.y)))
             * (1.-smoothstep(8.4,10.35,LocalCm.z));
float3 comb = fringe * (Axis.xyz*(.88-.32*cling)-Front.xyz*.62);
"""
