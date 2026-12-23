"""Unreal Python wrappers can be live. Snapshot all raw base properties without mutation."""
import re

def primitive(value):
    if isinstance(value,(str,bool,int,float)) or value is None:return value
    return re.sub(r' \(0x[0-9A-Fa-f]+\)','',str(value))

# Exact installed UE5.9 FMaterialInstanceBasePropertyOverrides schema. UE
# reflection names vary around boolean prefixes, so every native field must
# map to one readable alias; none may silently disappear.
FIELDS={
 'override_opacity_mask_clip_value':('bOverride_OpacityMaskClipValue',),
 'override_blend_mode':('bOverride_BlendMode',),
 'override_shading_model':('bOverride_ShadingModel',),
 'override_dithered_lod_transition':('bOverride_DitheredLODTransition',),
 'override_cast_dynamic_shadow_as_masked':('bOverride_CastDynamicShadowAsMasked',),
 'override_two_sided':('bOverride_TwoSided',),
 'override_is_thin_surface':('override_b_is_thin_surface','bOverride_bIsThinSurface'),
 'override_output_translucent_velocity':('bOverride_OutputTranslucentVelocity',),
 'override_has_pixel_animation':('override_b_has_pixel_animation','bOverride_bHasPixelAnimation'),
 'override_enable_tessellation':('override_b_enable_tessellation','bOverride_bEnableTessellation'),
 'override_displacement_scaling':('bOverride_DisplacementScaling',),
 'override_enable_displacement_fade':('override_b_enable_displacement_fade','bOverride_bEnableDisplacementFade'),
 'override_displacement_fade_range':('bOverride_DisplacementFadeRange',),
 'override_max_world_position_offset_displacement':('bOverride_MaxWorldPositionOffsetDisplacement',),
 'override_compatible_with_lumen_card_sharing':('bOverride_CompatibleWithLumenCardSharing',),
 'override_usage_flags':('b_override_usage_flags','bOverride_UsageFlags'),
 'two_sided':('TwoSided',),
 'is_thin_surface':('b_is_thin_surface','bIsThinSurface'),
 'dithered_lod_transition':('DitheredLODTransition',),
 'cast_dynamic_shadow_as_masked':('bCastDynamicShadowAsMasked',),
 'output_translucent_velocity':('bOutputTranslucentVelocity',),
 'has_pixel_animation':('bHasPixelAnimation',),
 'enable_tessellation':('bEnableTessellation',),
 'enable_displacement_fade':('bEnableDisplacementFade',),
 'compatible_with_lumen_card_sharing':('bCompatibleWithLumenCardSharing',),
 'blend_mode':('BlendMode',),
 'shading_model':('ShadingModel',),
 'opacity_mask_clip_value':('OpacityMaskClipValue',),
 'displacement_scaling':('DisplacementScaling',),
 'displacement_fade_range':('DisplacementFadeRange',),
 'max_world_position_offset_displacement':('MaxWorldPositionOffsetDisplacement',),
 'usage_flags':('UsageFlags',),
}

def property_value(struct,name,*aliases):
    for candidate in (name,*aliases):
        try:return struct.get_editor_property(candidate)
        except Exception:pass
    raise AssertionError(('Missing native property',name,aliases))

def base_snapshot(mat):
    struct=mat.get_editor_property('base_property_overrides')
    values={}
    for name,aliases in FIELDS.items():
        value=property_value(struct,name,*aliases)
        if name=='displacement_scaling':
            value={k:primitive(property_value(value,k,k.capitalize())) for k in ('magnitude','center')}
        elif name=='displacement_fade_range':
            value={k:primitive(property_value(value,k,alias)) for k,alias in (('start_size_pixels','StartSizePixels'),('end_size_pixels','EndSizePixels'))}
        else:value=primitive(value)
        values[name]=value
    return values
def unrelated(snapshot):
    return {k:v for k,v in snapshot.items() if k not in ('blend_mode','override_blend_mode')}

def effective_surface(mat,lib):
    values={}
    for kind,names,value in (('scalar',lib.get_scalar_parameter_names,lib.get_material_instance_scalar_parameter_value),
            ('vector',lib.get_vector_parameter_names,lib.get_material_instance_vector_parameter_value),
            ('texture',lib.get_texture_parameter_names,lib.get_material_instance_texture_parameter_value),
            ('static_switch',lib.get_static_switch_parameter_names,lib.get_material_instance_static_switch_parameter_value)):
        data={}
        for name in names(mat):
            v=value(mat,name)
            if kind=='vector':v=[v.r,v.g,v.b,v.a]
            elif kind=='texture':v=v.get_path_name() if v else None
            data[str(name)]=v
        values[kind]=data
    return values

def effective_base(mat,name,u):
    while isinstance(mat,u.MaterialInstanceConstant):
        overrides=mat.get_editor_property('base_property_overrides')
        if overrides.get_editor_property('override_'+name):return overrides.get_editor_property(name)
        mat=mat.get_editor_property('parent');assert mat
    assert isinstance(mat,u.Material)
    return mat.get_editor_property(name)

def assert_pair(source,target,u,lib,opaque):
    assert isinstance(source,u.MaterialInstanceConstant) and isinstance(target,u.MaterialInstanceConstant)
    assert source.get_editor_property('parent')==target.get_editor_property('parent')
    source_snapshot,target_snapshot=base_snapshot(source),base_snapshot(target)
    assert unrelated(source_snapshot)==unrelated(target_snapshot),(source_snapshot,target_snapshot)
    assert not bool(source_snapshot['override_blend_mode'])
    assert effective_base(source,'blend_mode',u)==u.BlendMode.BLEND_TRANSLUCENT
    raw=target.get_editor_property('base_property_overrides')
    assert bool(raw.get_editor_property('override_blend_mode'))==opaque
    assert raw.get_editor_property('blend_mode')==(u.BlendMode.BLEND_OPAQUE if opaque else u.BlendMode.BLEND_TRANSLUCENT)
    assert effective_base(target,'blend_mode',u)==(u.BlendMode.BLEND_OPAQUE if opaque else u.BlendMode.BLEND_TRANSLUCENT)
    assert bool(effective_base(source,'two_sided',u)) and effective_base(target,'two_sided',u)==effective_base(source,'two_sided',u)
    assert effective_base(target,'shading_model',u)==effective_base(source,'shading_model',u)
    assert effective_surface(source,lib)==effective_surface(target,lib)
    usage=u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES;nanite=u.MaterialUsage.MATUSAGE_NANITE
    assert lib.has_material_usage(source,usage) and lib.has_material_usage(target,usage)
    assert lib.has_material_usage(source,nanite)==lib.has_material_usage(target,nanite)
    return source_snapshot,target_snapshot
