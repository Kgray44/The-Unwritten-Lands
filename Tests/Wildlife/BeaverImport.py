"""Private terrestrial review of an explicitly approved Grab3D rigged beaver.

No download, no global pipeline changes, no public content or gameplay hooks.
Invoke inspect(path, sha256) first. Core supplies the local file digest and
confirms the source, licence and joints. Use author() only in an admitted UE
session. Presence of a clip never certifies a natural gait or a water action.
"""
import hashlib
import json
import math
import os
from pathlib import Path
import re
import runpy
import struct


SOURCE = 'https://grab3d.com/models/animals/north-american-beaver/'
APPROVED = 'd923309056db5708ce296e1486c71273450804675fa3574b26d2f9b37e52d115'
FILENAME = 'north-american-beaver-rigged.glb'
STAGE = '/Game/UnwrittenLands/Wildlife/Staging/'
LAND = ('idle', 'sniff', 'sit', 'walk', 'run')
WATER = ('Swim', 'Surface', 'TailSlap', 'Dive', 'TurnInWater', 'HaulOut')
PAWS = ('front_left', 'front_right', 'rear_left', 'rear_right')
REQUIRED = (*PAWS, 'chest', 'pelvis', 'head', 'tail_base', 'tail_tip')
SHARED = runpy.run_path(str(Path(__file__).with_name('StagImport.py')))
check, key = SHARED['check'], SHARED['key']


def inspect(path, sha256):
    path = Path(path)
    check(path.suffix.lower() == '.glb' and 20 < path.stat().st_size <= 64*1024**2, 'GLB size')
    check(re.fullmatch('[0-9a-fA-F]{64}', sha256), 'supply the approved file digest')
    digest = hashlib.sha256()
    with path.open('rb') as src:
        for chunk in iter(lambda: src.read(262144), b''):
            digest.update(chunk)
        check(digest.hexdigest() == sha256.lower(), 'unapproved GLB')
        src.seek(0)
        magic, version, total, size, kind = struct.unpack('<4sIII4s', src.read(20))
        check((magic, version, total, kind) == (b'glTF', 2, path.stat().st_size, b'JSON')
              and 0 < size <= min(4*1024**2, total-28), 'GLB header')
        doc = json.loads(src.read(size))
        check(struct.unpack('<I4s', src.read(8)) == (total-28-size, b'BIN\0'), 'BIN length')
    check(len(doc['skins']) == len(doc['meshes']) == len(doc['buffers']) == 1 and
          all('uri' not in entry for entry in doc['buffers']+doc.get('images', [])), 'embedded single skin only')
    check(any(node.get('extras', {}).get('license') == 'CC0-1.0' and
              node['extras'].get('source') == 'grab3d.com' for node in doc['nodes']), 'verify provenance')
    joints = doc['skins'][0]['joints']
    names = [doc['nodes'][i]['name'] for i in joints]
    check(16 <= len(names) <= 128 and len(set(map(key, names))) == len(names), 'joint count or collision')
    check(len(doc['animations']) == len(LAND) and
          {key(a['name']) for a in doc['animations']} == set(LAND), 'wrong rigged variant')
    lengths = {}
    for clip in doc['animations']:
        role = key(clip['name'])
        check(all(ch['target']['node'] in joints for ch in clip['channels']), role+' non-skeletal track')
        durations = [doc['accessors'][s['input']]['max'][0] for s in clip['samplers']]
        check(durations and all(0 < t <= 20 for t in durations), role+' duration')
        lengths[role] = max(durations)
    return names, lengths


def anatomy(positions, parents, mapping):
    """Component cm. Require four distinct limb ends and a chained paddle."""
    check(set(mapping) == set(REQUIRED) and len(set(mapping.values())) == len(REQUIRED), 'landmark roles')
    check(set(mapping.values()) <= positions.keys(), 'unresolved landmark')
    p = {role: positions[name] for role, name in mapping.items()}
    check(all(len(v) == 3 and all(map(math.isfinite, v)) for v in p.values()), 'nonfinite position')

    def chain(child):
        seen = set()
        while child in parents:
            check(child not in seen, 'cyclic skeleton')
            seen.add(child)
            child = parents[child]
        return seen

    check(mapping['tail_base'] in chain(mapping['tail_tip']), 'tail discontinuity')
    for foot in PAWS:
        lineage = chain(mapping[foot])
        check(len(lineage) >= 3 and not any(mapping[k] in lineage for k in PAWS if k != foot),
              'missing independent limb '+foot)
    dx, dy = (p['chest'][i]-p['pelvis'][i] for i in range(2))
    length = math.hypot(dx, dy)
    check(10. < length < 85., 'inspect centimetres and chest direction')
    def ahead(a, b):
        return ((p[a][0]-p[b][0])*dx+(p[a][1]-p[b][1])*dy)/length
    for side in ('left', 'right'):
        check(ahead('front_'+side, 'rear_'+side) > 4., 'reversed limb pair')
    check(ahead('tail_base', 'tail_tip') > 5. and ahead('head', 'pelvis') > length,
          'inspect muzzle and paddle orientation')
    for stem, above in [('front_', 'chest'), ('rear_', 'pelvis')]:
        left, right = p[stem+'left'], p[stem+'right']
        check(max(left[2], right[2]) < p[above][2] and
              abs((left[0]-right[0])*dy-(left[1]-right[1])*dx)/length > 2., 'paw separation')
    return -math.degrees(math.atan2(dy, dx))


