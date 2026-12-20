"""Private single-resident composite. No world, resident or geometry edits."""
from pathlib import Path
import runpy

here=Path(__file__).resolve().parent
motion=runpy.run_path(str(here/'BrushWalk.py'))
passage=runpy.run_path(str(here/'BrushPassImport.py'))
apron=passage['apron']
review,require=apron['review'],apron['require']
LABEL,ROLES,RATE=(motion[k] for k in ('LABEL','ROLES','RATE'))
PIN=(1965340,'8341b08fa9e0a8f6f3a773ea7f129371a46673aadb8ca0516587c3d912a913ac',
     RATE,27,ROLES)
review['STUDIES'][LABEL]=PIN


def export():
    review['checkpoint']()
    raw=motion['study']()
    review['checked'](LABEL,raw)
    review['checkpoint']()
    runpy.run_path(str(here/'ExportStudies.py'))['save'](LABEL+'-147.glb',[raw])
    review['source'](LABEL)


class Walk(passage['Passage']):
    label,roles=LABEL,ROLES
    joins=passage['Passage'].joins+(('Bound','EnterFold'),('EnterFold','LowIn'),
        ('BraceLeft','LowHold'),('BraceRight','LowHold'),
        ('LowHold','FinishLeft'),('LowHold','FinishRight'),
        ('FinishLeft','LowOut'),('FinishRight','LowOut'))

    def complete(self,sample,reach):
        errors=[]
        for side in ('Left','Right'):
            stopped=sample('Pivot'+side,motion['guard']['CUT'])
            errors.append(review['compare'](stopped,self.ends['Brace'+side,0.],reach,.025))
        duration=motion['DURATION']
        # Additional off-grid tests are mandatory at host timestamps.
        probes={'EnterFold':[i/24./duration for i in range(1,4)]+[motion['FOLD']/duration],
                'LowIn':[(i/24.-duration)/.43 for i in range(4,14)]}
        for side in ('Left','Right'):
            probes['Finish'+side]=[i/24./.26 for i in range(1,7)]
            probes['Brace'+side]=[.47,.5,.53,1./24./.12,2./24./.12]
        count=0
        for role,tracks,matrices in apron['angles']['decode'](self.raw):
            for t in probes.get(role,()):
                review['checkpoint']()
                require(0.<t<1.,'probe outside action')
                self.compare(apron['prior']['evaluate'](tracks,matrices,reach,t),sample(role,t))
                count+=1
        require(count==36,'missing clock')
        return super().complete(sample,reach)+f' hold_cm={max(errors):.6f} clock_probes={count}'


def audit():
    import unreal as ue
    require('-OriginalStudy147' in ue.SystemLibrary.get_command_line().split()
            and ue.SystemLibrary.get_engine_version().startswith('5.9.'),'private study only')
    return Walk(review['source'](LABEL)[0].read_bytes())


def trial():
    return review['trial'](LABEL,audit())


def inspect(mesh,clips):
    return review['review'](LABEL,mesh,clips,audit())
