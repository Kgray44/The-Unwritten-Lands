"""Private, read-only wildlife art inventory. No imports, writes or asset loading.

Run with a project root to report source presence. In UE, pass an already
loaded WildRigStudy to review(). This validates role and skeleton bindings
only. It never publishes, installs, spawns or declares a resident ready.
"""
from pathlib import Path
from typing import NamedTuple
import re
import sys


class Design(NamedTuple):
    species: int
    model: str
    file: str
    joints: tuple[str, ...]
    moves: tuple[str, ...]


def entry(species, model, joints, moves, file=None):
    return Design(species, model, file or model+'.glb', tuple(joints.split()), tuple(moves.split()))


FEET='pelvis chest head front_left front_right rear_left rear_right '
WING='breast head wrist_left wrist_right primary_left primary_right foot_left foot_right tail '
FLY='thorax head wing_left wing_right abdomen '
DEER=FEET+'ear_left ear_right muzzle '
HERD='Rest Browse Watch Walk Flight'
MODELS=(
    entry(0,'SilverGull',WING+'bill','Flap Glide Bank Flare Land Fold Takeoff'),
    entry(1,'VariedThrush',WING+'bill','Perch Hop Call Flush Flap Land'),
    entry(2,'CopperButterfly',FLY+'hind_left hind_right proboscis','Bask Launch Flutter Nectar Fold'),
    entry(3,'LanternBeetle',FLY+'case_left case_right lantern','Rest Open Launch Drift Land Close'),
    entry(4,'StreamTrout','head spine tail_base tail_tip fin_left fin_right','Hold Swim Burst Turn Brake'),
    entry(5,'BrushRabbit',FEET+'ear_left ear_right nose','Feed Listen Bound Duck Enter Turn Hold Withdraw Emerge'),
    entry(6,'PineSquirrel',FEET+'wrist_left wrist_right hock_left hock_right tail_base tail_tip',
          'Watch Feed Bound Land BarkUp BarkDown Pivot Regrip'),
    entry(8,'CoastalStag',DEER+'rack','Rest Browse Watch Walk Flight','CoastalStag-146.glb'),
    entry(8,'CoastalDoe',DEER,HERD),
    entry(8,'CoastalCalf',DEER,HERD+' Follow'),
    entry(7,'Raccoon',FEET+'tail_base tail_tip digit_left digit_right','Walk Sniff Probe Gather BreakForCover'),
    entry(32,'NorthAmericanBeaver',FEET+'tail_base tail_tip',
          'Idle Sniff Sit Walk Run Swim Surface TailSlap Dive TurnInWater HaulOut','north-american-beaver-rigged.glb'),
    entry(33,'RiverOtter',FEET+'tail_base tail_tip spine','Walk Run Swim Surface Dive Roll Slide HaulOut'),
    entry(34,'GreatBlueHeron',WING+'bill neck_base neck_mid neck_top','Wade Fold Strike Flush Glide Land'),
    entry(35,'GreatHornedOwl',WING+'talon_left talon_right','Watch Pivot Launch Flap Glide Grasp'),
    entry(36,'RedFox',FEET+'tail_base tail_tip ear_left ear_right','Survey Walk Run Listen Stalk Pounce'),
    entry(37,'MountainGoat',FEET+'horn_left horn_right','Stand Walk Ascend Descend Land Balance'),
    entry(38,'PacificTreefrog',FEET+'throat','Call Crouch Leap Catch Recover'),
    # Legacy equipment study only. No Province horse slot.
    entry(9,'Horse',FEET+'withers poll muzzle tail_base tail_tip','Idle Walk Trot Canter Run Jump Back Turn'),
)
# V7 owns these. No model paths or persistent IDs are assigned here.
AMBIENT={'Gnat':('Hover','Dart'), 'Bee':('Approach','Alight','Feed','Depart')}


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def norm(text):
    return str(text).strip().casefold()


def missing(names, required):
    found=[norm(n) for n in names]
    require(len(found)==len(set(found)) and not {'','none'}.intersection(found),'duplicate or unnamed role')
    return [r for r in required if norm(r) not in found]


def spec(name):
    matches=[row for row in MODELS if norm(row.model)==norm(name)]
    require(len(matches)==1,'unknown animal or missing variant')
    return matches[0]


def assess(name, landmarks, clips):
    """Use canonical role names only. Shared animations do not prove two actions."""
    row=spec(name)
    joints=missing(landmarks.keys(),row.joints)
    missing(landmarks.values(),())
    motion=missing(clips.keys(),row.moves)
    missing(clips.values(),())
    return dict(animal=row.model,missing_joints=joints,missing_moves=motion)


def review(study):
    """UE 5.9 editor only. Inspect loaded study objects without scanning content."""
    import unreal as ue
    require(isinstance(study,ue.WildRigStudy),'supply an existing Wildlife review DA')
    get=study.get_editor_property
    row=spec(get('animal'))
    require(re.fullmatch('[0-9a-fA-F]{64}',get('source_digest')) and get('review_source').strip(),
            'source identity absent')
    mesh=get('author_body')
    require(isinstance(mesh,ue.SkeletalMesh),'missing body')
    skeleton=mesh.get_editor_property('skeleton')
    require(skeleton,'missing skeleton')
    native=ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem).list_bones(mesh)
    names={norm(b.name) for b in native}
    landmarks=dict(get('landmarks'))
    require(len(native)==len(names) and all(norm(b) in names for b in landmarks.values()),
            'unresolved or ambiguous binding')
    paths={}
    for role,seq in get('reviewed_roles').items():
        require(isinstance(seq,ue.AnimSequence) and seq.get_editor_property('skeleton')==skeleton and
                ue.AnimationLibrary.get_num_keys(seq)>=2 and ue.AnimationLibrary.get_sequence_length(seq)>0.
                and not seq.get_editor_property('enable_root_motion') and
                seq.get_editor_property('additive_anim_type')==ue.AdditiveAnimationType.AAT_NONE,
                'invalid in-place full-body clip '+str(role))
        paths[role]=seq.get_path_name()
    result=assess(row.model,landmarks,paths)
    result['declared_missing']=[str(k) for k in get('missing_roles')]
    return result


def sources(project):
    folder=Path(project)/'Local'/'Fauna'
    for row in MODELS:
        path=folder/row.file
        yield row.model,'Local/Fauna/'+row.file,path.stat().st_size if path.is_file() else 0


if __name__=='__main__':
    for key,path,size in sources(sys.argv[1]):
        print(key,path,str(size)+' bytes, unreviewed here' if size else 'MISSING')
    print('Cosmetic only, V7 owns',*AMBIENT)
