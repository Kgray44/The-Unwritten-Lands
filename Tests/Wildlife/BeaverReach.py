"""Private review of swimming on the pinned beaver skeleton, without spawning."""
from pathlib import Path
import hashlib
import json
import math
import os
import runpy
import struct

here=Path(__file__).resolve().parent
paddle=runpy.run_path(str(here/'BeaverPaddle.py'))
rig=paddle['rig']
land=rig['original']
shared=land['SHARED']
review=runpy.run_path(str(here/'OriginalReview.py'))
check=rig['check']
roles={'PaddleSurface':49,'BankRecovery':73,'PaddleShoal':49,'BankShoal':73}
filename='BeaverReach-158.glb'
pin='35579f7a7cdc76a9522f9a828704bdc0d4509e85ca1da1eec7bf13ac42bcedb6'


def assemble(path):
    source,binary=rig['source'](path)
    doc,suffix=paddle['append_tracks'](source,binary,shoal=True)
    doc['animations']=doc['animations'][5:]
    # Keep the one skin, materials and source buffer unchanged. Do not
    # present the land clips as suitable walk or exit animations.
    data=bytes(binary[:source['buffers'][0]['byteLength']])+suffix
    header=json.dumps(doc,separators=(',',':'),allow_nan=False).encode()
    header+=b' '*(-len(header)%4)
    data+=b'\0'*(-len(data)%4)
    total=28+len(header)+len(data)
    return struct.pack('<4sIII4s',b'glTF',2,total,len(header),b'JSON')+header+struct.pack(
        '<I4s',len(data),b'BIN\0')+data


coat='922ceb14bf735e9bdc08a5b4d7a41416d18e30653a5596d7e35e4c7fcb8b13f4'


def read(raw,digest=pin):
    check(digest in (pin,coat) and hashlib.sha256(raw).hexdigest()==digest,'unexpected swim draft')
    n=struct.unpack_from('<I',raw,12)[0]
    doc=json.loads(raw[20:20+n])
    binary=memoryview(raw)[28+n:]
    check([a['name'] for a in doc['animations']]==list(roles),'wrong set')
    return doc,binary


def reference(doc,binary):
    _,bind,_=next(rig['poses'](doc,binary))
    names=[doc['nodes'][i]['name'] for i in doc['skins'][0]['joints']]
    check(len(set(names))==44,'skeleton')
    bind={name:bind[name] for name in names}
    reach=dict.fromkeys(names,0.)
    offset=doc['bufferViews'][3].get('byteOffset',0)
    count=doc['accessors'][0]['count']
    check(count==235438 and doc['bufferViews'][3]['byteStride']==52,'skin layout')
    for row in struct.iter_unpack('<3f20x4B4f',binary[offset:offset+52*count]):
        p=rig['cm'](row[:3])
        for j,w in zip(row[3:7],row[7:]):
            if w>0.:
                name=names[j]
                reach[name]=max(reach[name],math.dist(bind[name],p))
    return bind,reach


def frames(doc,binary,names):
    for clip in doc['animations']:
        name=clip['name']
        bank=name.startswith('Bank')
        amplitude=.7 if name.endswith('Shoal') else 1.
        expected=paddle['motion'](bank,.125,amplitude)
        seen=set()
        for track in clip['channels']:
            bone=doc['nodes'][track['target']['node']]['name']
            check(bone not in seen and track['target']['path']=='rotation','duplicate or translated bone')
            seen.add(bone)
            channel=clip['samplers'][track['sampler']]
            times=rig['vectors'](doc,binary,channel['input'])
            values=rig['vectors'](doc,binary,channel['output'])
            check(len(times)==len(values)==len(expected)==roles[name] and
                  channel['interpolation']=='LINEAR','key count or interpolation')
            for (t,),q,(s,pose) in zip(times,values,expected):
                check(abs(t-s)<1.e-6 and math.dist(q,pose[bone])<1.e-6,'changed rotation or time')
        check(seen==set(expected[0][1]),'joint tracks')
        for index,(t,points,matrix) in enumerate(rig['poses'](doc,binary,clip)):
            order=(0,2,1)
            yield name,index,t,{k:(points[k],tuple(tuple(matrix[k][j][i] for j in order)
                                                  for i in order)) for k in names}


