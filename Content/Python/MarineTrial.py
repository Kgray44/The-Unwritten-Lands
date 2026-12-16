"""Temporary cloud actor for comparison in a dedicated Unreal editor."""
import unreal as u


def add_layer(world):
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    assert not u.GameplayStatics.get_actor_of_class(world, u.VolumetricCloud)
    cloud = actors.spawn_actor_from_class(u.VolumetricCloud, u.Vector(0.,0.,0.))
    cloud.set_actor_label("Marine cloud layer")
    cloud.set_editor_property("tags",["WindwardCloud"])
    layer = cloud.get_component_by_class(u.VolumetricCloudComponent)
    for prop,value in (("layer_bottom_altitude",1.3),("layer_height",3.4),
                       ("view_sample_count_scale",.65),("shadow_view_sample_count_scale",.45)):
        layer.set_editor_property(prop,value)
    sun = u.GameplayStatics.get_actor_of_class(world,u.DirectionalLight)
    light = sun.get_component_by_class(u.DirectionalLightComponent)
    light.set_editor_property("cast_cloud_shadows", True)
    light.set_editor_property("cloud_shadow_strength",.42)
    light.set_editor_property("cloud_shadow_extent",18.)
    if "-CoastShadow" in u.SystemLibrary.get_command_line():
        light.set_editor_property("cloud_shadow_map_resolution_scale",.65)
    asset=u.load_asset("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst")
    assert asset
    mel=u.MaterialEditingLibrary
    for key in ("Layout_WindControls","CloudWind","Cloud_GlobalCoverage","Cloud_GlobalDensity"):
        u.log("GENESIS_CLOUD %s vector=%s scalar=%s" % (key,
              mel.get_material_instance_vector_parameter_value(asset,key),
              mel.get_material_instance_scalar_parameter_value(asset,key)))
    u.log(f"GENESIS_CLOUD layer={layer.get_editor_property('material')}")
    return cloud
