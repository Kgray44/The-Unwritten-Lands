"""Derive one editable Wildwood river from the installed outlet in a private project."""
from hashlib import sha256
from pathlib import Path
import json
import shutil

ROOT = Path(__file__).resolve().parents[2]
INPUT = Path("Content/UnwrittenLands/Environment/M_RiverOutlet.uasset")
ORIGINAL = "d201eff9926d2000ab6f883f48d8b4f57110a2f4dd9c9b2636a096317c018738"
CODE = "88c4bf1f76775f88c8a29e63ca0e020d021c2f111e6bc80a3f0513fcc5c598a5"
DEST = "/Game/UnwrittenLands/Verdant/Water"
PROJECT = ROOT/"Local"/"Freshwater118"

# A visual approximation. Carry depth beyond the old 11 cm colour clamp.
# Use signed velocity and wind already phased by the original material.
BREAKUP = """
float riverMix = saturate(ClearReach)*smoothstep(.69,1.45,-ChannelUV.x)*step(.00001,RiverJet.b);
float riverDepth = max(0.,BedData.x)+.03*saturate(Runoff)*water;
float gravel = saturate(BedData.y);
float curlEnergy = saturate(.82*shear+rockHit);
float depthRun = smoothstep(.03,.095,riverDepth)*(1.-smoothstep(.14,.47,riverDepth));
float riffleEnergy = depthRun*smoothstep(.28,1.38,speed*abs(Drift));
float aeration = saturate(.86*riffleEnergy+curlEnergy);
float pocket = (1.-aeration)*(1.-smoothstep(.09,.78,speed*abs(Drift)));
float fractures = lerp(flecks,ribbons,ribbonDetail);
float whiteCaps = (fractures+.44*traces)*aeration*smoothstep(.02,.095,riverDepth);
// Restrict new foam to broken runs and rock boils. The existing rain,
// animal, limb and wake layers are applied after this edit.
foam = lerp(foam,foam*(.12+.88*aeration)+WhiteWater*.34*whiteCaps,riverMix);
slope *= lerp(1.,.84+.53*riffleEnergy-.37*pocket,riverMix);
"""
LIGHT = """
// The volume is still Single Layer Water with the original absorption,
// scattering, phase and bottom illumination. This adjusts only the film.
float through = 1.-exp2(-2.45*riverDepth);
float silt = saturate(Runoff)*(.18+.54*gravel+.28*curlEnergy);
float3 clearHue = lerp(float3(.054,.080,.058),float3(.009,.047,.051),through);
float3 film = lerp(clearHue,float3(.117,.087,.046),.65*silt);
float waterMask = smoothstep(.0,.035,riverDepth);
float veil = .023+waterMask*(.116*through+.094*silt);
float brokenGloss = clamp(baseRough+.082*aeration-.044*pocket,.058,.31);
SurfaceRough=saturate(lerp(baseRough,brokenGloss,riverMix)+.34*foam+.061*rain-.093*sparkle);
SurfaceOpacity=saturate(lerp(.10+.13*water,veil,riverMix)+foam*.71+.31*sparkle);
return lerp(lerp(float3(.023,.081,.083),film,riverMix)*saturate(ClearFilmDiffuse),
            float3(.72,.79,.76),saturate(foam+.56*sparkle));
"""


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def derive(source):
    text = source.replace("\r","")
    require(sha256(text.encode()).hexdigest()==CODE,"review the changed river graph")
    before = "// Follow the same folded, advected packets"
    after = "SurfaceRough=saturate(baseRough"
    require(text.count(before)==text.count(after)==1,"breakup and optics boundaries")
    return text.split(after)[0].replace(before, BREAKUP+before)+LIGHT


def source(file):
    raw = file.read_bytes()
    require(sha256(raw).hexdigest()==ORIGINAL,"river source changed or not hydrated")
    return next(x.decode() for x in raw.split(b"\0") if b"SurfaceOpacity =" in x)


# Independently authored follow-up. Keep the original master and the first
# depth experiment available as matched controls. All frequencies are rad/m.
PACKET = """
    // Short crossing facets travel in the same advected packet as g.
    // Modulate at the longer crest scale to avoid a standing interference grid.
    float2 chopPhase=float2(dot(q,float2(66.1,38.2)),dot(q,float2(-35.9,95.4)))
                     +float2(1.6*bend.x+riffle,1.3*bend.y-.87*g);
    float2 filtered=1.-smoothstep(float2(.009,.006),float2(.028,.021),footprint.xx);
    float2 chop=sin(chopPhase)*filtered;
    chips+=w*(.58*chop.x+.42*chop.y)*(.72+.28*crestPatch);
    bore+=w*crestPatch*smoothstep(.12,.86,.63*chop.x-.38*chop.y+.25*lineMask);
"""

