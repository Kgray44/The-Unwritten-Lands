"""Numerical replay of a Wildwood spruce WPO. No engine, assets or scene reads.

Model one unrotated unit instance. Only the previous evaluation's MID values
change between arms. Use the previous game clock and camera in both.
"""
from dataclasses import dataclass
import hashlib
from pathlib import Path
import sys

import numpy as np

SOURCE = "8e0935000119114af93c235900452dcfbd135d57ef96cb1cf2c705ee2bb3d997"


def spire():
    # Read the native authoring source without generating or saving any assets.
    paths = sys.path[:]
    try:
        tools = Path(__file__).resolve().parents[1]
        sys.path[:0] = [str(tools/"Verdant"), str(tools/"Verdant/Arbor"), str(tools)]
        import Bough
        import Needle
        if hashlib.sha256(Bough.motion(Bough.PROFILE[0]).encode()).hexdigest() != SOURCE:
            raise ValueError("review updated Bough HLSL before replay")
        mesh = Needle.model("Spire", 0)
        habit = Needle.HABITS["Spire"]
        vertices = np.column_stack([mesh.points, np.asarray(mesh.colors)[:,3]])
        tips = vertices[(vertices[:,2] > 420) & (vertices[:,3] > .55)]
        return tips[np.linspace(0,len(tips)-1,64,dtype=int)], habit.height, habit.stiffness
    finally:
        sys.path[:] = paths


def smooth(x, lo=0., hi=1.):
    f = np.clip((x-lo)/(hi-lo),0.,1.)
    return f*f*(3-2*f)


def band(x, y, salt):
    # Tools/WindField.py. Cast signed cells modulo 2^32.
    a, b = np.floor(x), np.floor(y)
    u, v = smooth(x-a), smooth(y-b)
    def cell(i, j):
        h = ((a+i).astype(np.int64).astype(np.uint32)*0x8da6b343 ^
             (b+j).astype(np.int64).astype(np.uint32)*0xd8163841 ^ salt)
        h = (h ^ (h >> 16))*0x7feb352d
        h = (h ^ (h >> 15))*0x846ca68b
        return ((h ^ (h >> 16)) >> 8)/8388608.-1.
    return ((1-u)*cell(0,0)+u*cell(1,0))*(1-v)+((1-u)*cell(0,1)+u*cell(1,1))*v


@dataclass(frozen=True)
class Inputs:
    wind: np.ndarray   # Nx2 raw m/s, before default CrownGain
    gust: np.ndarray   # N envelope, never cloth's local front
    epoch: np.ndarray  # N server minus game seconds
    response: np.ndarray

    def take(self, index):
        return Inputs(self.wind[index], self.gust[index], self.epoch[index], self.response[index])


def previous_indices(frames, reset):
    """Final upload wins per displayed tick. Preserve any same-tick break.

    Return final rows, prior input rows and correspondence validity. Zero
    history on a break means current inputs and no reprojection credit.
    """
    frames, reset = np.asarray(frames), np.asarray(reset)
    if (frames.ndim != 1 or frames.dtype.kind != "i" or not len(frames) or
            reset.shape != frames.shape or reset.dtype.kind != "b" or
            frames[0] < 0 or np.any(np.diff(frames)<0)):
        raise ValueError("invalid submissions")
    start = np.r_[0, np.flatnonzero(np.diff(frames))+1]
    last = np.r_[start[1:], len(frames)]-1
    ok = np.r_[False, np.diff(frames[last])==1] & ~np.logical_or.reduceat(reset, start)
    return last, np.where(ok, np.roll(last,1), last), ok


