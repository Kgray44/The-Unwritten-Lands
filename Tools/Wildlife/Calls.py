"""Original short mono calls. Write only into the ignored project scratch folder."""
from pathlib import Path
from array import array
from math import exp, pi, sin, tanh
from random import Random
import wave

RATE = 48000


def song(gull):
    rng = Random(1854 if gull else 6414)
    out = [0.] * RATE * 2
    # attack, duration, initial & final fundamental, midpoint lift, relative level
    notes = ([(.01,.13,810,690,185,.53), (.208,.58,635,544,295,1),
              (.89,.21,720,532,173,.77), (1.21,.18,675,555,96,.39)] if gull else
             [(.01,.20,2040,2440,420,.82),(.26,.141,2180,1470,94,1.),
              (.49,.096,2670,2390,320,.72),(.616,.11,2580,2260,282,.63),
              (.769,.16,2060,1310,309,.74),(1.18,.25,1670,2130,453,.55)])
    for start, duration, f0, f1, arch, level in notes:
        phase = 0.
        hiss = 0.
        for i in range(int(duration * RATE)):
            t = i / RATE
            u = t / duration
            breath = (1.-exp(-165*t)) * sin(pi*u)**.68 * (1.18-.55*u)
            hiss = .78*hiss + .22*rng.uniform(-1.,1.)
            f = f0+(f1-f0)*u + arch*sin(pi*u) + (18 if gull else 46)*sin(41*t+5*u*u)
            phase += 2*pi*(f + (40 if gull else 9)*hiss)/RATE
            pressure = sin(phase)
            if gull:
                pressure += .75*sin(2*phase+.4)+.46*sin(3*phase)+.25*sin(4*phase+.65)
                pressure *= .8+.16*sin(191*t)+.12*hiss
                pressure += .23*hiss
            else:
                pressure += .16*sin(2*phase)+.044*sin(3*phase)+.025*hiss
            out[int(start*RATE)+i] = tanh(pressure)*level*breath
    return array('h', (round(v*20480) for v in out[:int(1.51*RATE)]))


if __name__ == '__main__':
    folder = Path(__file__).resolve().parents[2]/'Local'/'Wildlife'
    folder.mkdir(exist_ok=True, parents=True)
    for name in ('SW_Gull', 'SW_Thrush'):
        pcm = song(name == 'SW_Gull')
        assert 12000 < max(map(abs,pcm)) < 30000
        with wave.open(str(folder/(name+'.wav')), 'wb') as writer:
            writer.setparams((1, 2, RATE, 0, 'NONE', ''))
            writer.writeframes(pcm.tobytes())
