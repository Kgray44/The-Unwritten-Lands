"""Editor experiment for irregular wavelet direction over wind-aligned ripples."""

CROSS = """
// Short crossed seas can arrive obliquely from either side of the prevailing wind.
// Shape their energy with the local eddy and crest state, keeping true swell unchanged.
float4 obliqueK=float4(1.173,1.971,3.482,5.259);
float4 obliqueX=float4(.378,.558,.234,.791);
float4 obliqueY=float4(-.926,.830,.972,-.612);
float2 bent=uv-.18*drift+float2(-wfWarp.y,wfWarp.x)*.78;
float4 oblique=obliqueK*(obliqueX*bent.x+obliqueY*bent.y)
              -sqrt(9.81*obliqueK)*t+float4(4.321,2.206,.841,5.677);
oblique+=float4(wfShear,wfShiver,-wfShear,-wfShiver)*float4(1.17,1.37,.72,1.68);
float4 packet=clamp(.94+float4(-wfShear,wfShear,wfShiver,-wfShiver)*.85,.25,1.62);
float4 exposed=1.-smoothstep(.38,1.82,fwidth(oblique));
float4 slopes=cos(oblique)*packet*exposed*float4(.033,.027,.021,.012);
float2 crossed=dir*dot(slopes,obliqueX)+across*dot(slopes,obliqueY);
windSea=lerp(windSea,windSea*.79+crossed*.74,saturate(CrossChop));
"""

def transform(code):
    edits=(
        ("float lift = (",CROSS+"\nfloat lift = ("),
        ("float2 wet = uv + wfWarp*.39", """// Break grid-aligned ripples into patches, also away from the storm peak.
    float2 skew = float2(wfShiver + .54*wfShear,.61*wfShear - .47*wfShiver);
    float2 wet = uv + skew*saturate(CrossChop)*.33 + wfWarp*.39"""),
        ("float2 windSlope = axis*grad.x + side*(0.51*grad.y);", """
    float2 windSlope=axis*grad.x+side*(.51*grad.y);
    float2 perpendicular=float2(-windSlope.y,windSlope.x);
    float shear=(.47*wfShear+.39*wfShiver)*saturate(CrossChop);
    windSlope=(windSlope+perpendicular*shear)*rsqrt(1.+shear*shear);"""),
        ("float torn = saturate(.18 + .78*lace + .54*streak + .23*(patches.z-.5));", """
float torn = saturate(.18 + .78*lace + .54*streak + .23*(patches.z-.5));
float breakCell=smoothstep(.22,.75,field+.18*wfShear+.11*wfShiver);
torn *= lerp(1.,.18+1.17*breakCell,saturate(CrossChop));""")
    )
    for token,replacement in edits:
        if code.count(token)!=1:
            raise RuntimeError("Review sea input "+token)
        code=code.replace(token,replacement)
    return code


def create_cross_sea():
    import unreal as u
    from Spindrift import assets, tools, finish
    from CoastMaterials import ROOT, MEL
    name="M_CrossSea"
    if not assets.does_asset_exist(ROOT+"/"+name):
        old=assets.load_asset(ROOT+"/M_WildSea")
        prop=u.MaterialProperty.MP_BASE_COLOR
        base=MEL.get_material_property_input_node(old,prop)
        code=transform(base.get_editor_property("code"))
        master=tools.duplicate_asset(name,ROOT,old)
        assert master and master!=old
        surface=MEL.get_material_property_input_node(master,prop)
        assert surface and surface!=base
        param=MEL.create_material_expression(master,u.MaterialExpressionScalarParameter)
        param.set_editor_property("parameter_name","CrossChop")
        param.set_editor_property("group","Wind Sea")
        param.set_editor_property("default_value",1.)
        MEL.add_custom_input(surface,"CrossChop")
        assert MEL.connect_material_expressions(param,"",surface,"CrossChop")
        surface.set_editor_property("code",code)
        finish(master)
    master=assets.load_asset(ROOT+"/"+name)
    name="MI_CrossSea"
    if not assets.does_asset_exist(ROOT+"/"+name):
        original=assets.load_asset(ROOT+"/MI_WildSea")
        child=tools.duplicate_asset(name,ROOT,original)
        assert child and child!=original
        MEL.set_material_instance_parent(child,master)
        MEL.update_material_instance(child)
        assert assets.save_loaded_asset(child,False)
    return assets.load_asset(ROOT+"/"+name)