RAPIDS = """
// Froude-like ratio from the signed, fitted film. This is an appearance
// signal only. Never change gameplay depth, displacement or transport.
float speedSq=dot(flow,flow)*Drift*Drift;
float supercritical=smoothstep(.64,2.56,speedSq/(9.81*max(.035,riverDepth)));
float brokenRun=supercritical*smoothstep(.03,.11,riverDepth)*(1.-smoothstep(.30,.50,riverDepth));
float impactBand=smoothstep(.015,.52,rockHit);
float tumbling=riverMix*saturate(.78*brokenRun+.51*shear+.94*impactBand)*smoothstep(.018,.064,riverDepth);
float rolling=tumbling*Relief*chips;
slope+=rolling*(.23*side+.13*dir);
// Only the crest of a breaking tongue whitens. A deflected or reversed
// patch can keep a ragged rim even near a slow upstream stagnation point.
float crestLine=smoothstep(.06,.46,bore+.22*ribbons+.11*traces);
foam+=WhiteWater*tumbling*(.54*crestLine+impactBand*(.095+.34*flecks+.32*traces));
"""

# Transfer unresolved subpixel slope into roughness instead of bright
# moving aliasing. The old glints, tide, rain and wake remain downstream.
GLOSS = """
float unresolved=smoothstep(.006,.032,footprint);
float frosted=tumbling*(.088+.048*unresolved+.044*abs(chips));
brokenGloss=min(.46,brokenGloss+frosted);
"""

def broken(source):
    body=derive(source)
    def inject(marker, chunk):
        nonlocal body
        require(body.count(marker)==1,marker)
        body=body.replace(marker,chunk+marker)
    inject("float ribbons = 0.;","float chips=0.,bore=0.;\n")
    inject("    ribbons += w*crestPatch",PACKET)
    inject("// Follow the same folded, advected packets",RAPIDS)
    inject("SurfaceRough=saturate(lerp(baseRough",GLOSS)
    return body


# River C showed regular crossed highlights at 12-17 pixels. Advect a
# continuous random slope vector in the same two packets as the foam.
# The cubic interpolation and packet envelope are both C1 at resets.
FACETS = """
    float2 tile=float2(dot(q,float2(14.34,8.17)),dot(q,float2(-8.17,14.34)));
    tile+=.37*float2(g-.46*riffle,bend.y+riffle);
    int2 cell=int2(floor(tile));
    float2 tCell=frac(tile);
    float2 sCell=tCell*tCell*(3.-2.*tCell);
    uint baseHash=asuint(cell.x)*0x9e3779b9u+asuint(cell.y)*0x85ebca6bu+bits;
    uint4 keys=baseHash+uint4(0u,0x9e3779b9u,0x85ebca6bu,0x24234424u);
    keys=(keys^(keys>>16u))*0x7feb352du;
    keys=(keys^(keys>>15u))*0x846ca68bu;
    keys^=keys>>16u;
    float4 weights=float4(1.-sCell.x,sCell.x,1.-sCell.x,sCell.x)
        *float4(1.-sCell.y,1.-sCell.y,sCell.y,sCell.y);
    float2 facet=float2(dot(weights,float4(keys&65535u)),dot(weights,float4(keys>>16u)))*(2./65535.)-1.;
    // Transfer unresolved facets to roughness downstream.
    float attenuation=1.-smoothstep(.009,.035,footprint);
    ripple+=w*attenuation*facet*(.72+.28*crestPatch);
    bore+=w*attenuation*crestPatch*smoothstep(.12,.86,.63*facet.x-.38*facet.y+.25*lineMask);
"""

