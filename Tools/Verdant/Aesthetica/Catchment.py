"""Opt-in ground for Wildwood. No placement lookup, seed colours or new maps."""
if __package__:
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    from Surfaces import replace_once
    from Ridge import reviewed

BASE = "022b3396e7c54f0eb0ebecfeef028689691d1c0a0318bebfeae9368a4084b2cc"
PARAMS = {"CatchmentMix": 1.}

# The wet edge includes the full allowed wave envelope. Keep the active
# bank, lower swash, tracks and live rainfall in the existing graph.
COVER = """
float vkMix = saturate(CatchmentMix)*veRegion*smoothstep(veLine,veLine+.58,heightM)
            *(1.-smoothstep(0.,.0025,max(BankUV.x,BankUV.y)));
float vkEarth = vkMix*inland*(1.-stone)*(1.-vcMask)*(1.-vcDryLand*veApron);
float vkSkirt = vkMix*(1.-vcMask)*vcDryLand*veApron;
float vkDamp = smoothstep(.19,.74,veSite.z+.12*veFines-.08*veTalus);
float vkSediment = saturate(.23+.85*veFines-.61*veTalus+.28*field.y);
float3 vkDust = veSandstone*float3(.146,.095,.047)
              + veSlate*float3(.077,.075,.065)+veQuartz*float3(.137,.127,.102);
"""

# The strand tint must go under loose shells and stones. On the dry floor
# retire the previous blade and chip marks with their normal and shadow.
STRAND = """
loose *= saturate(1.-vkEarth-vkSkirt);
float vkBeach = vkMix*sandMask;
[branch] if (vkBeach>0.)
{
    float vkHeavy = smoothstep(-.17,.24,.59*field.x-.78*field.y+.27*field.z
                              +.53*bedTilt.x+.30*bedTilt.y+.24*veSlate-.15*vkSediment);
    float3 vkShell = SandMineralTint.rgb*float3(1.14,1.19,1.28);
    float3 vkLag = lerp(vkDust,float3(.092,.083,.070),.53);
    float3 vkSand = lerp(vkShell,vkLag,.12+.67*vkHeavy);
    base = lerp(base,vkSand,vkBeach);
    rough += vkBeach*(.038-.092*vkHeavy);
    slope *= 1.+vkBeach*(.39*vkHeavy-.11);
}
"""

HABITAT = """
// Fine variation breaks the edge only where a habitat is possible.
float2 vkH = saturate(HabitatUV);
float2 vkEdge = 4.*vkH*(1.-vkH);
float vkWoods = smoothstep(.10,.86,vkH.x+vkEdge.x*(.23*field.x-.16*field.y));
float vkOpen = smoothstep(.05,.82,vkH.y+vkEdge.y*(.21*field.y-.12*field.z));
float vkRoot = saturate(.57+.42*vkOpen+.27*vkDamp-.63*veSite.y-.43*veTalus
                        +.39*field.x-.24*field.y+.32*bedTilt.x);
float3 vkSilt = lerp(vkDust,float3(.085,.055,.033),vkSediment);
float3 vkHay = lerp(float3(.132,.106,.046),float3(.157,.146,.063),vkOpen);
float3 vkTurf = lerp(vkHay,float3(.040,.076,.030),vkDamp);
float3 vkLitter = lerp(float3(.090,.054,.029),float3(.047,.035,.022),vkDamp);
float3 vkGrit = vkSilt;
float vkMat = vkRoot;
float vkLight = 1.;
float vkPeat = vkWoods*(1.-veTalus);
float vkFelt = vkDamp*(.37+.52*vkPeat);
"""

