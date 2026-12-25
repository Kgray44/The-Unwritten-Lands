"""Future isolated native readback. No asset writes, source geometry reauthor, or runtime."""
import hashlib,itertools,json,math,os,pathlib,struct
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
def mapped(rows,translation,packed=False):
    out=[]
    for face in rows:
        corners=[]
        for c in face:
            p=tuple(100.*c['p'][i]+translation[k] for k,i in enumerate((0,2,1)))
            n=tuple(c['n'][i] for i in (0,2,1));uv=tuple(c['uv'])
            if packed:
                uv=tuple(struct.unpack('<e',struct.pack('<e',x))[0] for x in uv)
                # UE FPackedNormal: float32 multiply, nearest signed 127 integer.
                n=tuple(math.floor(struct.unpack('<f',struct.pack('<f',x*127.))[0]+.5) for x in n)
            corners.append((p,n,uv))
        out.append(corners)
    return out
def correspondence(ref,native,packed=False):
    seen=set();stats=[0.,0.,0.];mapped_rows=[]
    for row in native:
        matched=[]
        for i,t in enumerate(ref):
            for perm in itertools.permutations(range(3)):
                p=max(math.dist(row[k][0],t[perm[k]][0]) for k in range(3))
                if p>.00002:continue
                uv=max(math.dist(row[k][2],t[perm[k]][2]) for k in range(3))
                if uv!=0.:continue
                if packed:
                    actual_codes=[[round(x*127.) for x in row[k][1]] for k in range(3)]
                    if any(abs(x*127.-c)>1.e-5 for k in range(3) for x,c in zip(row[k][1],actual_codes[k])):continue
                    if any(tuple(actual_codes[k])!=t[perm[k]][1] for k in range(3)):continue
                    dot=1.
                else:dot=min(sum(a*b for a,b in zip(row[k][1],t[perm[k]][1])) for k in range(3))
                if dot>=.99999:matched.append((i,perm,p,uv,max(0.,1.-dot)))
        require(len(matched)==1 and matched[0][0] not in seen,'exact unique original source/packed render corner match')
        i,perm,*errors=matched[0];seen.add(i);stats=[max(a,b) for a,b in zip(stats,errors)];mapped_rows.append((i,perm,row))
    require(len(seen)==len(ref),'exact full original source triangulation')
    return stats,mapped_rows
def effective_base(mat,name):
    while isinstance(mat,u.MaterialInstanceConstant):
        o=mat.get_editor_property('base_property_overrides')
        if o.get_editor_property('override_'+name):return o.get_editor_property(name)
        mat=mat.get_editor_property('parent');require(mat is not None,'actual material parent')
    return mat.get_editor_property(name)
def main():
    config=pathlib.Path(os.environ['UNWRITTEN_OPEN_BLADE_READBACK_PLAN']);phase=os.environ['UNWRITTEN_OPEN_BLADE_PHASE'];require(phase=='fresh','independent fresh-only proof')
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
    prior=pathlib.Path(plan['actual_packed_source_proof']);require(sha(prior)==plan['actual_packed_source_proof_sha256'],'exact previous actual source/packed render proof')
    old=json.loads(prior.read_bytes());require(len(old['rows'])==len(raw['rows'])==3,'all real variants')
    proof=[]
    for row,expected in zip(raw['rows'],old['rows']):
        require(row['name']==expected['name'],'exact source ordinal')
        mesh=u.load_asset('/Game/Foundry/Scans/Grass/grass_medium_01_2k/StaticMeshes/'+row['name'])
        require(isinstance(mesh,u.StaticMesh) and len(mesh.get_editor_property('static_materials'))==1 and mesh.get_material(0)==original,'exact native original mesh/material slot')
        translation=expected['native_baked_authored_translation_cm']
        native=native_rows(mesh,row['triangles'],False)
        source,matches=correspondence(mapped(row['source_corners'],translation),native)
        render,_=correspondence(mapped(row['source_corners'],translation,True),native_rows(mesh,row['triangles'],True),True)
        points=[c[0] for face in native for c in face];lo=tuple(min(x[k] for x in points) for k in range(3));hi=tuple(max(x[k] for x in points) for k in range(3))
        heel=((lo[0]+hi[0])*.5,(lo[1]+hi[1])*.5,lo[2]);radius=max(math.hypot(v[0]-heel[0],v[1]-heel[1]) for v in points)*.01
        require(math.dist(heel,expected['native_cpd_heel_cm'])<=.00002 and abs(hi[2]-lo[2]-expected['native_cpd_height_cm'])<=.00002 and abs(radius-expected['relative_heel_radius_m'])<=2.e-7,'actual fresh native baked heel/bounds')
        actual_by_raw={}
        for i,perm,face in matches:
            for k in range(3):
                source_corner=row['source_corners'][i][perm[k]]
                actual_by_raw.setdefault(tuple(source_corner['p']),[]).append(face[k][0])
        roots=[]
        for rawroot,oldroot in zip(row['root_components'],expected['roots']):
            native_bottoms=actual_by_raw[tuple(rawroot['source_bottom_xyz_m'])];bottom=native_bottoms[0]
            require(all(math.dist(bottom,b)<=.00002 for b in native_bottoms) and math.dist(bottom,oldroot['actual_native_bottom_cm'])<=.00002,'actual original component bottom geometry')
            relative=[(bottom[k]-heel[k])*.01 for k in range(3)]
            require(math.dist(relative,oldroot['relative_heel_bottom_m'])<=2.e-7,'actual same heel-relative root')
            roots.append(dict(ordinal=rawroot['ordinal'],actual_native_bottom_cm=bottom,relative_heel_bottom_m=relative,relative_heel_nominal_m=oldroot['relative_heel_nominal_m']))
        proof.append(dict(name=row['name'],native_variant=row['native_grass_variant'],triangles=row['triangles'],native_cpd_heel_cm=heel,native_cpd_height_cm=hi[2]-lo[2],relative_heel_radius_m=radius,relative_min_z_m=0.,relative_max_z_m=(hi[2]-lo[2])*.01,roots=roots,source_position_cm=source[0],source_uv_exact=True,source_normal_1_minus_dot=source[2],render_position_cm=render[0],render_ieee_half_uv_exact=True,render_signed8_normal_codes_exact=True,actual_cpu_access=mesh.get_editor_property('allow_cpu_access')))
    require(seal()==plan['files'],'no private source mutation')
    out=root/'Saved/OpenBladeReadback-packed-fresh.json';require(not out.exists(),'new independent native fresh receipt')
    result=dict(status='ACTUAL_FRESH_ORIGINAL_OPEN_BLADE_SOURCE_PACKED_RENDER_VERIFIED_PENDING_RUNTIME',source_plan_sha256=sha(config),prior_actual_source_proof_sha256=sha(prior),actual_rows=proof,actual_original_wind_graph=True,actual_asset_mutation=False,actual_runtime_cpu_buffer_qualified=False,actual_runtime_motion=False,release_eligible=False)
    out.write_text(json.dumps(result,indent=2));u.log('STUDIO_OPEN_BLADE_PACKED_FRESH COMPLETE variants=3 roots=7')
if __name__=='__main__':main()