def inspect_stride(poses):
    # Reject static legs or a pure rigid slide. A range test cannot prove contact.
    motion = {}
    for foot in PAWS:
        path = [tuple(a-b for a, b in zip(p[foot], p['pelvis'])) for p in poses]
        motion[foot] = max(math.dist(path[0], q) for q in path)
        check(math.isfinite(motion[foot]) and motion[foot] > .5, 'stationary paw '+foot)
    return motion


def author(sha256, landmarks, tag='Beaver146', save=False):
    import unreal as ue
    check('-AuthorBeaver146' in ue.SystemLibrary.get_command_line().split() and
          ue.SystemLibrary.get_engine_version().startswith('5.9.'), 'private UE 5.9 session')
    check(re.fullmatch('Beaver146[A-Za-z0-9]{0,12}', tag), 'invalid tag')
    project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
    check(sha256.lower() == APPROVED, 'unexpected beaver source')
    source = project/'Local'/'Fauna'/FILENAME
    folder = STAGE+tag
    assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    study_type = ue.WildRigStudy
    def checkpoint():
        token = os.environ.get('UNWRITTEN_REVIEW_YIELD')
        check(not token or not Path(token).exists(), 'player priority')
    checkpoint()
    check(not (project/'Content'/folder[6:]).exists() and not assets.does_directory_exist(folder)
          and not assets.list_assets(folder, recursive=True), 'occupied destination')
    names, lengths = inspect(source, sha256)
    check(set(landmarks) == set(REQUIRED) and len(set(landmarks.values())) == len(REQUIRED) and
          set(landmarks.values()) <= set(names), 'select distinct source joints before import')
    manager = ue.InterchangeManager.get_interchange_manager_scripted()
    params, keep = SHARED['configure'](ue)
    # Use this file's native Interchange frame grid, never the stag's 192 Hz.
    keep[0].get_editor_property('animation_pipeline').set_editor_property('custom_bone_animation_sample_rate', 0)
    src = ue.InterchangeManager.create_source_data(source.as_posix())
    imported = list(manager.import_asset(folder, src, params) or [])
    checkpoint()
    accepted = (ue.SkeletalMesh, ue.Skeleton, ue.AnimSequence, ue.Texture2D, ue.MaterialInterface)
    check(all(isinstance(a, accepted) and a.get_path_name().startswith(folder+'/') for a in imported), 'unexpected object')
    mesh, = [a for a in imported if isinstance(a, ue.SkeletalMesh)]
    skeleton, = [a for a in imported if isinstance(a, ue.Skeleton)]
    check(skeleton == mesh.get_editor_property('skeleton'), 'body skeleton mismatch')
    editor = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
    bones = editor.list_bones(mesh)
    native = {key(b.name): str(b.name) for b in bones}
    check(len(native) == len(bones) and set(map(key, names)) <= native.keys(), 'missing joint')
    actual = {role: native[key(name)] for role, name in landmarks.items()}
    positions = {str(b.name): SHARED['xyz'](b.component_transform) for b in bones}
    parents = {str(b.name): str(b.parent_name) for b in bones if str(b.parent_name) in positions}
    yaw = anatomy(positions, parents, actual)
    options = ue.AnimPoseEvaluationOptions()
    options.set_editor_property('optional_skeletal_mesh', mesh)
    options.set_editor_property('should_retarget', False)
    clips = {}
    for clip in (a for a in imported if isinstance(a, ue.AnimSequence)):
        role = key(clip.get_name())
        check(role in LAND and role not in clips and clip.get_editor_property('skeleton') == skeleton and
              not clip.get_editor_property('enable_root_motion') and
              clip.get_editor_property('additive_anim_type') == ue.AdditiveAnimationType.AAT_NONE, 'unexpected clip '+role)
        seconds = ue.AnimationLibrary.get_sequence_length(clip)
        check(abs(seconds-lengths[role]) < .002 and ue.AnimationLibrary.get_num_keys(clip) >= 2, role+' timing')
        if role in ('walk', 'run'):
            poses = []
            for i in range(17):
                pose = ue.AnimPoseExtensions.get_anim_pose_at_time(clip, seconds*i/16., options)
                check(ue.AnimPoseExtensions.is_valid(pose), 'invalid '+role)
                poses.append({r: SHARED['xyz'](ue.AnimPoseExtensions.get_bone_pose(pose, n, ue.AnimPoseSpaces.WORLD))
                              for r, n in actual.items()})
            ue.log(f'BEAVER_STRIDE role={role} relative_cm={inspect_stride(poses)}')
        clips[role] = clip
    check(set(clips) == set(LAND), 'incomplete terrestrial set')
    checkpoint()
    factory = ue.DataAssetFactory()
    factory.set_editor_property('data_asset_class', study_type)
    study = ue.AssetToolsHelpers.get_asset_tools().create_asset('DA_BeaverStudy', folder, study_type, factory)
    check(study and study.get_path_name() == folder+'/DA_BeaverStudy.DA_BeaverStudy', 'failed draft')
    for field, value in dict(review_source=SOURCE, source_digest=sha256.lower(), animal='NorthAmericanBeaver',
                             author_body=mesh, landmarks=actual, reviewed_roles=clips, missing_roles=list(WATER)).items():
        study.set_editor_property(field, value)
    check(study.get_editor_property('author_body') == mesh and len(study.get_editor_property('landmarks')) == 9 and
          len(study.get_editor_property('reviewed_roles')) == 5, 'draft readback')
    if save:
        for asset in [*imported, study]:
            checkpoint()
            check(assets.save_loaded_asset(asset, False), 'save failed '+asset.get_path_name())
    ue.log(f'BEAVER_STUDY path={study.get_path_name()} yaw={yaw:.2f} water=0 gameplay=0')
    return study
