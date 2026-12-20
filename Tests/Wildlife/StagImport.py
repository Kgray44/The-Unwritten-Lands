"""Isolated UE 5.9 Coastal stag import for Core. Importing this module is inert.

Call author() in a private admitted editor session. The stage stays unapproved.
Use inspect_source(path) for a read-only preflight outside the editor.
"""
import hashlib
import json
import math
import os
from pathlib import Path
import re
import runpy
import struct


DIGEST = 'ec21cb3ecf68a2bc5879c4f7a8dc13c4109f370b0aff2bcb7ed43476b4d4060f'
SIZE = 16_503_508
ACTIONS = dict(Rest=4., Browse=3., Watch=3.5, Walk=.75, Flight=.375)
RATE = 192  # 72 flight intervals in 3/8 s. All five authored key grids divide this rate.
ROOT = '/Game/UnwrittenLands/Wildlife/Staging/'
LOD = Path(__file__).resolve().with_name('StagLOD.py')


def check(condition, why):
    if not condition:
        raise ValueError(why)


def key(name):
    return re.sub('[^a-z0-9]', '', str(name).lower())


def cm(p):
    # UE GLTF::ConvertVec3, followed by metres to centimetres.
    return p[0]*100., p[2]*100., p[1]*100.


def rotate(q, p):
    x, y, z, w = q
    a, b, c = p
    i, j, k = 2*(y*c-z*b), 2*(z*a-x*c), 2*(x*b-y*a)
    return a+w*i+y*k-z*j, b+w*j+z*i-x*k, c+w*k+x*j-y*i