def inspect(raw,digest=pin):
    doc,binary=read(raw,digest)
    bind,reach=reference(doc,binary)
    keys={}
    for name,i,t,pose in frames(doc,binary,bind):
        check(abs(t-i/50.)<1.e-6,'key grid')
        keys[name,i]=pose
    check(len(keys)==sum(roles.values()),'missing sample')
    for run,recovery in [('PaddleSurface','BankRecovery'),('PaddleShoal','BankShoal')]:
        check(keys[run,0]==keys[run,48]==keys[recovery,0],'discontinuous stroke')
        shared['validate_pose'](bind,{k:p for k,(p,_) in keys[recovery,72].items()},.0001,'return')
    check(keys['PaddleSurface',0]!=keys['PaddleShoal',0],'identical alternative')
    print('beaver',len(raw),digest,'joints',len(bind),'poses',len(keys),'maximum influence cm',max(reach.values()))
    return bind,reach,keys


def native(ue,body,clips,raw,digest):
    bind,reach,keys=inspect(raw,digest)
    doc,_=read(raw,digest)
    norm=shared['key']
    skeleton=body.get_editor_property('skeleton')
    actions={}
    for obj in clips:
        role,=[name for name in roles if norm(obj.get_name()).endswith(norm(name))]
        seconds=ue.AnimationLibrary.get_sequence_length(obj)
        check(role not in actions and obj.get_editor_property('skeleton')==skeleton and
              not obj.get_editor_property('enable_root_motion') and not obj.get_editor_property('force_root_lock')
              and obj.get_editor_property('additive_anim_type')==ue.AdditiveAnimationType.AAT_NONE and
              abs(seconds-(roles[role]-1)/50.)<.001 and ue.AnimationLibrary.get_num_keys(obj)==roles[role],
              'unexpected native motion '+role)
        actions[role]=obj
    check(actions.keys()==roles.keys(),'incomplete native set')
    bones=ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem).list_bones(body)
    table={norm(b.name):b for b in bones}
    check(len(table)==len(bones) and all(norm(k) in table for k in bind),'missing or ambiguous bone')
    names={k:str(table[norm(k)].name) for k in bind}
    parents={str(b.name):str(b.parent_name) for b in bones if norm(b.parent_name) in table}
    for node in doc['nodes']:
        if node['name'] in names:
            for i in node.get('children',[]):
                child=doc['nodes'][i]['name']
                if child in names:
                    check(parents[names[child]]==names[node['name']],'changed parent '+child)
    refs={k:table[norm(k)].component_transform for k in names}
    delta={k:math.dist(bind[k],shared['xyz'](ref)) for k,ref in refs.items()}
    check(max(delta.values())<.03,'rest pose mismatch')
    marks={k:names[v] for k,v in rig['binding'].items()}
    yaw=land['anatomy']({names[k]:shared['xyz'](v) for k,v in refs.items()},parents,marks)
    opts=ue.AnimPoseEvaluationOptions()
    opts.set_editor_property('optional_skeletal_mesh',body)
    opts.set_editor_property('should_retarget',False)
    opts.set_editor_property('extract_root_motion',False)
    api=ue.AnimPoseExtensions
    for mode in (ue.AnimDataEvalType.SOURCE,ue.AnimDataEvalType.COMPRESSED):
        opts.set_editor_property('evaluation_type',mode)
        check(opts.get_editor_property('evaluation_type')==mode,'unavailable evaluation')
        for role,clip in actions.items():
            worst=0.
            for i in range(roles[role]):
                checkpoint()
                t=ue.AnimationLibrary.get_sequence_length(clip)*i/(roles[role]-1)
                pose=api.get_anim_pose_at_time(clip,t,opts)
                check(api.is_valid(pose),'invalid pose')
                actual={k:review['native'](api.get_bone_pose(pose,names[k],ue.AnimPoseSpaces.WORLD),ref)
                        for k,ref in refs.items()}
                try:
                    worst=max(worst,review['compare'](keys[role,i],actual,reach,.25,delta))
                except ValueError as e:
                    raise ValueError(f'{mode} {role} key {i} {e}') from e
            ue.log(f'BEAVER_REACH role={role} mode={mode} keys={roles[role]} bound_cm={worst:.7f}')
    ue.log(f'BEAVER_RIG joints={len(names)} yaw={yaw:.4f} bind_cm={max(delta.values()):.7f}')
    return actions,marks


