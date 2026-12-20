"""Private short exit on the existing BrushBody. No game binding or install."""
from pathlib import Path
import math
import runpy

here=Path(__file__).resolve().parent
study=runpy.run_path(str(here/'BrushApron.py'))
prior=runpy.run_path(str(here/'RefugePlayback.py'))
review,require,angles=(prior[k] for k in ('review','require','angles'))
LABEL,ROLES,RATE=(study[k] for k in ('LABEL','ROLES','RATE'))
PIN=(554040,'5bf091d49d49bbd8ebe75b22d17aa461a3ad1475792e095193bb7746d72d4f48',
     RATE,27,ROLES)
review['STUDIES'][LABEL]=PIN


def export():
    review['checkpoint']()
    raw=study['study']()
    review['checked'](LABEL,raw)
    review['checkpoint']()
    runpy.run_path(str(here/'ExportStudies.py'))['save'](LABEL+'-147.glb',[raw])
    review['source'](LABEL)


def probes(name):
    if name=='LastStep':
        return prior['probes']('LowOut')
    if name=='Attend':
        return prior['probes']('PivotRight')
    return prior['probes'](name)


class Apron(prior['control']['Contact']):
    label,roles=LABEL,ROLES
    joins=(('LowHold','LowHold'),('LowHold','LowOut'),('Brake','LowHold'),
               ('LowHold','Attend'),('Attend','LastStep'),('LastStep','Recover'))

    def __init__(self,raw):
        self.raw=raw
        self.src=review['checked'](self.label,raw)
        super().__init__()

    def reset(self):
        super().reset()
        self.reference=review['frames'](self.label,self.src)
        self.worst=0.

    def compare(self,expected,actual):
        require(actual.keys()==expected.keys() and all(math.isfinite(x)
                for p,axes in actual.values() for row in (p,*axes) for x in row),'bad joint frame')
        self.worst=max(self.worst,review['compare'](expected,actual,self.src[-1],.055))

    def frame(self,role,t,actual):
        name,stamp,expected=next(self.reference)
        require((role,t)==(name,stamp),'unmatched clip')
        self.compare(expected,actual)
        # Existing Contact knows the three earlier arcs. Add only the
        # new LastStep lift, in body cm. Both endpoints are unmodified.
        if role=='LastStep' and 0.<t<1.:
            lift=6.24*t*(1.-t)/self.size
            actual={k:((x,y,z+lift),q) for k,((x,y,z),q) in actual.items()}
        super().frame(role,t,actual)

    def complete(self,sample,reach):
        require(self.count==len(self.roles)*(RATE+1) and next(self.reference,None) is None,
                'incomplete sample grid')
        count=0
        for name,tracks,matrices in angles['decode'](self.raw):
            for t in probes(name):
                review['checkpoint']()
                self.compare(prior['evaluate'](tracks,matrices,reach,t),sample(name,t))
                count+=1
        errors=[review['compare'](self.ends[a,1.],self.ends[b,0.],reach,.025) for a,b in self.joins]
        stop=sample('LowOut',study['refuge']['STOP'])
        errors.append(review['compare'](stop,self.ends['Brake',0.],reach,.025))
        result=(f'poses={self.count} extra={count} sole_cm={self.low:.6f} '
                f'join_cm={max(errors):.6f} pose_cm={self.worst:.6f} installed=0')
        self.reset()
        return result


def audit():
    import unreal as ue
    require('-OriginalStudy147' in ue.SystemLibrary.get_command_line().split()
            and ue.SystemLibrary.get_engine_version().startswith('5.9.'),'private study only')
    return Apron(review['source'](LABEL)[0].read_bytes())


def trial():
    return review['trial'](LABEL,audit())


def inspect(mesh,clips):
    return review['review'](LABEL,mesh,clips,audit())