def samples(doc, binary, clip=None, steps=4):
    check(steps in (4,8), 'unsupported sample grid')
    """Component-space checks from the exact staged source at shared key times."""
    nodes = doc['nodes']
    parent = {j: i for i, n in enumerate(nodes) for j in n.get('children', [])}
    joints = doc['skins'][0]['joints']
    tracks = {}
    if clip:
        for channel in clip['channels']:
            target = channel['target']
            sampler = clip['samplers'][channel['sampler']]
            output = doc['accessors'][sampler['output']]
            view = doc['bufferViews'][output['bufferView']]
            count = output['count']
            width = {'VEC3': 3, 'VEC4': 4}[output['type']]
            check(count in (49, 73) and view.get('byteStride', width*4) == width*4 and
                  output['componentType'] == 5126 and sampler['interpolation'] == 'LINEAR',
                  'unexpected animation layout')
            start = view.get('byteOffset', 0) + output.get('byteOffset', 0)
            tracks[target['node'], target['path']] = [
                struct.unpack_from('<%df' % width, binary, start+i*((count-1)//steps)*width*4)
                for i in range(steps+1)]
    for i in range(steps+1 if clip else 1):
        pose = {}
        for joint in joints:
            p = (0., 0., 0.)
            j = joint
            while j in parent:
                n = nodes[j]
                t = tracks.get((j, 'translation'))
                r = tracks.get((j, 'rotation'))
                offset = t[i] if t else n.get('translation', (0., 0., 0.))
                if r:
                    p = rotate(r[i], p)
                p = tuple(a+b for a, b in zip(p, offset))
                j = parent[j]
            pose[key(nodes[joint]['name'])] = cm(p)
        yield pose


def inspect_source(path, steps=4):
    path = Path(path)
    check(path.stat().st_size == SIZE, 'wrong CoastalStag-146 length')
    data = path.read_bytes()
    check(hashlib.sha256(data).hexdigest() == DIGEST, 'wrong staged GLB digest')
    magic, version, size, n, kind = struct.unpack_from('<4sIII4s', data)
    check((magic, version, size, kind) == (b'glTF', 2, SIZE, b'JSON'), 'not the staged GLB')
    doc = json.loads(data[20:20+n])
    binary = memoryview(data)[28+n:]
    check(struct.unpack_from('<I4s', data, 20+n) == (len(binary), b'BIN\0'), 'invalid BIN')
    check(len(doc['skins']) == 1 and len(doc['skins'][0]['joints']) == 48 and
          len(doc['meshes']) == 1 and doc['accessors'][5]['count'] == 900000 and
          all('uri' not in x for x in doc['buffers'] + doc['images']), 'not self-contained')
    check(all(not {'rotation', 'scale', 'matrix'}.intersection(n) for n in doc['nodes']),
          'the rest frame must have translation only')
    clips = {a['name']: a for a in doc['animations']}
    check(len(clips) == len(doc['animations']) == 10, 'ambiguous animations')
    doc['animations'] = [clips['Coastal_'+name] for name in ACTIONS]
    bind = next(samples(doc, binary))
    check(len(bind) == 48, 'ambiguous joint names')
    expected = {}
    for action, clip in zip(ACTIONS, doc['animations']):
        for sampler in clip['samplers']:
            time = doc['accessors'][sampler['input']]
            check(time['min'] == [0.] and time['max'] == [ACTIONS[action]] and
                  (ACTIONS[action]*RATE) % (time['count']-1) == 0, 'invalid timing '+action)
        expected[action] = list(samples(doc, binary, clip, steps))
    # Keep the mesh, vertex weights, embedded material maps, licence and BIN
    # byte-for-byte. Only the JSON animation list changes. Never reimport the ten.
    header = json.dumps(doc, separators=(',', ':'), allow_nan=False).encode('utf8')
    header += b' ' * (-len(header) % 4)
    total = 28 + len(header) + len(binary)
    check(total <= SIZE, 'unexpected file expansion')
    filtered = struct.pack('<4sIII4s', magic, version, total, len(header), kind) + header + data[20+n:]
    pivot = (*bind['root'][:2], 100.*doc['accessors'][0]['min'][1])
    return filtered, bind, expected, pivot


def match_clips(clips):
    result = {}
    for clip in clips:
        label = key(clip.get_name())
        found = [s for s in ACTIONS if label.endswith('coastal'+s.lower())]
        check(len(found) == 1 and found[0] not in result, 'unexpected sequence '+label)
        result[found[0]] = clip
    check(result.keys() == ACTIONS.keys(), 'expected exactly five Coastal sequences')
    return result


def xyz(transform):
    v = transform.translation
    return v.x, v.y, v.z


def validate_pose(expected, actual, tolerance, label):
    errors = {bone: math.dist(point, actual[bone]) for bone, point in expected.items()}
    check(all(e <= tolerance for e in errors.values()), f'{label} mismatch in cm {max(errors.items(), key=lambda x: x[1])}')
    return max(errors.values())


def configure(ue):
    generic = ue.InterchangeGenericAssetsPipeline()
    gltf = ue.InterchangeGLTFPipeline()
    for name in ('use_source_name_for_asset', 'scene_name_sub_folder', 'asset_type_sub_folders'):
        generic.set_editor_property(name, False)
    rig = generic.get_editor_property('common_skeletal_meshes_and_animations_properties')
    rig.set_editor_property('try_auto_select_skeleton', False)
    rig.set_editor_property('import_only_animations', False)
    rig.set_editor_property('use_t0_as_ref_pose', False)
    check(not rig.get_editor_property('skeleton'), 'requires a fresh skeleton')
    mesh = generic.get_editor_property('mesh_pipeline')
    mesh.set_editor_property('import_static_meshes', False)
    mesh.set_editor_property('import_skeletal_meshes', True)
    mesh.set_editor_property('create_physics_asset', False)
    mat = generic.get_editor_property('material_pipeline')
    mat.set_editor_property('import_materials', True)
    mat.set_editor_property('reuse_existing_materials', False)
    mat.set_editor_property('create_new_materials', True)
    mat.get_editor_property('texture_pipeline').set_editor_property('import_textures', True)
    animation = generic.get_editor_property('animation_pipeline')
    animation.set_editor_property('import_animations', True)
    animation.set_editor_property('import_bone_tracks', True)
    animation.set_editor_property('use30_hz_to_bake_bone_animation', False)
    animation.set_editor_property('custom_bone_animation_sample_rate', RATE)
    # Let the native stack create the soft paths. Keep the transient objects
    # alive until ImportAsset returns its synchronous result.
    stack = ue.InterchangePipelineStackOverride()
    stack.add_pipeline(generic)
    stack.add_pipeline(gltf)
    params = ue.ImportAssetParameters()
    params.set_editor_property('override_pipelines', stack.get_editor_property('override_pipelines'))
    params.set_editor_property('is_automated', True)
    params.set_editor_property('replace_existing', False)
    params.set_editor_property('follow_redirectors', False)
    params.set_editor_property('force_show_dialog', False)
    return params, (generic, gltf, stack)


def inspect_native(ue, mesh, clips, bind, expected, lod, *, reduced=False):
    editor = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    bones = lod['method'](editor, 'listbones')(mesh)
    names = {key(b.name): str(b.name) for b in bones}
    check(len(names) == len(bones) and set(bind) <= names.keys(), 'missing or ambiguous joint')
    landmarks = lod['anatomy'](list(names.values()))
    reference = {key(b.name): xyz(b.component_transform) for b in bones}
    worst = validate_pose(bind, reference, .1, 'bind')
    skeleton = mesh.get_editor_property('skeleton')
    check(skeleton, 'unbound body')
    opts = ue.AnimPoseEvaluationOptions()
    opts.set_editor_property('optional_skeletal_mesh', mesh)
    opts.set_editor_property('should_retarget', False)
    opts.set_editor_property('extract_root_motion', False)
    mode = ue.AnimDataEvalType.COMPRESSED if reduced else ue.AnimDataEvalType.RAW
    opts.set_editor_property('evaluation_type', mode)
    check(opts.get_editor_property('evaluation_type')==mode, 'wrong evaluation mode')
    for role, clip in clips.items():
        check(clip.get_editor_property('skeleton') == skeleton, role+' skeleton mismatch')
        check(not clip.get_editor_property('enable_root_motion') and
              not clip.get_editor_property('force_root_lock') and
              clip.get_editor_property('additive_anim_type') == ue.AdditiveAnimationType.AAT_NONE,
              role+' changes the authored motion')
        length = ue.AnimationLibrary.get_sequence_length(clip)
        keys = ue.AnimationLibrary.get_num_keys(clip)
        check(abs(length-ACTIONS[role]) < .002 and keys == 1 + int(RATE*ACTIONS[role]),
              f'{role} import timing {length}s / {keys} keys')
        error = 0.
        steps = len(expected[role])-1
        check(steps in (4,8) and (not reduced or steps==8), 'wrong role grid')
        for i, target in enumerate(expected[role]):
            pose = ue.AnimPoseExtensions.get_anim_pose_at_time(clip, length*i/steps, opts)
            check(ue.AnimPoseExtensions.is_valid(pose), role+' invalid pose')
            positions = {k: xyz(ue.AnimPoseExtensions.get_bone_pose(pose, names[k], ue.AnimPoseSpaces.WORLD))
                         for k in target}
            error = max(error, validate_pose(target, positions, .25, f'{role} {i}/{steps} {mode}'))
        name = 'STAG_REDUCED' if reduced else 'STAG_CLIP'
        measure = 'compressed_cm' if reduced else 'raw_cm'
        ue.log(f'{name} role={role} path={clip.get_path_name()} seconds={length} keys={keys} {measure}={error:.4f} probes={steps+1}')
    ue.log(f'STAG_BIND skeleton={skeleton.get_path_name()} max_cm={worst:.4f}')
    return landmarks


def author(tag='Coastal146', save=False):
    """Core only. One fresh, unapproved staging folder per isolated run."""
    import unreal as ue
    check(re.fullmatch(r'Coastal146[A-Za-z0-9]{0,12}', tag), 'invalid staging tag')
    check(ue.SystemLibrary.get_engine_version().startswith('5.9.'), 'requires UE 5.9')
    flags = ue.SystemLibrary.get_command_line().split()
    check('-AuthorCoastal146' in flags, 'requires explicit authoring session')
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
    folder = ROOT+tag
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    tools = ue.AssetToolsHelpers.get_asset_tools()
    lod = runpy.run_path(str(LOD))
    trial_type = ue.WildStagSet
    manager = ue.InterchangeManager.get_interchange_manager_scripted()
    params, keep_alive = configure(ue)

    def checkpoint():
        token = os.environ.get('UNWRITTEN_REVIEW_YIELD')
        check(not token or not Path(token).exists(), 'player priority')

    checkpoint()
    # Refuse even an incomplete previous trial, loose files or unsaved assets.
    staging = project/'Content'/folder.removeprefix('/Game/')
    check(not staging.exists() and not assets.does_directory_exist(folder) and
          not assets.list_assets(folder, recursive=True), 'use a fresh stage')
    source = project/'Local'/'Fauna'/'CoastalStag-146.glb'
    data, bind, expected, pivot = inspect_source(source, steps=8)
    scratch = source.with_name(tag+'-Five.glb')
    with scratch.open('xb') as out:
        check(out.write(data) == len(data), 'short filtered write')
    ue.log(f'STAG_INPUT sha256={DIGEST} five={hashlib.sha256(data).hexdigest()} bytes={len(data)}')
    checkpoint()
    src = ue.InterchangeManager.create_source_data(scratch.as_posix())
    check(src and keep_alive, 'Interchange source unavailable')
    imported = list(manager.import_asset(folder, src, params) or [])
    checkpoint()
    accepted = (ue.SkeletalMesh, ue.Skeleton, ue.AnimSequence, ue.Texture2D, ue.MaterialInterface)
    for obj in imported:
        check(isinstance(obj, accepted) and obj.get_path_name().startswith(folder+'/'),
              'unexpected import '+str(obj))
    bodies = [obj for obj in imported if isinstance(obj, ue.SkeletalMesh)]
    clips = match_clips([obj for obj in imported if isinstance(obj, ue.AnimSequence)])
    check(len(bodies) == 1, 'expected one author mesh')
    body = bodies[0]
    skeleton = body.get_editor_property('skeleton')
    check([obj for obj in imported if isinstance(obj, ue.Skeleton)] == [skeleton], 'foreign skeleton')
    check(any(isinstance(obj, ue.MaterialInterface) for obj in imported) and
          sum(isinstance(obj, ue.Texture2D) for obj in imported) >= 3, 'check embedded maps')
    landmarks = inspect_native(ue, body, clips, bind, expected, lod)
    checkpoint()
    reduced = lod['author'](body.get_path_name().split('.')[0], folder+'/SK_CoastalReduced')
    checkpoint()
    check(landmarks==inspect_native(ue,reduced,clips,bind,expected,lod,reduced=True),
          'changed reduced landmarks')
    checkpoint()
    factory = ue.DataAssetFactory()
    factory.set_editor_property('data_asset_class', trial_type)
    trial = tools.create_asset('DA_CoastalStag', folder, trial_type, factory)
    check(trial and trial.get_path_name() == folder+'/DA_CoastalStag.DA_CoastalStag', 'stage collision')
    fields = dict(approved_for_trial=False, approved_for_play=False, body=reduced, neck=landmarks[4], toes=landmarks[:4],
                  forward_correction_degrees=-90., ground_pivot=ue.Vector(*pivot))
    fields.update({name.lower(): clip for name, clip in clips.items()})
    for field, value in fields.items():
        trial.set_editor_property(field, value)
    check(not trial.get_editor_property('approved_for_trial') and
          not trial.get_editor_property('approved_for_play') and trial.get_editor_property('body') == reduced and
          all(trial.get_editor_property(k.lower()) == c for k, c in clips.items()) and
          [str(x) for x in trial.get_editor_property('toes')] == landmarks[:4] and
          str(trial.get_editor_property('neck')) == landmarks[4], 'binding readback failed')
    if save:
        # Only objects returned by this call and the two new objects, DA last.
        for obj in [*imported, reduced, trial]:
            checkpoint()
            check(assets.save_loaded_asset(obj, False), 'failed to save '+obj.get_path_name())
    ue.log(f'STAG_DRAFT path={trial.get_path_name()} pivot_cm={pivot} yaw=-90 approved=0 save={int(save)}')
    return trial


if __name__ == '__main__':
    import sys
    if '--inspect' in sys.argv:
        payload, _, _, ground = inspect_source(sys.argv[sys.argv.index('--inspect')+1])
        print('Coastal five in memory', len(payload), hashlib.sha256(payload).hexdigest(), 'pivot cm', ground)
    else:
        import unreal
        args = unreal.SystemLibrary.get_command_line().split()
        stage = next((a.split('=', 1)[1] for a in args if a.startswith('-CoastalStage=')), 'Coastal146')
        author(stage, save='-SaveCoastal146' in args)
