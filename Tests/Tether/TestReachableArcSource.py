"""Verify native launch and existing actual sight guidance call paths; no native run."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
shot=(root/"Tether/Shot.h").read_text()
sight=(root/"Tether/StemSight.h").read_text()
native=(root/"Tether/Grapple.cpp").read_text()
host=(root/"Equipment/GrappleHost.cpp").read_text()
assert 'static constexpr double SpeedCmS = 3600.;' in shot
assert 'static constexpr double RadiusCm = 3.;' in shot
assert 'static constexpr double Step = 1./120.;' in shot
assert 'const Point Aim = LowArc(Offset,Acceleration,Reach);' in shot
assert 'Facing = Aim*(1./Aim.Size());' in shot
assert 'Velocity = Facing*SpeedCmS;' in shot
assert 'Seconds > 12.*Step || Age+Seconds > ReachCm/SpeedCmS+.2' in shot
assert 'W.Sweep(Head,To,RadiusCm,Hit)' in shot and '(To-Muzzle).Size() >= ReachCm' in shot
assert 'W.Resolve(Support)' in shot and 'W.ClearPath(Muzzle,Support.WorldCm,true)' in shot
assert 'FShot::LowArc(Delta,{0.,0.,Gravity},ReachCm)' in sight
assert 'Shot.Launch(*this,Grant,FFittedLine::Mount' in native
assert 'H.Tool.Trigger(true)' in host and 'H.Tool.Tick(F,Dt)' in host
print('PASS real native shot and shared StemSight call sites; same speed, sphere, sweep, cutoff, range, anchor authority and input.')
