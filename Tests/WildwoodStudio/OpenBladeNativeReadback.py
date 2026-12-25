"""Future isolated native readback. No asset writes, source geometry reauthor, or runtime."""
import hashlib,itertools,json,math,os,pathlib
import unreal as u
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def require(test,msg):
    if not test:raise RuntimeError(msg)
def native_rows(mesh,count,render):
    dm=u.DynamicMesh();opts=u.GeometryScriptCopyMeshFromAssetOptions(apply_build_settings=False,request_tangents=False,use_build_scale=False)
    lod=u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.RENDER_DATA if render else u.GeometryScriptLODType.SOURCE_MODEL,lod_index=0)
    z=u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh_v2(mesh,dm,opts,lod,False)
    require(u.GeometryScriptOutcomePins.SUCCESS in z,'actual source or render LOD copy failed')
    q=u.GeometryScript_MeshQueries;get=getattr(q,'get_num_triangle_i_ds',None) or getattr(q,'get_num_triangle_ids')
    require(get(dm)==count,'exact native triangle count')
    def vec(r,cls,n):
        v=[x for x in r if isinstance(x,cls)];require([x for x in r if isinstance(x,bool)]==[True] and len(v)==3,'actual native triangle readback')
        return [tuple(getattr(x,k) for k in 'xyz'[:n]) for x in v]
    rows=[]
    for i in range(count):
        ps=vec(q.get_triangle_positions(dm,i),u.Vector,3);ns=vec(q.get_triangle_normals(dm,i),u.Vector,3);uv=vec(q.get_triangle_u_vs(dm,0,i),u.Vector2D,2)
        rows.append(tuple(zip(ps,ns,uv)))
    return rows
def axis(x,basis,scale=1.):
    i,j,sx,sy=basis;return (scale*sx*x[i],scale*sy*x[j],scale*x[1])
def mapped(rows,basis,flip):
    return [[(axis(c['p'],basis,100.),axis(c['n'],basis),tuple((c['uv'][0],1.-c['uv'][1] if flip else c['uv'][1]))) for c in face] for face in rows]
def correspondence(ref,native):
    # Actual triangle/corner identity, not centroid resemblance, and no ambiguous matches.
    seen=set();stats=[0.,0.,0.]
    for row in native:
        matched=[]
        for n,t in enumerate(ref):
            for perm in itertools.permutations(range(3)):
                p=max(math.dist(row[k][0],t[perm[k]][0]) for k in range(3))
                if p>.00002:continue
                uv=max(math.dist(row[k][2],t[perm[k]][2]) for k in range(3));dot=min(sum(a*b for a,b in zip(row[k][1],t[perm[k]][1])) for k in range(3))
                if uv<=.000002 and dot>=.99999:matched.append((n,p,uv,max(0.,1.-dot)))
        if len(matched)!=1 or matched[0][0] in seen:return None
        n,*errors=matched[0];seen.add(n);stats=[max(a,b) for a,b in zip(stats,errors)]
    return stats if len(seen)==len(ref) else None
def effective_base(mat,name):
    while isinstance(mat,u.MaterialInstanceConstant):
        o=mat.get_editor_property('base_property_overrides')
        if o.get_editor_property('override_'+name):return o.get_editor_property(name)
        mat=mat.get_editor_property('parent');require(mat is not None,'actual material parent')
    return mat.get_editor_property(name)
