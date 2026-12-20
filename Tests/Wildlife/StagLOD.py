"""Private, manually invoked Unreal Editor reduction for the reviewed stag.

Importing this file does nothing. Call author() only in an admitted private
art session with the staging paths below free for use. No import, overwrite,
publishing, approval, saving of other packages, or animal activation here.
"""
import re

ROOT='/Game/UnwrittenLands/Wildlife/Staging/'
SOURCE=ROOT+'SK_CoastalAuthor'
TARGET=ROOT+'SK_CoastalReduced'
LEVELS=((46000,50000),(10500,12000))

def require(ok,message):
    if not ok:
        raise ValueError(message)

def name_key(name):
    return re.sub('[^a-z0-9]','',name.lower())

def anatomy(names):
    # Interchange can replace a period in frontToe.L with an underscore.
    by_key={name_key(s):s for s in names}
    require(48<=len(names)<=64 and len(by_key)==len(names),'ambiguous skeleton')
    wanted=['fronttoel','fronttoer','reartoel','reartoer','neck01','neck02',
            'head','head01','head02','head03','head04','jaw01','earl01','earr01']
    require(all(s in by_key for s in wanted),'wrong skeleton or missing landmark')
    result=[by_key[s] for s in wanted]
    require(all(re.fullmatch('[a-zA-Z0-9_.-]+',s) for s in result),'unsupported bone name')
    return result

def settings(level,names):
    target,_=LEVELS[level]
    # Both reductions use the duplicate's source. No reduction of the rig.
    opts=dict(TerminationCriterion='SMTC_AbsNumOfTriangles',MaxNumOfTriangles=target,
              BaseLOD=0,MaxBonesPerVertex=4,bEnforceBoneBoundaries='True',
              bMergeCoincidentVertBones='True',bLockEdges='True',VolumeImportance=1.0)
    return {'ReductionSettings':'('+','.join(f'{k}={v}' for k,v in opts.items())+')',
            'BonesToRemove':'()',
            'BonesToPrioritize':'('+','.join(f'(BoneName="{s}")' for s in anatomy(names))+')',
            'WeightOfPrioritization':'2.0'}

def method(editor,label):
    # The generated script spelling for LODs differs from LOD.
    found=[s for s in dir(editor) if s.replace('_','').lower()==label]
    require(len(found)==1,'missing editor method '+label)
    return getattr(editor,found[0])

def author(source=SOURCE,target=TARGET):
    if (source,target)!=(SOURCE,TARGET):
        directory=target.rsplit('/',1)[0]
        require(re.fullmatch(re.escape(ROOT)+r'Coastal146[a-zA-Z0-9]{0,12}',directory) and
                target==directory+'/SK_CoastalReduced' and source.startswith(directory+'/') and
                re.fullmatch('[a-zA-Z0-9_/-]+',source),'only a private Coastal146 stage')
    import unreal as ue
    assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    editor=ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    levels=method(editor,'listlods')
    bones=method(editor,'listbones')
    props=method(editor,'getlodproperties')
    write=method(editor,'setlodproperties')
    reduce=method(editor,'regeneratelod')
    require(assets.does_asset_exist(source) and not assets.does_asset_exist(target),
            'reviewed source missing or destination occupied')
    original=assets.load_asset(source)
    require(isinstance(original,ue.SkeletalMesh) and original.get_path_name()==source+'.'+source.rsplit('/',1)[1],
            'not the expected source object')
    def signature(mesh):
        return [(str(b.name),str(b.parent_name)) for b in bones(mesh)]
    def counts(mesh):
        return [int(l.num_triangles) for l in levels(mesh)]
    initial=signature(original)
    names=[s for s,_ in initial]
    recipe=[settings(i,names) for i in range(len(LEVELS))]
    require(counts(original)==[300000],'inspect imported topology first')
    require(set(recipe[0])<=set(props(original,0)),'reduction controls unavailable')
    mesh=assets.duplicate_asset(source,target)
    require(mesh and mesh!=original and mesh.get_path_name()==target+'.SK_CoastalReduced',
            'failed to create independent work asset')
    # RegenerateLOD exposes explicit base reduction. GenerateLODs with
    # count alone leaves imported LOD0 untouched, exceeding the trial cap.
    write(mesh,0,recipe[0])
    require(reduce(mesh,1,True,True),'base reduction failed')
    near=counts(mesh)
    require(len(near)==1 and 0<near[0]<=LEVELS[0][1],f'near reduction rejected {near}')
    require(reduce(mesh,2,False,False),'could not add second level')
    write(mesh,1,recipe[1])
    require(reduce(mesh,2,False,False),'distant reduction failed')
    final=counts(mesh)
    require(len(final)==2 and final[0]==near[0] and 0<final[1]<=LEVELS[1][1] and final[1]<final[0],
            f'review triangle counts {final}')
    require(signature(mesh)==initial and signature(original)==initial and counts(original)==[300000],
            'skeleton or source changed')
    require(mesh.get_editor_property('skeleton')==original.get_editor_property('skeleton'),
            'clip binding changed')
    ue.log(f'STAG_REDUCTION triangles={final} toes={anatomy(names)[:4]} review before saving')
    return mesh
