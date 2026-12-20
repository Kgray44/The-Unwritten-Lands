"""Core-only review of the two original 147 skins. No game registration.

Offline: python -B Tests/Wildlife/OriginalReview.py
UE: review('BrushRabbit', mesh, list_of_clips) for already loaded study objects.
An explicit -OriginalStudy147 editor session can also call trial('BrushRabbit')
or trial('PineEscape') once in a fresh project-local staging folder. Interchange
may create packages. No save, cleanup, replacement or ordinary actor binding.
"""
from pathlib import Path
import hashlib
import json
import math
import os
import runpy
import struct

HERE = Path(__file__).resolve().parent
rig = runpy.run_path(str(HERE/'BeaverMotion.py'))
shared = rig['original']['SHARED']
require = shared['check']
STUDIES = {
    'BrushRabbit': (140036, '39dbb2b29e5c8b5a3a732f8fe7e904aa6631723f167d6e883578a87592a13720',
                    24, 27, ('Listen', 'Duck', 'LowHold', 'Rise')),
    'PineEscape': (419444, '5523529f673475ca67eed36bd2008f6e1c4efa82f8fec3b6916bb2dc9902d56e',
                   96, 43, ('BarkDown', 'Drop', 'Bound', 'Catch', 'BarkUp')),
}
IDENTITY = ((1.,0.,0.), (0.,1.,0.), (0.,0.,1.))


def checkpoint():
    token = os.environ.get('UNWRITTEN_REVIEW_YIELD')
    require(not token or not Path(token).exists(), 'player priority')


def source(label, shelf=None):
    size = STUDIES[label][0]
    folder = HERE.parents[1]/'Local'/'Fauna' if shelf is None else Path(shelf)
    path = folder/(label+'-147.glb')
    with path.open('rb') as src:
        raw = src.read(size+1)
    return checked(label,raw,path)


def checked(label,raw,path=None):
    size, digest, rate, count, roles = STUDIES[label]
    require(len(raw) == size and hashlib.sha256(raw).hexdigest() == digest, 'unexpected study bytes')
    n = int.from_bytes(raw[12:16], 'little')
    doc = json.loads(raw[20:20+n])
    data = memoryview(raw)[28+n:]
    nodes = doc['nodes']
    skin, = doc['skins']
    names = [nodes[i]['name'] for i in skin['joints']]
    require(len(names) == len(set(names)) == count and
            tuple(c['name'] for c in doc['animations']) == roles, 'wrong source')
    parent = {j:i for i,b in enumerate(nodes) for j in b.get('children', [])}
    genealogy = {nodes[i]['name']:nodes[parent[i]]['name'] for i in skin['joints'] if i in parent}
    neutral = rig['mats'](nodes, parent, {})
    bind = {k:rig['cm'](rig['apply'](neutral[k], (0.,0.,0.))) for k in names}
    reach = dict.fromkeys(names, 0.)
    attr = doc['meshes'][0]['primitives'][0]['attributes']
    # These two hash-pinned exports have tight separate views, four influences,
    # translation-only bind frames and glTF Y-up. All distances below are cm.
    def rows(name, form):
        a = doc['accessors'][attr[name]]
        v = doc['bufferViews'][a['bufferView']]
        start = v['byteOffset']
        require(v['byteLength'] == a['count']*struct.calcsize(form), 'unexpected stride')
        return struct.iter_unpack(form, data[start:start+v['byteLength']])
    for p, joints, weights in zip(rows('POSITION','<3f'), rows('JOINTS_0','<4B'), rows('WEIGHTS_0','<4f')):
        require(min(weights) >= 0 and abs(sum(weights)-1.) < 1.e-6, 'unbounded blend')
        for index, weight in zip(joints, weights):
            if weight:
                k = names[index]
                reach[k] = max(reach[k], math.dist(bind[k], rig['cm'](p)))
    return path, doc, data, parent, genealogy, bind, reach