def main():
    config=pathlib.Path(os.environ['UNWRITTEN_OPEN_BLADE_READBACK_PLAN']);phase=os.environ['UNWRITTEN_OPEN_BLADE_PHASE'];require(phase in ('inspect','fresh'),'exact phase')
    require(config.drive.upper()=='D:' and sha(config)==os.environ['UNWRITTEN_OPEN_BLADE_PLAN_SHA'],'exact reviewed plan')
    plan=json.loads(config.read_bytes());root=pathlib.Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    require(root==pathlib.Path(plan['stage']) and root.drive.upper()=='D:','independent stage only')
    def seal():
        return {k:sha(root/k) for k in plan['files']}
    require(seal()==plan['files'],'original private package bytes')
    cp=pathlib.Path(plan['corner_receipt']);require(sha(cp)==plan['corner_sha256'],'actual exact source corner metadata');raw=json.loads(cp.read_bytes())
    lib=u.MaterialEditingLibrary;original=u.load_asset('/Game/Foundry/Scans/Grass/grass_medium_01_2k/Materials/grass_medium_01')
    master=u.load_asset('/Game/Foundry/RuntimeFoliage/LivingGround/M_LivingGrass');living=u.load_asset('/Game/Foundry/RuntimeFoliage/LivingGround/MI_LivingGrass')
    require(isinstance(master,u.Material) and isinstance(living,u.MaterialInstanceConstant) and original is not None,'actual original/living materials')
    require(effective_base(living,'blend_mode')==u.BlendMode.BLEND_OPAQUE and effective_base(living,'shading_model')==u.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE and lib.has_material_usage(living,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES),'actual native original live grass blend/shading/usage')
    parent=living
    while isinstance(parent,u.MaterialInstanceConstant):parent=parent.get_editor_property('parent')
    require(parent==master,'exact material master')
    node=lib.get_material_property_input_node(master,u.MaterialProperty.MP_MATERIAL_ATTRIBUTES if master.get_editor_property('use_material_attributes') else u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    codes=set();seen=set()
    def walk(x):
        if not x or x.get_path_name() in seen:return
        seen.add(x.get_path_name())
        if isinstance(x,u.MaterialExpressionCustom):codes.add(hashlib.sha256(x.get_editor_property('code').replace('\r','').encode()).hexdigest())
        for y in lib.get_inputs_for_material_expression(master,x):walk(y)
    walk(node)
    if not master.get_editor_property('use_material_attributes'):walk(lib.get_material_property_input_node(master,u.MaterialProperty.MP_BASE_COLOR))
    require(plan['wind_code_sha256'] in codes and plan['color_code_sha256'] in codes and master.get_editor_property('max_world_position_offset_displacement')==45.,'connected actual original wind and pigment graph')
    transforms=[((i,k,sx,sy),f) for i,k in ((0,2),(2,0)) for sx,sy in itertools.product((-1,1),repeat=2) for f in (False,True)]
    objects=[];survivors=set(transforms)
    for row in raw['rows']:
        mesh=u.load_asset('/Game/Foundry/Scans/Grass/grass_medium_01_2k/StaticMeshes/'+row['name'])
        require(isinstance(mesh,u.StaticMesh) and len(mesh.get_editor_property('static_materials'))==1 and mesh.get_material(0)==original,'exact native source mesh/original slot')
        native=native_rows(mesh,row['triangles'],False)
        matches={t for t in survivors if correspondence(mapped(row['source_corners'],*t),native) is not None}
        require(matches,'native local geometry source mapping required');survivors&=matches;objects.append((mesh,row,native))
    require(len(survivors)==1,'unique actual common native source basis/UV mapping')
    basis,flip=next(iter(survivors));proof=[]
    for mesh,row,native in objects:
        ref=mapped(row['source_corners'],basis,flip);geometry=correspondence(ref,native)
        # Render data readback must also exist and have exact source geometry; a
        # native LOD/source mismatch is not treated as a valid root source.
        render=correspondence(ref,native_rows(mesh,row['triangles'],True));require(render is not None,'actual rendered LOD source mismatch')
        roots=[dict(ordinal=r['ordinal'],nominal_m=axis(r['source_nominal_xyz_m'],basis),bottom_m=axis(r['source_bottom_xyz_m'],basis)) for r in row['root_components']]
        proof.append(dict(name=row['name'],native_variant=row['native_grass_variant'],actual_triangles=row['triangles'],exact_source_geometry_errors=geometry,actual_render_lod_errors=render,actual_root_bases_m=roots,actual_source_radius_m=row['source_radius_m'],min_z_m=row['source_bounds_min_m'][1],max_z_m=row['source_bounds_max_m'][1],actual_cpu_access=mesh.get_editor_property('allow_cpu_access'),root_wpo_formula_upper_bound_m=row['root_wpo_formula_upper_bound_m']))
    require(seal()==plan['files'],'no private source mutation')
    out=root/'Saved'/('OpenBladeReadback-'+phase+'.json');require(not out.exists(),'fresh independent actual receipt')
    result=dict(status='ACTUAL_NATIVE_OPEN_BLADE_GEOMETRY_MATERIAL_READBACK_PENDING_RUNTIME_WIND',source_plan_sha256=sha(config),actual_native_basis=basis,actual_uv_v_flip=flip,actual_rows=proof,actual_original_wind_graph=True,actual_asset_mutation=False,actual_runtime_motion=False,release_eligible=False)
    if phase=='fresh':
        prior=json.loads((root/'Saved/OpenBladeReadback-inspect.json').read_bytes());require(prior==result,'independent fresh native exact readback mismatch')
    out.write_text(json.dumps(result,indent=2));u.log('STUDIO_OPEN_BLADE_READBACK COMPLETE '+phase+' variants=3 roots=7')
if __name__=='__main__':main()
