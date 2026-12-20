"""Check PineStage in memory or an already imported private UE trial.

The test compares component-space positions, never controls a player or
loads a level. No import, asset discovery or package writes.
"""
from pathlib import Path
from math import dist
import runpy

stage=runpy.run_path(str(Path(__file__).with_name('PineStage.py')))
rig=runpy.run_path(str(Path(__file__).with_name('BeaverMotion.py')))
art=stage['art']
require=stage['require']
xyz=rig['original']['SHARED']['xyz']


def decode(doc,data,clip=None):
    nodes=doc['nodes']
    parent={child:i for i,node in enumerate(nodes) for child in node.get('children',[])}
    require(len(parent)==len(nodes)-2 and all('matrix' not in n for n in nodes),'unexpected hierarchy')
    tracks={}
    clock=[0.]
    if clip:
        for channel in clip['channels']:
            sampler=clip['samplers'][channel['sampler']]
            target=channel['target']
            require(target['path']=='rotation' and sampler['interpolation']=='LINEAR','unexpected channel')
            times=[a[0] for a in rig['vectors'](doc,data,sampler['input'])]
            require(len(times)==25 and all(abs(t-i/24.)<1.e-6 for i,t in enumerate(times)),'key grid')
            clock=times
            tracks[target['node'],'rotation']=rig['vectors'](doc,data,sampler['output'])
    for i,t in enumerate(clock):
        matrix=rig['mats'](nodes,parent,{k:v[i] for k,v in tracks.items()})
        yield t,{k:rig['cm'](rig['apply'](m,(0.,0.,0.))) for k,m in matrix.items()},matrix


def controls():
    model=art['build']()
    raw=stage['package'](model)
    stage['check_body'](model,raw)
    n=int.from_bytes(raw[12:16],'little')
    doc=stage['json'].loads(raw[20:20+n])
    data=memoryview(raw)[28+n:]
    # Decode the actual packed keys through the separate glTF evaluator.
    _,neutral,_=next(decode(doc,data))
    require(max(dist(neutral[k],p) for k,p in model.bind.items())<.0001,'neutral conversion')
    poses={}
    for clip in doc['animations']:
        descending=clip['name']=='HeadDownHold'
        frames=list(decode(doc,data,clip))
        require(len(frames)==25,'sample count')
        samples=[]
        for t,p,matrix in frames:
            require(p['root']==(0.,0.,0.),'root translation')
            for side,y in (('left',-3.38),('right',3.38)):
                for key,x in (('front_',8.2),('rear_',-5.1)):
                    pad=key+side
                    dx=-1.94 if descending and key=='rear_' else 1.94
                    require(dist(p[pad],(x,y,0.))<.0001 and dist(p['claw_'+pad],(x+dx,y,0.))<.0001,
                            'foot reversal or position '+pad)
            chain=[p['tail_base']]+[p[f'tail_{i:02d}'] for i in range(1,12)]+[p['tail_tip']]
            require(all(abs(dist(a,b)-1.30)<.0001 for a,b in zip(chain,chain[1:])), 'tail length')
            if len(samples)%6==0:
                # Evaluate the deformed contact and tail vertices, in addition to the bones.
                low={}
                for part,(first,last) in model.parts.items():
                    if not part.startswith(('digit_','heel_','pad_','brush')):
                        continue
                    for point,_,weights in model.points[first:last]:
                        z=0.
                        for k,weight in weights.items():
                            local=stage['gl'](art['sub'](point,model.bind[k]))
                            z+=weight*100.*rig['apply'](matrix[k],local)[1]
                        low[part]=min(low.get(part,100.),z)
                require(min(low.values())>0.,'support plane crossed')
                require(all(z<.055 for k,z in low.items() if k.startswith('digit_')),'claw floating')
            samples.append((t,{key:p[key] for key in model.bind}))
        print(clip['name'],'tip cm',tuple(round(x,3) for x in samples[0][1]['tail_tip']))
        poses[clip['name']]=samples
    return model,poses


def compare(expected,actual,limit):
    require(expected.keys()<=actual.keys(),'missing named landmarks')
    errors={k:dist(actual[k],v) for k,v in expected.items()}
    require(all(v<=limit for v in errors.values()),'position mismatch '+max(errors,key=errors.get))
    return max(errors.values())


def review(mesh,actions):
    return compare_native(mesh,actions,*controls())


def compare_native(mesh,actions,model,expected):
    import unreal as ue
    require(isinstance(mesh,ue.SkeletalMesh) and set(actions)==set(expected),'supply all selected clips and body')
    editor=ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    native=editor.list_bones(mesh)
    bones={str(b.name):b for b in native}
    require(len(bones)==len(native) and model.bind.keys()<=bones.keys(),'unresolved joints')
    for name,parent in model.parent.items():
        require(not parent or str(bones[name].parent_name)==parent,'parent of '+name)
    worst=compare(model.bind,{k:xyz(b.component_transform) for k,b in bones.items()},.03)
    opts=ue.AnimPoseEvaluationOptions()
    opts.set_editor_property('optional_skeletal_mesh',mesh)
    opts.set_editor_property('should_retarget',False)
    for role,clip in actions.items():
        require(isinstance(clip,ue.AnimSequence) and
                clip.get_editor_property('skeleton')==mesh.get_editor_property('skeleton') and
                not clip.get_editor_property('enable_root_motion') and
                clip.get_editor_property('additive_anim_type')==ue.AdditiveAnimationType.AAT_NONE and
                abs(ue.AnimationLibrary.get_sequence_length(clip)-1.)<.002,'invalid '+role)
        for t,frame in expected[role]:
            pose=ue.AnimPoseExtensions.get_anim_pose_at_time(clip,t,opts)
            require(ue.AnimPoseExtensions.is_valid(pose),'pose '+role)
            actual={k:xyz(ue.AnimPoseExtensions.get_bone_pose(pose,k,ue.AnimPoseSpaces.WORLD)) for k in frame}
            worst=max(worst,compare(frame,actual,.10))
    ue.log(f'PINE_REVIEW sample_count={sum(map(len,expected.values()))} maximum_cm={worst:.6f} live=0')
    return worst


if __name__=='__main__':
    m,clips=controls()
    for bad in [dict(m.bind,rear_left=m.bind['rear_right']),
                dict(m.bind,tail_tip=m.bind['tail_base']),
                dict(m.bind,front_left=(8.2,-3.38,.13))]:
        try:
            compare(m.bind,bad,.10)
        except ValueError:
            continue
        raise AssertionError('bad binding accepted')
    print('PASS stationary poses, tail length, 10 deformed geometry samples and three binding vetoes')