def displacement(plant, clock, mid, centre=(1540.,-970.), distance=1200., random=.37):
    """Centimetres, frame x vertex x XYZ. Unit axes and BoughSway=1."""
    vertices, height, stiffness = plant
    x,y,z,flex = vertices.T
    velocity = mid.wind
    speed = np.linalg.norm(velocity,axis=1,keepdims=True)
    rest = np.clip(1.-speed/16.,0.,1.)
    heading = velocity/np.maximum(.001,speed)
    speed = speed*(1.+rest*(1.+rest))
    dx,dy = heading[:,0:1], heading[:,1:2]
    a = (centre[0]*dx+centre[1]*dy)*.01
    b = (-centre[0]*dy+centre[1]*dx)*.01
    s = (clock+mid.epoch)[:,None]
    bank = band((a-11.8*s+.23*b)/47., (b+1.43*s-.11*a)/31., 0x83bd9051)
    eddy = band((a-8.2*s-.31*b)/16.7+.41*bank,(b-1.17*s+.22*a)/11.3,0x12fabc37)
    ripple = band((a-5.35*s+.56*b)/5.3+.32*eddy,(b+.63*s-.28*a)/3.7+.28*bank,0xb9247239)
    front = smooth(.5+.40*bank+.26*eddy+.12*ripple,.15,.85)
    gust = front*np.clip(mid.gust[:,None],0.,1.)
    drive = np.clip(speed/16.,0.,1.)*np.clip(stiffness*mid.response[:,None],0.,1.)
    far = 1.-smooth(distance,8500.,13500.)
    phase = random*6.283185
    t = s-a/11.8
    h = np.clip((z-420.)/max(100.,height-420.),0.,1.)
    slow = np.sin(1.39*t+phase)+.38*np.sin(2.16*t+1.4*phase)
    offset = phase+.012*x-.017*y+.009*z
    bend = .7*np.sin(3.5*t+offset)+.51*ripple
    tremor = (1.-smooth(distance,950.,4600.))*flex**2*np.sin(13.73*t+3.1*offset)
    along = (.79+.35*slow+.29*eddy)*12*h*h+(.68+.41*bend)*9*flex
    across = (.19*slow+.24*eddy)*12*h*h+(.54*bend+.22*tremor)*9*flex
    vertical = (3.7*bend+1.6*tremor)*flex-.053*np.hypot(along,across)
    scale = drive*(.64+.58*gust)*far
    recoil = np.sin(1.39*t+phase-1.24-.58*h)
    push = drive*far*(.70+.30*smooth(speed,11.8,16.))*(.62+.61*gust)
    along = scale*along+push*(h*h*(7.4*.75*slow+3.7*eddy+1.8*bank)+flex*(3.5*bend+1.9*ripple))
    across = scale*across+push*(h*h*(7.3*recoil+3.6*eddy)+flex*(4.5*bend+2.4*recoil+1.3*tremor))
    vertical = scale*vertical+push*flex*(1.15*bend+.62*tremor)
    xyz = np.stack((along*dx-across*dy,along*dy+across*dx,vertical),axis=-1)
    return np.where(((z>=1.) & (np.linalg.norm(velocity,axis=1,keepdims=True)>=.001))[...,None],
                    np.clip(xyz,[-34,-34,-7],[34,34,7]),0.)


def pixels(plant, delta, width=1280):
    # Fixed horizontal FOV 90 degrees. Camera looking along +Y at z=700 cm.
    xyz = delta+plant[0][:,:3]
    return (xyz[:,:,[0,2]]-[0.,700.])*(.5*width/(1200.+xyz[:,:,1:2]))


def scenario(hz, case):
    # Seven-second non-climate WindFront ramp from Horizon.h. Other cases
    # are sensitivity tests, not weather recordings.
    clock = np.arange(hz*7+1)/hz
    ramp = smooth(clock/7.)
    one = np.ones_like(clock)
    magnitude = one+1.1*ramp if case=="rise" else one
    wind = magnitude[:,None]*[6.,2.]
    gust = .1+.9*smooth(clock/5.5) if case=="gust" else one
    epoch = .05*(clock>=3.5) if case=="resync" else one*0
    return clock, Inputs(wind,gust,epoch,one)


def replay(plant, hz, case):
    clock, mid = scenario(hz,case)
    frame = np.arange(len(clock))
    last, prior, valid = previous_indices(frame,clock==0.)
    now = last[valid]
    truth = pixels(plant,displacement(plant,clock,mid))
    def error(index):
        predicted = pixels(plant,displacement(plant,clock[now-1],mid.take(index)))
        return np.linalg.norm(predicted-truth[now-1],axis=2)
    return error(now), error(prior[valid]), np.linalg.norm(np.diff(truth,axis=0),axis=2)


if __name__ == "__main__":
    plant = spire()
    print("Hz case pairs motion95px currentMID95px currentMIDpeak priorMIDpeak")
    for hz in (24,60):
        for case in ("steady","rise","gust","resync"):
            live, previous, motion = replay(plant,hz,case)
            print(hz,case,live.size,*(f"{x:.6f}" for x in
                  (np.percentile(motion,95),np.percentile(live,95),live.max(),previous.max())))
