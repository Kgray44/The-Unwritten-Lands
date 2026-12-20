"""Private 454 rig staging. Extends BrushRefugeImport without importing NumPy.

Core can call trial() once on a new staging folder, or inspect(mesh,clips)
for explicitly selected study assets. Does not bind a resident or save.
"""
from pathlib import Path
import math
import runpy

here = Path(__file__).resolve().parent
control = runpy.run_path(str(here/'BrushRefugeImport.py'))
angles = runpy.run_path(str(here/'TestBrushTurn.py'))
label = control['LABEL']
review,study,require = (control[k] for k in ('review','study','require'))
roles = study['ROLES'][6:]
rate = study['RATE']
# OriginalReview permits up to .03 cm reference origin change per bone.
# Preserve .10 mm of the .9308 mm fitted margin after that allowance.
LIMIT = .055
size = study['prior']['scale'](study['KEY'])
remainder = .09308-size*(LIMIT+.03)


def evaluate(tracks,matrices,names,t):
    # Shortest-arc SLERP. Bake residuals in original component cm, exactly
    # the convention used by the native reader for both evaluation modes.
    frame = t*rate
    i = min(rate-1,math.floor(frame))
    u = frame-i
    def rotation(keys):
        a,b = keys[i:i+2]
        theta = math.acos(min(1.,angles['rig']['dot'](a,b)))
        if theta<1.e-8:
            return a
        f,g = math.sin(theta*(1.-u))/math.sin(theta),math.sin(theta*u)/math.sin(theta)
        return tuple(x*f+y*g for x,y in zip(a,b))
    m = matrices({k:rotation(v) for k,v in tracks.items()})
    order = (0,2,1)
    def pose(a):
        return (angles['rig']['cm'](angles['rig']['apply'](a,(0.,0.,0.))),
                tuple(tuple(a[r][c] for r in order) for c in order))
    return {k:pose(m[k]) for k in names}


def probes(role):
    # Midpoints between authored keys. Also check off-grid game times in
    # the blocked escape, including the last accepted point before stopping.
    times = {(i+.5)/rate for i in range(rate)}
    if role.startswith('Pivot'):
        times.update(i/24./.26 for i in range(1,7))
    if role in ('LowIn','LowOut','Retreat'):
        times.update((i/24.-.26)/.43 for i in range(7,17))
    if role=='Brake':
        times.update(i/24./.12 for i in range(1,3))
    require(all(0.<t<1. for t in times),'extra probe outside clip')
    return sorted(times)


class Ground(control['Contact']):
    def __init__(self,raw):
        self.raw = raw
        self.src = review['checked'](label,raw)
        require(len(roles)==8 and remainder>.01,'wrong roster or insufficient budget')
        super().__init__()

    def reset(self):
        super().reset()
        self.reference = review['frames'](label,self.src)
        self.worst = 0.
        self.measured = 0

    def compare(self,role,t,expected,actual):
        require(actual.keys()==expected.keys(),'native joint set changed')
        require(all(math.isfinite(x) for p,axes in actual.values()
                    for row in (p,*axes) for x in row),'nonfinite transform')
        try:
            diff = review['compare'](expected,actual,self.src[-1],LIMIT)
        except ValueError as e:
            raise ValueError(f'{role} t={t:.8f} grade check {e}') from e
        self.worst = max(diff,self.worst)
        self.measured += 1

    def frame(self,role,t,actual):
        name,time,expected = next(self.reference)
        require((role,t)==(name,time),'changed grid or clip order')
        if role in roles:
            self.compare(role,t,expected,actual)
        super().frame(role,t,actual)

    def complete(self,sample,reach):
        require(next(self.reference,None) is None and self.measured==len(roles)*(rate+1),
                'incomplete ground grid')
        count = 0
        for role,tracks,matrices in angles['decode'](self.raw):
            if role not in roles:
                continue
            for t in probes(role):
                review['checkpoint']()
                self.compare(role,t,evaluate(tracks,matrices,reach,t),sample(role,t))
                count += 1
        require(count==sum(len(probes(role)) for role in roles),'incomplete held-out grid')
        margin = .09308-self.size*(self.worst+.03)
        extra = (f' fitted_poses={self.measured} extra={count} fitted_err_cm={self.worst:.6f}'
                 f' residual_mm={10.*margin:.5f} installed=0')
        return super().complete(sample,reach)+extra


def audit():
    import unreal as ue
    require('-OriginalStudy147' in ue.SystemLibrary.get_command_line().split()
            and ue.SystemLibrary.get_engine_version().startswith('5.9.'), 'private study only')
    path = review['source'](label)[0]
    return Ground(path.read_bytes())


def trial():
    return review['trial'](label,audit())


def inspect(mesh,clips):
    return review['review'](label,mesh,clips,audit())