def riffle(source):
    text=broken(source)
    for old,new in (
        (PACKET,FACETS),
        ("float chips=0.,bore=0.;","float2 ripple=0.; float bore=0.;"),
        ("float rolling=tumbling*Relief*chips;\nslope+=rolling*(.23*side+.13*dir);",
         """float rolling=tumbling*Relief*smoothstep(.25,1.35,speed*abs(Drift));
slope+=rolling*(.19*ripple.x*side+.115*ripple.y*dir);"""),
        (".044*abs(chips)",".044*length(ripple)"),
        ("brokenGloss=min(.46,brokenGloss+frosted);",
         """// The sheltered surface still receives the shared wind. Preserve
// clear gravel under the calmer pools and avoid a broad white glare.
float shelterFilm=(1.-smoothstep(.24,.91,speed*abs(Drift)))*waterMask;
brokenGloss=min(.46,brokenGloss+frosted*(1.-.86*shelterFilm)+.022*shelterFilm);""")):
        require(text.count(old)==1,old)
        text=text.replace(old,new)
    return text


def shoals(source):
    # Calm reaches retain the Freshwater response. A stagnation patch can
    # still break against the upstream face of a surveyed obstacle.
    body=riffle(source)
    for old,new in (
        ("float tumbling=riverMix*", """// BedData.x is the signed river depth before the runoff visual.
float mobile=smoothstep(.22,.76,speed*abs(Drift));
float shallowRun=mobile*smoothstep(.12,.72,speedSq/(9.81*max(.035,riverDepth)));
float activeReach=max(impactBand,shallowRun);
float tumbling=riverMix*activeReach*"""),
        ("+.022*shelterFilm", "+.022*shelterFilm*activeReach"),
    ):
        require(body.count(old)==1,old)
        body=body.replace(old,new)
    return body


# Only the inland pixel film changes. Drift includes the velocity unit
# used to pack the vertex colours. Retain the original outlet response.
POOL = """
// Smooth wind-driven capillaries in a slow reach, carried by the existing
// packets. Even a stagnant cell can have a windward and a sheltered side.
float breeze=saturate(length(wind)/12.);
float2 axis=wind*rsqrt(.25+dot(wind,wind));
float2 acrossWind=float2(-axis.y,axis.x);
float poolCover=riverMix*(1.-smoothstep(.26,1.38,speed*abs(Drift)))
    *(1.-impactBand)*(1.-.75*shear)*smoothstep(.018,.14,riverDepth);
float2 windFacet=axis*ripple.x+.52*acrossWind*ripple.y;
slope+=Relief*poolCover*breeze*.074*windFacet;
"""

POOL_LIGHT = """
// Use a bounded optical path through the shallow film. Keep the inherited
// Single Layer Water volume and never modify the underlying depth.
// Slope variance increases the square of the microfacet width. In UE
// roughness units this combines in fourth powers, preserving rough foam.
float opticalPath=riverDepth*min(1.32,rsqrt(.43+.57*Parameters.CameraVector.z*Parameters.CameraVector.z));
float veilDepth=1.-exp2(-2.45*opticalPath);
veil+=waterMask*(.116*(veilDepth-through)+.054*veilDepth*(1.-aeration));
float width2=brokenGloss*brokenGloss;
float capillary2=.027+.047*breeze+.024*unresolved;
brokenGloss=sqrt(sqrt(width2*width2+poolCover*capillary2*capillary2));
"""

def brook(source):
    body=shoals(source)
    for old,new in (
        ("float swift = smoothstep(.45,1.85,speed);",
         """float inlandSpeed=lerp(speed,speed*abs(Drift),
    saturate(ClearReach)*smoothstep(.69,1.45,-ChannelUV.x)*step(.00001,RiverJet.b));
float swift = smoothstep(.45,1.85,inlandSpeed);"""),
        ("// Follow the same folded, advected packets", POOL+"// Follow the same folded, advected packets"),
        ("SurfaceRough=saturate(lerp(baseRough", POOL_LIGHT+"SurfaceRough=saturate(lerp(baseRough"),
    ):
        require(body.count(old)==1,old)
        body=body.replace(old,new)
    return body


# Brook spread a saturated reflection over a large part of the gravel.
# Account once for the slope already represented by the advected facets.
# Only transfer lost variance from a filtered packet to the microfacet lobe.
TRANSFER = """
float visibleBand=1.-smoothstep(.009,.035,footprint);
float capillaryRms=.074*.32*breeze*saturate(Relief);
float lostVariance=capillaryRms*capillaryRms*(1.-visibleBand*visibleBand);
brokenGloss=sqrt(sqrt(width2*width2+poolCover*poolCover*lostVariance));
"""


