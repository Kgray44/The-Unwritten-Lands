"""One original body on the signed 101 / 451 approach. No census or asset saves."""
from pathlib import Path
import hashlib
import runpy

HERE=Path(__file__).resolve().parent
land=runpy.run_path(str(HERE/'PineLandingImport.py'))
exit_study=runpy.run_path(str(HERE/'PineSpringImport.py'))
spring=exit_study['spring']
landing=spring.land
review=exit_study['review']
check=review['require']
LABEL='PineWindfall'
ROLES=landing.ROLES+spring.ROLES
PIN=(481524,'d21dd70e5b7edd7ea15e19953033f4284ac1ed951b280b1ddbb71407c15a8c7b',96,43,ROLES)
review['STUDIES'][LABEL]=PIN


def encode():
    check(landing.RATE==spring.RATE==96 and len(set(ROLES))==6,'clip grid')
    mesh=landing.esc['art']['build']()
    bind=landing.esc['binding'](mesh)
    motions={k:lambda t,role=k:landing.sample(bind,role,t)[0] for k in landing.ROLES}
    motions.update({k:lambda t,role=k:spring.pose(bind,role,t)[0] for k in spring.ROLES})
    return landing.stage['encode'](mesh,motions,'PineSquirrel','PineCoat','PineBody',rate=96)


class Crossing:
    def __init__(self):
        self.arrive=land['Contacts']()
        self.depart=exit_study['Catch']()
        self.joins={}
        self.n=0

    def frame(self,role,t,pose):
        check(self.n<582 and (role,t)==(ROLES[self.n//97],(self.n%97)/96),'missing or reordered phase')
        self.n+=1
        if (role,t) in ((ROLES[1],1.),(ROLES[2],0.)):
            self.joins[role]=pose
        (self.arrive if role in landing.ROLES else self.depart).frame(role,t,pose)

    def complete(self,sample,reach):
        check(self.n==582,'incomplete crossing')
        join=review['compare'](self.joins[ROLES[1]],self.joins[ROLES[2]],reach,.025)
        a=self.arrive.complete(sample,reach)
        b=self.depart.complete(sample,reach)
        self.n=0
        self.joins.clear()
        return f'bridge_cm={join:.7f} arrival=[{a}] departure=[{b}]'


def verify(raw):
    # Same packed bone transforms at every author key as the two separate
    # studies tested against the four wood tiers, including both sides of the join.
    src=review['checked'](LABEL,raw)
    audit=Crossing()
    frames=review['frames'](LABEL,src)
    for study in (land,exit_study):
        _,control=study['source']()
        for old in study['review']['frames'](study['LABEL'],control):
            now=next(frames)
            check(old==now,'changed clip or skeleton')
            audit.frame(*now)
    check(next(frames,None) is None,'extra samples')
    review['compare'](audit.joins[ROLES[1]],audit.joins[ROLES[2]],src[-1],.0001)
    check(audit.n==582,'incomplete source')
    print('PASS one 43-joint squirrel, six unchanged actions, 582 keys',hashlib.sha256(raw).hexdigest())


def export():
    review['checkpoint']()
    raw=encode()
    verify(raw)
    review['checkpoint']()
    runpy.run_path(str(HERE/'ExportStudies.py'))['save'](LABEL+'-147.glb',[raw])
    review['source'](LABEL)


def crossing(rate=60):
    import struct
    rows=[]
    count={60:95,24:38}[rate]
    for j in range(count):
        t=j/rate
        for k,length in enumerate((landing.FLIGHT_SECONDS,landing.BRACE_SECONDS,*spring.DURATION)):
            if t<length:
                phase=t/length
                c,f,_,n=(landing if k<2 else spring).frame(ROLES[k],phase)
                origin=landing.sub(c,landing.mul(n,6.4))
                rows.append(struct.pack('<I10f',k,phase,*origin,*f,*n))
                break
            t-=length
    check(len(rows)==count,'frame count')
    return b''.join(rows)


def retain():
    """Explicit unscheduled save in the private empty staging project only."""
    import unreal as ue
    root=HERE.parents[1]
    flags=set(ue.SystemLibrary.get_command_line().split())
    check(root.name.startswith('Fauna') and root.parent.name=='Tests' and
          not any((root/f).exists() for f in ('Source','.git','Content/UnwrittenLands/Worlds')) and
          {'-WildDraft','-SavePineDraft','-unattended','-RenderOffscreen','-SaveToUserDir'}<=flags,
          'fresh private project only')
    draft,objects=stage()
    study=dict(PIN=PIN,LABEL=LABEL,review=review)
    coat=runpy.run_path(str(HERE/'BrushWalkCoat.py'))['pine_coat'](draft,study)
    assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    folder=review['shared']['ROOT']+LABEL+'147/'
    for part in (coat,*objects,draft):
        review['checkpoint']()
        check(part.get_path_name().startswith(folder) and assets.save_loaded_asset(part,False),
              'could not retain '+part.get_path_name())
    ue.log('PINE_REVIEW retained unapproved '+draft.get_path_name())
    return draft,objects


def stage():
    import unreal as ue
    check('-PineWindfallReview' in ue.SystemLibrary.get_command_line().split(),'private windfall review required')
    objects=review['trial'](LABEL,Crossing())
    mesh,=[a for a in objects if isinstance(a,ue.SkeletalMesh)]
    roles=review['match'](LABEL,[a for a in objects if isinstance(a,ue.AnimSequence)])
    folder=review['shared']['ROOT']+LABEL+'147'
    name='DA_'+LABEL
    assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
    check(not assets.does_asset_exist(folder+'/'+name),'occupied squirrel study')
    factory=ue.DataAssetFactory()
    factory.set_editor_property('data_asset_class',ue.WildRigStudy)
    draft=ue.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,ue.WildRigStudy,factory)
    check(draft and draft.get_path_name()==folder+'/'+name+'.'+name,'different destination')
    for prop,value in dict(animal=LABEL,author_body=mesh,source_digest=PIN[1],
                           review_source=LABEL+'-147.glb',reviewed_roles=roles).items():
        draft.set_editor_property(prop,value)
    check(len(draft.get_editor_property('reviewed_roles'))==6 and
          not draft.get_editor_property('approved_for_brush_walk'),'bad draft')
    ue.log('PINE_DRAFT clips=6 saved=0 resident=0 '+draft.get_path_name())
    return draft,objects


if __name__=='__main__':
    verify(encode())
