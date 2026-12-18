"""Author an independent fir variant. Save only the three new camera assets when explicitly requested."""
import unreal as u

mel=u.MaterialEditingLibrary
root="/Game/UnwrittenLands/Camera/"
environment="/Game/UnwrittenLands/Environment/"
names=("MPC_FirSightline","M_FirSightline","MI_FirSightline")
pins=("GazeOrigin","GazeSubject")
needle="CanopyCoverage = saturate(.5+max(axis-.29,min(edge,lerp(.19,gap,fine))));"
# The ordinary shadow, trunk, wind deformation and distant silhouette stay intact.
# Only the main eye's line segment can affect the close needle cards.
mask="""
    float3 eyeDelta = GazeOrigin.xyz-GazeEye.xyz;
    float3 toCard = GazePoint.xyz-GazeEye.xyz;
    [branch] if (GazeOrigin.w*GazePass>0. && dot(eyeDelta,eyeDelta)<4.
        && dot(toCard,toCard)<490000. && View.RenderingReflectionCaptureMask<.5
        && View.RealTimeReflectionCapture<.5)
    {
        float3 axisToBody = GazeSubject.xyz-GazeEye.xyz;
        float depth = dot(axisToBody,toCard)/max(1.,dot(axisToBody,axisToBody));
        float radius = lerp(5.,46.,saturate(depth));
        float centre = length(toCard-depth*axisToBody);
        float feather = 1.-smoothstep(.51*radius,radius,centre);
        float between = smoothstep(-.02,.02,depth)*(1.-smoothstep(.97,1.06,depth));
        CanopyCoverage *= 1.-feather*between*saturate(GazeOrigin.w);
    }
"""


def load():
    assets=[u.load_asset(root+name) for name in names]
    collection,master,instance=assets
    assert isinstance(collection,u.MaterialParameterCollection)
    assert isinstance(master,u.Material) and instance.get_editor_property("parent")==master
    assert mel.has_material_usage(instance,u.MaterialUsage.MATUSAGE_NANITE)
    params=collection.get_editor_property("vector_parameters")
    assert [str(p.get_editor_property("parameter_name")) for p in params]==list(pins)
    assert all(p.get_editor_property("default_value").a==0. for p in params)
    code=mel.get_material_property_input_node(master,u.MaterialProperty.MP_BASE_COLOR).get_editor_property("code")
    assert code.replace("\r\n","\n").count(mask)==1
    return collection,instance


def build(original,save=False):
    assert isinstance(original,u.MaterialInstanceConstant)
    assert original==u.load_asset(environment+"MI_NaniteNeedles")
    base=original.get_editor_property("parent")
    assert base==u.load_asset(environment+"M_NeedleSprays")
    source=mel.get_material_property_input_node(base,u.MaterialProperty.MP_BASE_COLOR)
    code=source.get_editor_property("code")
    assert code.count(needle)==1 and "GazeOrigin" not in code
    assert code.index("if (Palette.g > Palette.r)")<code.index(needle)<code.index("Seamed trunk")
    assert not any(u.EditorAssetLibrary.does_asset_exist(root+n) for n in names)
    tools=u.AssetToolsHelpers.get_asset_tools()
    folder=root.rstrip("/")
    collection=tools.create_asset(names[0],folder,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew())
    assert collection
    vectors=[]
    for key in pins:
        p=u.CollectionVectorParameter()
        p.set_editor_property("parameter_name",key)
        p.set_editor_property("default_value",u.LinearColor(0.,0.,0.,0.))
        vectors.append(p)
    collection.set_editor_property("vector_parameters",vectors)

    master=tools.duplicate_asset(names[1],folder,base)
    assert master and master!=base
    surface=mel.get_material_property_input_node(master,u.MaterialProperty.MP_BASE_COLOR)
    assert surface and surface!=source and surface.get_editor_property("code")==code

    def node(kind,**props):
        n=mel.create_material_expression(master,kind)
        for k,v in props.items():
            n.set_editor_property(k,v)
        return n

    switch=node(u.MaterialExpressionShadowReplace)
    for name,value in (("Default",1.),("Shadow",0.)):
        assert mel.connect_material_expressions(node(u.MaterialExpressionConstant,r=value),"",switch,name)
    nodes={"GazeEye":node(u.MaterialExpressionCameraPositionWS),
           "GazePoint":node(u.MaterialExpressionWorldPosition),"GazePass":switch}
    for key in pins:
        nodes[key]=node(u.MaterialExpressionCollectionParameter,collection=collection,parameter_name=key)
    for key,n in nodes.items():
        mel.add_custom_input(surface,key)
        assert mel.connect_material_expressions(n,"",surface,key)
    surface.set_editor_property("code",code.replace(needle,needle+mask))
    mel.layout_material_expressions(master)
    errors=mel.recompile_material(master)
    assert not errors,errors
    instance=tools.duplicate_asset(names[2],folder,original)
    assert instance and instance!=original
    mel.set_material_instance_parent(instance,master)
    mel.update_material_instance(instance)
    assert mel.has_material_usage(instance,u.MaterialUsage.MATUSAGE_NANITE)
    assert original.get_editor_property("parent")==base and source.get_editor_property("code")==code
    for entity,key in zip((collection,master,instance),names):
        assert entity.get_path_name()==root+key+"."+key
    if save:
        for entity in (collection,master,instance):
            assert u.EditorAssetLibrary.save_loaded_asset(entity,False)
    return collection,instance