def capillary(source):
    text=brook(source)
    old="""float capillary2=.027+.047*breeze+.024*unresolved;
brokenGloss=sqrt(sqrt(width2*width2+poolCover*capillary2*capillary2));"""
    require(text.count(old)==1 and text.count("float attenuation=1.-smoothstep(.009,.035,footprint);")==1,
            "mismatched filtered band")
    return text.replace(old,TRANSFER)


# Only transfer the riffle response to shallow, fast inland flow. The
# optical return, shimmer, wake and tidal blend stay with the outlet.
RUN = """
float runSpeed=speed*abs(Drift);
float head=runSpeed*runSpeed/(9.81*max(.035,riverDepth));
riverMix*=smoothstep(.50,1.22,runSpeed)*smoothstep(.27,.95,head)
    *smoothstep(.018,.080,riverDepth)*(1.-smoothstep(.30,.50,riverDepth));
float swift=smoothstep(.45,1.85,lerp(speed,runSpeed,riverMix));
"""


def white_run(source):
    body=shoals(source)
    setup=BREAKUP.split("float gravel")[0]
    marker="float swift = smoothstep(.45,1.85,speed);"
    require(body.count(setup)==body.count(marker)==1,"run boundary")
    body=body.replace(setup,"").replace(marker,setup+RUN)
    # Keep the original colour, volume and surface opacity. Use the
    # authored roughness response only where the run is actually active.
    before,tail=body.split("float through =")
    rough="float brokenGloss ="
    roughness=rough+tail.split(rough)[1].split("SurfaceOpacity=")[0]
    src=source.replace("\r","")
    mask="float waterMask =" + tail.split("float waterMask =")[1].split("float veil =")[0]
    return before+mask+roughness+src[src.index("SurfaceOpacity = saturate(.10"):]


# The low glide over reach 44 revealed loops at crossings of the two
# folded bands. Use one-sided crests and fragments of the existing
# advected facets. Keep rock wakes and the quiet, distant and tidal film.
SPINDRIFT = """
    // Two samples of the cross-current envelope, separated along the
    // local flow. Average analytically without extra texture or noise reads.
    float2 lanePhase=bands+.64*g+.38*facet.y;
    float lane=dot(sin(lanePhase),cos(.063*along));
    float fray=smoothstep(-.23,.46,facet.x-.47*facet.y+.22*riffle);
    float spill=smoothstep(.14,.91,lane+.24*facet.x);
    float collapse=1.-smoothstep(.54,.96,phase);
    flakes+=w*crestPatch*fray*(.11+.89*spill)*(.35+.65*collapse);
"""
FRAY = """
// Fade out before the advected facets become subpixel. Bank foam,
// footfalls, storm, rain and the wake of a rock remain independent.
float fragment=riverMix*(1.-impactBand)*(1.-smoothstep(.005,.023,footprint));
float strandFoam=WhiteWater*tumbling*(1.36*flakes+.19*bore+.045*traces);
foam=lerp(foam,strandFoam,.86*fragment);
"""


def spindrift(source):
    body=white_run(source)
    for marker,chunk in (("float ribbons = 0.;","float flakes=0.;\n"),
                         ("    ribbons += w*crestPatch",SPINDRIFT),
                         ("// Follow the same folded, advected packets",FRAY)):
        require(body.count(marker)==1,marker)
        body=body.replace(marker,chunk+marker)
    return body


# Retain the one-sided, advected breaks. Give the weakest parts of an
# active crest a little more contrast, independently of wake or rain.
def crests(source):
    body=spindrift(source)
    marker="(.11+.89*spill)"
    require(body.count(marker)==1 and "CrestFill" not in body,"single crest envelope")
    return body.replace(marker,"lerp(saturate(CrestFill),1.,spill)")


def variant(current,irregular,shoal=False,wind=False,transfer=False,run=False,fray=False,crest=False):
    require(sum(map(bool,(current,irregular,shoal,wind,transfer,run,fray,crest)))<=1,"choose one current treatment")
    if crest:
        return PROJECT.with_name("Crests129"),crests,"M_RiffleCrests"
    if fray:
        return PROJECT.with_name("Spindrift128"),spindrift,"M_RiffleSpray"
    if run:
        return PROJECT.with_name("WhiteRun127"),white_run,"M_WhiteRun"
    if transfer:
        return PROJECT.with_name("Capillary127"),capillary,"M_Capillary"
    if wind:
        return PROJECT.with_name("Brook127"),brook,"M_Brook"
    if shoal:
        return PROJECT.with_name("Shoals123"),shoals,"M_Shoals"
    if irregular:
        return PROJECT.with_name("Riffle121"),riffle,"M_Riffle"
    if current:
        return PROJECT.with_name("Current119"),broken,"M_BrokenCurrent"
    return PROJECT,derive,"M_Freshwater"