def frames(label, src):
    rate = STUDIES[label][2]
    _, doc, data, parent, _, bind, _ = src
    def track(i):
        if rate<=127:
            return rig['vectors'](doc,data,i)
        # Only the hash-pinned 240 interval refuge trials. Leave the
        # animal readers for other sources and irregular buffers alone.
        a = doc['accessors'][i]
        v = doc['bufferViews'][a['bufferView']]
        form = {'SCALAR':'<f','VEC4':'<4f'}[a['type']]
        size = struct.calcsize(form)*(rate+1)
        start = v.get('byteOffset',0)
        require(label in ('BrushRefuge','BrushGuard','BrushApron','BrushPass','BrushWalk') and rate==240 and a['componentType']==5126 and
                a['count']==241 and not a.get('byteOffset') and not v.get('byteStride') and
                v['byteLength']==size and 0<=start<=len(data)-size,'bad dense study track')
        return list(struct.iter_unpack(form,data[start:start+size]))
    for clip in doc['animations']:
        tracks = {}
        for channel in clip['channels']:
            sampler = clip['samplers'][channel['sampler']]
            target = channel['target']
            keys = track(sampler['input'])
            values = track(sampler['output'])
            require(target['path'] == 'rotation' and len(values) == len(keys) == rate+1 and
                    all(abs(t-i/rate) < 1.e-6 for i,(t,) in enumerate(keys)), 'wrong grid')
            tracks[target['node'],'rotation'] = values
        for i in range(rate+1):
            matrix = rig['mats'](doc['nodes'], parent, {k:v[i] for k,v in tracks.items()})
            def convert(m):
                # Both sides of a linear transform require the Y/Z exchange.
                order = (0,2,1)
                return (rig['cm'](rig['apply'](m, (0.,0.,0.))),
                        tuple(tuple(m[j][k] for j in order) for k in order))
            yield clip['name'], i/rate, {k:convert(matrix[k]) for k in bind}


def compare(expected, actual, reach, limit=.10, bind_delta=None):
    # LBS with unchanged points and weights. Include rest-origin drift. ||delta R||_F bounds
    # displacement per unit vector. A convex blend cannot exceed its worst
    # influence. A terminal bone can rotate without moving any joint origin.
    worst = 0.
    for k, (p, axes) in expected.items():
        q, other = actual[k]
        angle = math.hypot(*(math.dist(a,b) for a,b in zip(axes,other)))
        error = math.dist(p,q) + reach[k]*angle
        if bind_delta:
            error += bind_delta[k]
        require(error <= limit, f'{k} motion error bound {error:.6f} cm')
        worst = max(worst, error)
    return worst


def native(transform, ref):
    def rotation(x):
        q, s = x.rotation, x.scale3d
        require(math.dist((s.x,s.y,s.z),(1.,1.,1.)) < 1.e-6, 'scaled native joint')
        require(abs(math.hypot(q.x,q.y,q.z,q.w)-1.) < 1.e-5, 'invalid rotation')
        return q.x,q.y,q.z,q.w
    x,y,z,w = rotation(ref)
    q = rotation(transform)
    rotate = shared['rotate']
    return shared['xyz'](transform), tuple(rotate(q, rotate((-x,-y,-z,w), v)) for v in IDENTITY)


def match(label, clips):
    actions = {}
    for clip in clips:
        name = clip.get_name().lower()
        hits = [s for s in STUDIES[label][4] if name.split('_')[-1] == s.lower()]
        require(len(hits)==1 and hits[0] not in actions, 'ambiguous clip '+name)
        actions[hits[0]] = clip
    require(set(actions)==set(STUDIES[label][4]), 'missing animation')
    return actions


