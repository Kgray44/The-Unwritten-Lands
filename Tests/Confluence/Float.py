"""Canoe feasibility only. Synthetic Query v1 values, SI, no UE, controls or network."""
from dataclasses import dataclass, replace
from math import isfinite, sin
import unittest

G, RHO, MASS = 9.80665, 1000., 144.
# Four equal waterplane cells. Small-angle heave and roll, no pitch or planing.
AREA, BEAM, HEIGHT = .36, .60, .34
POINTS = ((1.2,0.),(-1.2,0.),(0.,-BEAM/2),(0.,BEAM/2))
DRAFT = MASS/(4*AREA*RHO)


@dataclass(frozen=True)
class Probe:
    world: int = 1
    time: float = 0.
    body: str = "Channel"
    bed: float = -2.
    surface: float | None = 0.
    # CombinedParticleMps projected along the blade normal, not net transport.
    velocity: float | None = 0.


def support(water, z, roll):
    if len(water)!=4:
        raise ValueError("need four points")
    force = moment = 0.
    grounded = False
    for (_,y), w in zip(POINTS,water):
        if (not w.world or (w.world,w.time)!=(water[0].world,water[0].time)
                or w.body not in ("Channel","Coast","Dry")
                or not all(map(isfinite,(z,roll,w.time,w.bed)))):
            raise ValueError("missing or mismatched sample")
        bottom = z + y*roll
        grounded |= bottom <= w.bed
        if w.body=="Dry":
            continue
        if w.surface is None or not isfinite(w.surface) or w.surface<w.bed:
            raise ValueError("invalid surface")
        depth = max(0.,min(w.surface,bottom+HEIGHT)-max(w.bed,bottom))
        lift = RHO*G*AREA*depth
        force += lift
        moment += y*lift
    return force,moment,grounded


def impulse(probe, blade_z, side, speed, yaw_rate, stroke, dt):
    """Horizontal normal, 0.4 m blade, prescribed stroke relative to hull."""
    inertia = 115.
    if not 0.<dt<=1/30 or probe.body not in ("Channel","Coast","Dry") or not probe.world:
        raise ValueError("invalid step or body")
    if not all(map(isfinite,(probe.time,probe.bed,blade_z,side,speed,yaw_rate,stroke))):
        raise ValueError("invalid input")
    if probe.body=="Dry":
        return 0.,0.
    if (probe.velocity is None or probe.surface is None or probe.surface<probe.bed
            or not all(map(isfinite,(probe.velocity,probe.surface)))):
        raise ValueError("unknown water motion")
    area = .16*max(0.,min(blade_z+.4,probe.surface)-max(blade_z,probe.bed))
    slip = probe.velocity - (speed-yaw_rate*side+stroke)
    inverse_mass = 1/MASS + side*side/inertia
    j = slip*min(.5*RHO*1.1*area*abs(slip)*dt,1/inverse_mass)
    return j,-side*j


class Float(unittest.TestCase):
    def test_equilibrium_and_invalid_boundaries(self):
        w = Probe()
        lift,moment,grounded = support([w]*4,-DRAFT,0.)
        self.assertAlmostEqual(lift,MASS*G)
        self.assertEqual((moment,grounded),(0.,False))
        self.assertAlmostEqual(support([replace(w,bed=-.05)]*4,-DRAFT,0.)[0],lift/2)
        self.assertTrue(support([replace(w,bed=-.05)]*4,-DRAFT,0.)[2])
        self.assertEqual(support([Probe(body="Dry",surface=None)]*4,-DRAFT,0.)[0],0.)
        self.assertAlmostEqual(support([w]*4,-1.,0.)[0],4*AREA*HEIGHT*RHO*G)
        for other in (Probe(body="Outside"),Probe(world=2),Probe(time=.001),Probe(surface=None)):
            with self.assertRaises(ValueError):
                support([w,w,w,other],-DRAFT,0.)

    def test_stroke(self):
        w = Probe(velocity=1.)
        def push(y,stroke):
            return impulse(w,-.3,y,1.,0.,stroke,1/60)
        self.assertEqual(push(.5,0.),(0.,0.))
        self.assertEqual(impulse(w,.1,.5,0.,0.,-2.,1/60),(0.,0.))
        left,right = push(-.5,-2.),push(.5,-2.)
        self.assertGreater(left[0],0.)
        self.assertEqual(left,(right[0],-right[1]))
        self.assertGreater(left[1],0.)
        self.assertEqual(impulse(w,-.3,.5,2.,2.,0.,1/60),(0.,0.))
        self.assertLessEqual(push(.5,-500.)[0]*(1/MASS+.25/115.),500.)
        with self.assertRaises(ValueError):
            impulse(w,-.3,.5,0.,0.,-1.,.25)

    def test_small_angle_and_wave(self):
        def replay(hz,wave):
            dt=1./hz
            z,v,angle,omega=-DRAFT+.025,0.,.06,0.
            for i in range(4*hz):
                t=i*dt
                water=[Probe(time=t,body="Coast",surface=wave*sin(2*t+2*y)) for _,y in POINTS]
                f,m,grounded=support(water,z,angle)
                self.assertFalse(grounded)
                # Explicit fixture damping. These coefficients are not fitted to a real hull.
                v += dt*(f/MASS-G-4*v)
                omega += dt*(m/28.-3*omega)
                z += dt*v
                angle += dt*omega
                self.assertLess(abs(angle),.15)
            return z+DRAFT,angle
        for hz in (30,60,120):
            self.assertLess(max(map(abs,replay(hz,0.))),.0003)
        slow,fast=replay(30,.025),replay(120,.025)
        self.assertGreater(abs(fast[0]),.01)
        self.assertGreater(abs(fast[1]),.002)
        self.assertLess(max(abs(a-b) for a,b in zip(slow,fast)),.005)

    def test_passive_signed_drift(self):
        for current in (-.8,.8):
            v=0.
            for _ in range(600):
                j,_=impulse(Probe(velocity=current),-.4,0.,v,0.,0.,1/60)
                v+=j/MASS
                self.assertLessEqual(abs(v),abs(current))
            self.assertGreater(v/current,.6)


if __name__=="__main__":
    unittest.main()
