"""Original 454 rabbit clips for the Den149F early exit interruption.

Uniform glTF rotation keys. No authored root tracks or writes on import.
Only the measured 24 Hz hold at the turning pocket selects this family.
"""
from pathlib import Path
import math
import runpy

here = Path(__file__).resolve().parent
refuge = runpy.run_path(str(here/'BrushRefuge.py'))
turn = refuge['turn']
brush = refuge['brush']
require = refuge['require']
smooth = refuge['smooth']
CUT = (2./24.)/.26
LABEL = 'BrushGuard'
RATE = refuge['RATE']
ROLES = ('LowHold','PivotLeft','PivotRight','BraceLeft','BraceRight',
         'FinishLeft','FinishRight','LowOut')


def brace(m, t, cut, degrees):
    """Release the swinging pair, transfer support, then square the other pair.

    The host freezes yaw on the previous frame. Releasing all paws at once
    would slide both loaded toes across the tilted chamber floor.
    """
    require(0. <= t <= 1. and 0. < cut < 1., 'bad interrupt time')
    _, feet, _, yaw = turn['sample'](m, cut, degrees)
    # Continue the folded head, tail and nose from the exact old signal.
    f = 1.-smooth(t)
    q = brush['posture'](0., 'LowHold')
    signal = math.sin(math.pi*cut)**2*f
    for name, factor in (('neck',-.069),('tail',.048)):
        q[name] = turn['product'](turn['axis'](1,factor*math.radians(degrees)*signal), q[name])
    q['nose'] = turn['axis'](2, .075*math.sin(6.*math.pi*cut)*f)
    anchors = {}
    margin = 100.
    for paw, (heading, lift, planted) in feet.items():
        # Bring the first pair down just before lifting the second.
        u = max(0., (t-.53)/.47) if planted else min(1., t/.47)
        u = min(1., u)
        delta = (heading-yaw)*(1.-smooth(u))
        height = lift*(1.-smooth(u))
        # In Den149F the rear pads are already within .2 mm of the
        # floor. Lift through the correction instead of dragging them.
        rise = max(0., min(.74, 2.4*abs(heading-yaw))-lift)
        height += rise*math.sin(math.pi*u)**2
        margin = min(margin, turn['support'](q,m,paw,delta,height))
        anchors[paw] = yaw+delta, height, (planted and t<=.53) or u>=1.
    return q, anchors, margin, yaw


def finish(m, t, cut, degrees):
    require(0. < cut < 1. and 0. < abs(degrees) <= 180., 'bad remaining turn')
    start = math.radians(degrees)*smooth(cut)
    q, feet, margin, turn_yaw = turn['sample'](m,t,degrees*(1.-smooth(cut)))
    anchors = {name:(start+heading,z,held) for name,(heading,z,held) in feet.items()}
    return q, anchors, margin, start+turn_yaw


def study():
    m = brush['build']()
    actions = refuge['actions'](m)
    for suffix, degrees in (('Left',-180.),('Right',180.)):
        actions['Brace'+suffix] = lambda t,d=degrees:brace(m,t,CUT,d)[0]
        actions['Finish'+suffix] = lambda t,d=degrees:finish(m,t,CUT,d)[0]
    return brush['lib']['encode'](m,{name:actions[name] for name in ROLES},
                                  LABEL,'BrushCoat','BrushBody',rate=RATE)