def review(label, mesh, clips, audit=None):
    import unreal as ue
    checkpoint()
    src = source(label)
    _, _, _, _, genealogy, bind, reach = src
    require(isinstance(mesh,ue.SkeletalMesh), 'expected a skeletal mesh')
    skeleton = mesh.get_editor_property('skeleton')
    actions = match(label, clips)
    for role, clip in actions.items():
        require(isinstance(clip, ue.AnimSequence) and skeleton and clip.get_editor_property('skeleton')==skeleton
                and not clip.get_editor_property('enable_root_motion')
                and clip.get_editor_property('additive_anim_type')==ue.AdditiveAnimationType.AAT_NONE
                and abs(ue.AnimationLibrary.get_sequence_length(clip)-1.) < .002
                and ue.AnimationLibrary.get_num_keys(clip)==STUDIES[label][2]+1, 'unexpected '+role)
    editor = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    bones = editor.list_bones(mesh)
    table = {str(b.name):b for b in bones}
    require(len(table)==len(bones) and bind.keys()<=table.keys() and
            all(str(table[k].parent_name)==p for k,p in genealogy.items()), 'native hierarchy')
    refs = {k:table[k].component_transform for k in bind}
    shared['validate_pose'](bind, {k:shared['xyz'](v) for k,v in refs.items()}, .03, label)
    bind_delta = {k:math.dist(bind[k], shared['xyz'](v)) for k,v in refs.items()}
    opts = ue.AnimPoseEvaluationOptions()
    opts.set_editor_property('optional_skeletal_mesh', mesh)
    opts.set_editor_property('should_retarget', False)
    api = ue.AnimPoseExtensions
    for mode in (ue.AnimDataEvalType.SOURCE, ue.AnimDataEvalType.COMPRESSED):
        opts.set_editor_property('evaluation_type', mode)
        worst = 0.
        count = 0
        for role,t,expected in frames(label,src):
            checkpoint()
            pose = api.get_anim_pose_at_time(actions[role], t, opts)
            require(api.is_valid(pose), 'invalid '+role)
            actual = {k:native(api.get_bone_pose(pose,k,ue.AnimPoseSpaces.WORLD), ref)
                      for k,ref in refs.items()}
            try:
                worst = max(worst,compare(expected,actual,reach,bind_delta=bind_delta))
            except ValueError as e:
                raise ValueError(f'{label} {mode} {role} t={t:.6f} {e}') from e
            if audit:
                audit.frame(role,t,actual)
            count += 1
        if audit:
            def sample(role,t):
                pose = api.get_anim_pose_at_time(actions[role],t,opts)
                require(api.is_valid(pose),'invalid cut '+role)
                return {k:native(api.get_bone_pose(pose,k,ue.AnimPoseSpaces.WORLD),ref)
                        for k,ref in refs.items()}
            ue.log(f'WILD_STUDY {label} mode={mode} {audit.complete(sample,reach)}')
        ue.log(f'WILD_STUDY {label} mode={mode} samples={count} bound_cm={worst:.6f} gameplay=0')


def trial(label, audit=None):
    import unreal as ue
    checkpoint()
    require('-OriginalStudy147' in ue.SystemLibrary.get_command_line().split()
            and ue.SystemLibrary.get_engine_version().startswith('5.9.'), 'private editor only')
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
    path = source(label)[0]
    require(path.resolve()==project/'Local'/'Fauna'/path.name, 'different checkout')
    folder = shared['ROOT']+label+'147'
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    require(not (project/'Content'/folder[6:]).exists() and not assets.does_directory_exist(folder)
            and not assets.list_assets(folder, recursive=True), 'occupied destination')
    params, keep = shared['configure'](ue)
    animation = keep[0].get_editor_property('animation_pipeline')
    animation.set_editor_property('custom_bone_animation_sample_rate', STUDIES[label][2])
    manager = ue.InterchangeManager.get_interchange_manager_scripted()
    data = ue.InterchangeManager.create_source_data(path.as_posix())
    checkpoint()
    imported = list(manager.import_asset(folder, data, params) or [])
    checkpoint()
    require(all(a.get_path_name().startswith(folder+'/') and
                isinstance(a,(ue.SkeletalMesh,ue.Skeleton,ue.MaterialInterface,ue.AnimSequence))
                for a in imported), 'unexpected asset')
    mesh, = [a for a in imported if isinstance(a,ue.SkeletalMesh)]
    skeleton, = [a for a in imported if isinstance(a,ue.Skeleton)]
    require(mesh.get_editor_property('skeleton')==skeleton, 'unexpected existing skeleton')
    review(label, mesh, [a for a in imported if isinstance(a,ue.AnimSequence)],audit)
    return imported


if __name__ == '__main__':
    for label in STUDIES:
        item = source(label)
        count = sum(1 for _ in frames(label,item))
        print(label, 'original study verified', len(item[5]), 'joints', count, 'source poses')
