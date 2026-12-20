"""Field poses on the original BrushRabbit skin. No file or UE operations."""
from math import cos, pi, sin
from pathlib import Path
import runpy

run = runpy.run_path(str(Path(__file__).with_name('BrushRun.py')))
brush, turn, ramp = run['brush'], run['turn'], run['ramp']
RATE = 96
ROLES = ('Rest', 'Feed', 'Listen', 'Bound', 'Recover', 'Reach')


def angles(m, role, t):
    """One second of normalized source time per action. World lift belongs to RabbitPoint."""
    run['require'](role in ROLES and 0.<=t<=1., 'invalid field pose')
    cycle = 2.*pi*t
    pulse = sin(.5*cycle)**2
    pitch = neck = head = ear = jaw = tail = 0.
    flick = .04*sin(cycle)
    nose = .06*sin(3.*cycle)
    if role=='Feed':
        # Two seconds, seven jaw cycles. The middle holds the feeding level.
        bite = .5-.5*cos(7.*cycle)
        pitch = -.435
        neck = -.405+.039*bite
        head = -.043+.043*bite
        ear = .79+.045*sin(2.*cycle)
        jaw = -.108*bite
        nose = .058*sin(7.*cycle)
    elif role=='Reach':
        # Pose indexed by feeding effort. Solve the feet anew on the way
        # down and back up, even if an alarm interrupts a grazing cycle.
        pitch = -.435*t
        neck = -.405*t
        head = -.043*t
        ear = .79*t
        flick = nose = 0.
    elif role=='Bound':
        # Push with the hind pair. Extend the wrists before the hind legs
        # collect. Ears trail in flight and recover independently on landing.
        pitch = .095*sin(cycle)*pulse
        neck = -.22*pulse
        head = .14*pulse
        ear = 1.10*ramp(0.,.27,t)*(1.-ramp(.71,1.,t))
        tail = -.33*pulse
    elif role=='Listen':
        neck = .097+.022*sin(cycle)
        ear = -.079
        flick = .116*sin(cycle)+.048*sin(3.*cycle)
    elif role=='Recover':
        pitch = -.15*ramp(0.,.19,t)*(1.-ramp(.19,1.,t))
        neck = -.074*pulse-.45*pitch
        ear = .32*pulse
        tail = -.11*pulse
    else:
        neck = -.14+.042*sin(cycle)
        ear = .42+.052*sin(cycle)
    pose = {k:turn(r) for k,r in (
        ('spine',pitch), ('neck',neck), ('head',head), ('nose',nose), ('jaw',jaw),
        ('ear_left',ear+flick), ('ear_right',ear-.86*flick), ('tail',tail))}
    for paw in run['FEET']:
        x,_,z = m.bind[paw]
        heel = 0.
        if role=='Bound':
            hind = paw.startswith('rear')
            right = paw.endswith('right')
            # The 13 cm root arc does not scale with the animal. Limit
            # extension for the largest accepted member at each endpoint.
            lift = 52.*t*(1.-t)/1.06
            if hind:
                push = 1.-ramp(.045,.092,t)
                heel = -.35*ramp(0.,.13,t)*(1.-ramp(.26,.56,t))
                x += -155.*brush['smooth'](t)*push-3.35*sin(cycle)*pulse
                z += -lift*push+.90*pulse
            else:
                touch = ramp(.959 if right else .954,.988 if right else .985,t)
                heel = -.19*ramp(.80,.956,t)*(1.-ramp(.985,1.,t))
                x += 155.*brush['smooth'](1.-t)*touch-2.65*sin(cycle)*pulse
                z += -lift*touch+2.15*pulse*(1.-touch)
        run['solve'](pose,m.bind,paw,(x,z),pitch,heel)
    return pose


def study():
    mesh = brush['build']()
    clips = {role:lambda t,k=role:angles(mesh,k,t) for role in ROLES}
    return run['lib']['encode'](mesh,clips,'BrushField','BrushCoat','BrushBody',rate=RATE)