def checkpoint():
    stop=os.environ.get('UNWRITTEN_REVIEW_YIELD')
    check(stop and not Path(stop).exists(),'player priority')


def stage():
    import unreal as ue
    checkpoint()
    project=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    flags=set(ue.SystemLibrary.get_command_line().split())
    check({'-WildDraft','-BeaverReach','-RenderOffscreen','-unattended','-SaveToUserDir'}<=flags
          and project==here.parents[1] and project.name.startswith('Fauna') and project.parent.name=='Tests'
          and not (project/'Source').exists() and not (project/'.git').exists(),'private editor project required')
    fitted='-BeaverCoat' in flags
    digest=coat if fitted else pin
    source=project/'Local/Fauna'/('BeaverCoat-158.glb' if fitted else filename)
    raw=source.read_bytes()
    read(raw,digest)
    ue.log('BEAVER_SOURCE sha256='+digest)
    folder=land['STAGE']+('BeaverCoat158' if fitted else 'BeaverReach158')
    assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    check(not (project/'Content'/folder[6:]).exists() and not assets.does_directory_exist(folder)
          and not assets.list_assets(folder,recursive=True),'occupied beaver stage')
    manager=ue.InterchangeManager.get_interchange_manager_scripted()
    params,keep=shared['configure'](ue)
    pipeline=keep[0].get_editor_property('animation_pipeline')
    pipeline.set_editor_property('custom_bone_animation_sample_rate',50)
    # Interchange reports the 48-interval glTF loop as 47.965 frames.
    # Require the original key count and the pose checks after alignment.
    alignment=ue.InterchangeFrameAlignment.SNAP_TO_CLOSEST
    pipeline.set_editor_property('frame_alignment',alignment)
    check(pipeline.get_editor_property('frame_alignment')==alignment and
          pipeline.get_editor_property('custom_bone_animation_sample_rate')==50,'rate')
    src=ue.InterchangeManager.create_source_data(source.as_posix())
    imported=list(manager.import_asset(folder,src,params) or [])
    checkpoint()
    allowed=(ue.SkeletalMesh,ue.Skeleton,ue.MaterialInterface,ue.Texture2D,ue.AnimSequence)
    check(all(isinstance(a,allowed) and a.get_path_name().startswith(folder+'/') for a in imported),'foreign package')
    body,=[a for a in imported if isinstance(a,ue.SkeletalMesh)]
    skeleton,=[a for a in imported if isinstance(a,ue.Skeleton)]
    check(body.get_editor_property('skeleton')==skeleton,'skeleton')
    actions,marks=native(ue,body,[a for a in imported if isinstance(a,ue.AnimSequence)],raw,digest)
    factory=ue.DataAssetFactory()
    factory.set_editor_property('data_asset_class',ue.WildRigStudy)
    draft=ue.AssetToolsHelpers.get_asset_tools().create_asset('DA_BeaverReach',folder,ue.WildRigStudy,factory)
    check(draft and not draft.get_editor_property('approved_for_brush_walk'),'unapproved draft expected')
    for k,v in dict(review_source=land['SOURCE'],source_digest=digest,animal='NorthAmericanBeaver',
                    author_body=body,landmarks=marks,reviewed_roles=actions,
                    missing_roles=['Dive','TailSlap','TurnInWater','HaulOut','Walk']).items():
        draft.set_editor_property(k,v)
    check(draft.get_editor_property('author_body')==body and len(draft.get_editor_property('landmarks'))==9
          and len(draft.get_editor_property('reviewed_roles'))==4,'unbound draft')
    checkpoint()
    ue.log('BEAVER_DRAFT clips=4 keys=244 gameplay=0 saved=0')
    return draft


if __name__=='__main__':
    raw=assemble(Path('Local/Fauna')/rig['file'])
    inspect(raw)