# Use the measured channels in the same 1.28 m layer. Resolve mineral
# crowns and curled needles through the organic skin. Absolute colour in
# that map is a local detail source, never a regional red/green selector.
DETAIL = """
    float vkRise = vaAmount*veNear;
    float vkChip = saturate(19.*(vaBase.b-.53*vaBase.r)+1.56*vaHigh);
    vkGrit = lerp(vkSilt,vaBase*(.83+.35*vkSediment),vkRise*vkChip);
    vkMat = saturate(vkRoot+vkRise*(.27*bedTilt.y-1.60*vaHigh-.78*vkChip));
    vkLight = lerp(1.,clamp(.53+5.5*vaBase.r-1.24*vaHigh+2.2*(vaPack.r-.91)
                 +.30*bedTilt.x+.37*bedTilt.y+.20*field.w,.32,1.84),vkRise);
    vkLitter = lerp(vkLitter,vaBase*float3(.91,.88,.79),
                    vkRise*saturate(.32+3.2*vaHigh-.72*vkChip));
"""

# Break up the grass and moss boundary independently of stem visibility.
FLOOR = """
float vkMoss = smoothstep(.25,.78,vkFelt+.37*field.y+.44*bedTilt.x-.64*vaHigh*vaAmount);
float3 vkDuff = lerp(vkLitter,float3(.046,.066,.024),vkMoss);
float3 vkSoil = lerp(vkGrit,lerp(vkTurf,vkDuff,vkPeat),vkMat);
base = lerp(base,vkSoil*vkLight,vkEarth);
shade = lerp(shade,1.+.24*field.x+.17*field.y+.11*field.z,vkEarth);
float vkNap = vkMat*(.31+.46*vkPeat+.23*vkMoss);
rough = lerp(rough,clamp(.756+.12*vkNap+.061*field.z+.059*(1.-vkLight)
                         -.036*vkDamp,.58,.96),vkEarth);
slope *= 1.+vkEarth*(.13-.24*vkNap+.24*vaHigh*vaAmount);

// Keep broad dry fines distinct from sharp colluvial toes across mips.
// Blend through the original exposure instead of hardening the mesh edge.
float3 vkSpall = vkSilt*clamp(1.16+.62*field.x-.49*field.y+.39*bedTilt.x,.63,1.72);
base = lerp(base,vkSpall,vkSkirt);
"""

# Oxide follows open beds. Damp rock develops a muted skin on ledges,
# leaving exposed crowns, quartz and the inherited shadow-free cuts legible.
ROCK = """
    float vkLedge = smoothstep(.59,.91,vcN.z);
    float vkStain = saturate(.29*vkDamp+.42*vcSplit+.51*vkLedge-.49*vcCrown
                            +.26*vdField.y-.18*vdField.x);
    float3 vkStone = veSandstone*float3(.144,.096,.062)
                   + veSlate*float3(.069,.079,.087)+veQuartz*float3(.121,.119,.112);
    vkStone *= lerp(float3(.88,.94,1.),float3(1.16,1.03,.88),vcIron);
    vkStone = lerp(vkStone,float3(.059,.063,.042),vkStain*vkDamp*.62);
    vkStone += (vcColor-float3(.134,.130,.120))*.83;
    vcRockColor = lerp(vcRockColor,vkStone,vkMix);
    vcPack.g += vkMix*(.058*vkStain-.037*veQuartz*vcCrown);
"""

# The high crest of a chip carries the local rock rather than the fines.
CLAST = """
    float vkCap = vkMix*vcDryLand*veApron;
    float3 vkChipStone = vbBase*lerp(float3(1.,1.,1.),veMineral,.48);
    veStone = lerp(veStone,lerp(vkSpall,vkChipStone,.41+.59*vbHigh),vkCap);
"""


def derive(source):
    code = reviewed(source,BASE)
    for anchor,block in (
        ("float loose = strength", COVER),
        ("[branch] if (footprint<.035 && loose>0.)", STRAND),
        ("float2 vaDx = ddx(vaUV)", HABITAT),
        ("float vaGreen =", DETAIL),
        ("float reservoir = saturate(GroundWetness);", FLOOR),
        ("    vcRockColor = max(.022,", ROCK),
        ("    base = lerp(base,veStone,vbMix);", CLAST),
    ):
        code = replace_once(code,anchor,block+anchor)
    return code
