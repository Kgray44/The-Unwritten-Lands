"""Private Den149F early stop, normalized rotations. Never selects a resident."""
import math
from pathlib import Path
import runpy

here = Path(__file__).resolve().parent
study = runpy.run_path(str(here/'BrushGuard.py'))
previous = runpy.run_path(str(here/'RefugePlayback.py'))
review,require,angles = (previous[k] for k in ('review','require','angles'))
label,roles,rate,cut = (study[k] for k in ('LABEL','ROLES','RATE','CUT'))
review['STUDIES'][label] = (782432,'25ad73a7ef4c033078fba53cc87fb10f523ef94a366a496f3774a927dd02b67c',
                            rate,27,roles)


def export():
    review['checkpoint']()
    raw = study['study']()
    review['checked'](label, raw)
    review['checkpoint']()
    runpy.run_path(str(here/'ExportStudies.py'))['save'](label+'-147.glb',[raw])
    review['source'](label)


def probes(role):
    # Include the exact cut, cross-support interval, both 24 Hz
    # recoveries and the ordinary outgoing lift.
    if role.startswith('Brace'):
        return (.47, .5, .53, 1./24./.12, 2./24./.12)
    if role.startswith(('Pivot','Finish')):
        return tuple(i/24./.26 for i in range(1,7))
    if role=='LowOut':
        return tuple((i/24.-.26)/.43 for i in range(7,17))
    return (.25,.75)


class Guard(previous['control']['Contact']):
    def __init__(self, raw):
        self.raw = raw
        self.src = review['checked'](label, raw)
        super().__init__()

    def reset(self):
        super().reset()
        self.reference = review['frames'](label, self.src)
        self.max_error = 0.

    def frame(self, role, t, actual):
        name, stamp, expected = next(self.reference)
        require((name, stamp)==(role,t), 'unmatched guard pose')
        self.check(expected, actual)
        super().frame(role,t,actual)

    def check(self, expected, actual):
        require(actual.keys()==expected.keys() and all(math.isfinite(x) for p, axes in actual.values()
                for row in (p,*axes) for x in row), 'invalid evaluated pose')
        self.max_error = max(self.max_error, review['compare'](expected,actual,self.src[-1],.055))

    def complete(self, sample, reach):
        require(self.count == len(roles)*(rate+1) and next(self.reference,None) is None, 'partial guard')
        count = 0
        for name, tracks, matrices in angles['decode'](self.raw):
            for t in probes(name):
                review['checkpoint']()
                self.check(previous['evaluate'](tracks,matrices,reach,t),sample(name,t))
                count += 1
        def join(a,b):
            return review['compare'](a,b,reach,.025)
        start = self.ends['LowHold',0.]
        errors = [join(start,self.ends['LowHold',1.])]
        for side in ('Left','Right'):
            pivot, brace, finish = (k+side for k in ('Pivot','Brace','Finish'))
            errors.extend([join(start,self.ends[pivot,0.]),
                           join(sample(pivot,cut),self.ends[brace,0.]),
                           join(self.ends[brace,1.],start),
                           join(start,self.ends[finish,0.]),
                           join(self.ends[finish,1.],self.ends['LowOut',0.])])
        result = (f'poses={self.count} extra={count} sole_cm={self.low:.6f} '
                  f'join_cm={max(errors):.6f} pose_cm={self.max_error:.6f} installed=0')
        self.reset()
        return result


def audit():
    import unreal as ue
    require('-OriginalStudy147' in ue.SystemLibrary.get_command_line().split() and
            ue.SystemLibrary.get_engine_version().startswith('5.9.'), 'private study only')
    return Guard(review['source'](label)[0].read_bytes())


def trial():
    return review['trial'](label,audit())


def inspect(mesh,clips):
    return review['review'](label,mesh,clips,audit())