def stage(current=False,irregular=False,shoal=False,wind=False,transfer=False,run=False,fray=False,crest=False):
    project,expression,_=variant(current,irregular,shoal,wind,transfer,run,fray,crest)
    expression(source(ROOT/INPUT))
    project.mkdir()
    (project/INPUT.parent).mkdir(parents=True)
    shutil.copyfile(ROOT/INPUT,project/INPUT)
    (project/"Config").mkdir()
    (project/"Config/DefaultEngine.ini").write_text(
        "[/Script/EngineSettings.GameMapsSettings]\nEditorStartupMap=/Engine/Maps/Entry\nGameDefaultMap=/Engine/Maps/Entry\n")
    (project/"Freshwater.uproject").write_text(json.dumps({
        "FileVersion":3,"EngineAssociation":"5.9",
        "Plugins":[{"Name":k,"Enabled":True} for k in ("PythonScriptPlugin","EditorScriptingUtilities")]}))


def author(u):
    import os
    args=set(u.SystemLibrary.get_command_line().split())
    project,expression,name=variant("-BrokenCurrent" in args,"-RiffleWater" in args,"-ShoalWater" in args,"-BrookWater" in args,"-CapillaryWater" in args,"-WhiteRunWater" in args,"-SpindriftWater" in args,"-CrestWater" in args)
    require({"-unattended","-RenderOffscreen","-AuthorFreshwater"}<=args and
            os.getenv("UNWRITTEN_REVIEW_YIELD"),"use bounded authoring lease")
    require(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()==project.resolve(),
            "private project only")
    expected=expression(source(project/INPUT))
    edit=u.MaterialEditingLibrary
    assets=u.EditorAssetLibrary
    require(not assets.does_asset_exist(DEST+"/"+name),"refuse existing asset")
    original=assets.load_asset("/Game/UnwrittenLands/Environment/M_RiverOutlet")
    require(original and original.get_editor_property("shading_model")==u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER,
            "single layer water required")
    mat=u.AssetToolsHelpers.get_asset_tools().duplicate_asset(name,DEST,original)
    prop=u.MaterialProperty
    node=edit.get_material_property_input_node(mat,prop.MP_BASE_COLOR)
    require(node!=edit.get_material_property_input_node(original,prop.MP_BASE_COLOR) and
            expression(node.get_editor_property("code"))==expected,"new graph")
    controls=[("BedData",u.MaterialExpressionTextureCoordinate),("ClearReach",u.MaterialExpressionScalarParameter)]
    if expression is crests:
        controls.append(("CrestFill",u.MaterialExpressionScalarParameter))
    for key,kind in controls:
        expr=edit.create_material_expression(mat,kind)
        if key=="BedData":
            expr.set_editor_property("coordinate_index",2)
        else:
            expr.set_editor_property("parameter_name",key)
            expr.set_editor_property("default_value",.25 if key=="CrestFill" else 1.)
            expr.set_editor_property("group","Creek")
        edit.add_custom_input(node,key)
        require(edit.connect_material_expressions(expr,"",node,key),key)
    node.set_editor_property("code",expected)
    node.set_editor_property("description","Pool clarity and broken gravel riffles")
    edit.layout_material_expressions(mat)
    errors=edit.recompile_material(mat)
    require(not errors,str(errors))
    require(assets.save_loaded_asset(mat,False),"save failed")
    u.log("FRESHWATER_AUTHORED "+sha256(expected.encode()).hexdigest())


if __name__=="__main__":
    import sys
    if sys.argv[1:] in (["--stage"],["--stage-current"],["--stage-riffle"],["--stage-shoals"],["--stage-brook"],["--stage-capillary"],["--stage-run"],["--stage-spindrift"],["--stage-crests"]):
        stage(sys.argv[1]=="--stage-current",sys.argv[1]=="--stage-riffle",sys.argv[1]=="--stage-shoals",sys.argv[1]=="--stage-brook",sys.argv[1]=="--stage-capillary",sys.argv[1]=="--stage-run",sys.argv[1]=="--stage-spindrift",sys.argv[1]=="--stage-crests")
    else:
        import unreal
        author(unreal)
