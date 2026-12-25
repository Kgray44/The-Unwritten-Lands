"""Evidence decision boundary. Native metadata is not optical or release proof."""
import math,re
def req(ok,msg):
    if not ok:raise ValueError(msg)
def sha(value):return isinstance(value,str) and re.fullmatch('[a-f0-9]{64}',value) is not None
def inventory(doc):
    req(doc['status']=='PRIVATE_VENDOR_GRASS_NATIVE_INVENTORY_PENDING_ROOT_AND_RENDER' and doc['source_unchanged'] is True and not any(doc[k] for k in ('root_roster_verified','rendered_motion','visual_acceptance','release_eligible','publication_authority')),'source-only native inventory boundary')
    req(sha(doc['admission_sha256']) and sha(doc['content_manifest_sha256']) and doc['meshes'] and doc['materials'] and doc['dependency_edges'],'exact native closure')
    rows={}
    for key,m in doc['meshes'].items():
        req(key.startswith('/Game/') and m['path'].split('.',1)[0]==key and len(m['dimensions_cm'])==3 and all(math.isfinite(x) and x>0 for x in m['dimensions_cm']),'actual native bounds')
        req(m['native_lods'] and all(x['triangles']>0 and x['uv_channels']>=1 for x in m['native_lods']) and m['materials'] and all(x['material'] in doc['materials'] for x in m['materials']),'actual source geometry/material')
        req(not any(m[k] for k in ('actual_decoded_root_roster','actual_projection_measured','actual_rendering_qualified')),'inventory is not root qualification')
        rows[key]={'native_triangles':m['native_lods'][0]['triangles'],'native_nanite':m['native_nanite'],'native_preserve_area':m['preserve_area'],'root_roster':'NOT_MEASURED','native_wind':'NOT_RUN','admitted':False}
    return rows
def qualified_trial(source,actual):
    """Actual roots/wind/renderer before any promotion. Receipt schema only;
    actual runtime producer must derive every field from real native evidence."""
    req(source['status']=='PRIVATE_VENDOR_GRASS_SOURCE_READBACK_VERIFIED' and source['native_scale']==1 and source['root_roster_count']>0 and source['projected_union_m2']>0 and source['original_packages_unchanged'] is True and sha(source['source_receipt_sha256']),'actual authored source')
    req(actual['source_receipt_sha256']==source['source_receipt_sha256'] and actual['same_renderer'] and actual['same_physical_route'] and actual['same_world_digest'] and actual['source_material_preserved'] and actual['source_geometry_preserved'] and actual['actual_living_air_owner'] and actual['vendor_global_owner_disabled'],'actual matched route and shared atmosphere authority')
    req(actual['actual_registered_instances']>0 and actual['all_roots_independent_terrain_contact'] and actual['root_rays']>=actual['actual_registered_instances']*source['root_roster_count'] and actual['no_new_gameplay_collision'] and actual['canonical_owner_unchanged'] and actual['root_max_residual_m']<=.008,'physical rooted placement')
    req(actual['native_near_far_views'] and actual['matched_calm_breeze_reverse'] and actual['actual_root_stationary'] and actual['actual_distinct_blade_tip_motion'] and actual['wind_direction_reversal_visible'] and actual['authored_contact_reversible'] and actual['no_persistent_root_displacement'],'actual differential rooted motion')
    req(actual['actual_full_texture_readback'] and actual['actual_foliage_shader_path'] and actual['actual_renderer_performance_samples']>=120 and all(sha(x) for x in actual['matched_frame_sha256']) and len(set(actual['matched_frame_sha256']))>=6,'rendered pigment/temporal/performance evidence')
    return dict(status='ACTUAL_VENDOR_GRASS_TRIAL_PENDING_OWNER_VISUAL_REVIEW',manual_visual_review_required=True,release_eligible=False,publication_authority=False)
