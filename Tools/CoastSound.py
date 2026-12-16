"""Design the original Windward audio sources in Local/Audio with Python and NumPy.

Periodic spectra keep the long beds seamless. The four dry one-shots have
independent sole impacts and grains, with no third-party sample dependency.
"""
from pathlib import Path
import wave
import numpy as np


RATE = 32000
OUT = Path(__file__).resolve().parents[1] / "Local" / "Audio"
rng = np.random.default_rng(1166)


def band(t, center, width):
    f = np.fft.rfftfreq(len(t), 1/RATE)
    spectrum = np.fft.rfft(rng.standard_normal(len(t)))
    shape = np.exp(-0.5*(np.log2(np.maximum(f, 1)/center)/width)**2)
    shape[f < 38] = 0
    result = np.fft.irfft(spectrum * shape, n=len(t))
    return result / result.std()


def write(name, channels, peak):
    samples = np.column_stack(channels)
    samples *= peak / np.abs(samples).max()
    path = OUT / (name + ".wav")
    if path.exists():
        raise FileExistsError(path)
    with wave.open(str(path), "wb") as out:
        out.setparams((len(channels), 2, RATE, 0, "NONE", ""))
        out.writeframes(np.rint(samples*32767).astype("<i2").tobytes())
    print(name, len(samples)/RATE, "s, rms", round(np.sqrt(np.mean(samples**2)), 4))


def beds():
    t = np.arange(16*RATE) / RATE
    a = 2*np.pi*t/16
    rumble = band(t, 180, .86)
    def air(pan):
        leaf = band(t, 2400, .8) * (.7 + .18*np.sin(19*a + pan) + .12*np.sin(37*a))
        sway = .68 + .18*np.sin(3*a + pan) + .14*np.sin(5*a)
        return .55*rumble + sway*(band(t, 470, .91) + .22*leaf)
    write("SW_Boughs", [air(-.3), air(.3)], .50)
    undertow = band(t, 96, .83)
    def sea(pan):
        phase = a*4 + .52*np.sin(a*3) + pan
        crash = (.5 + .5*np.sin(phase))**4
        hiss = (.5 + .5*np.sin(phase - 1.04))**2
        wash = (.37+.56*hiss)*band(t, 2100, 1.15)
        return (.65+.61*crash)*undertow + (.52+crash)*band(t, 440, 1.05) + wash
    write("SW_Swash", [sea(-.33), sea(.33)], .66)


def steps():
    t = np.arange(RATE//3) / RATE
    for i in range(4):
        attack = (1-np.exp(-t*680))
        hit = np.sin(2*np.pi*(102 + 3*i - 130*t)*t) + .74*band(t, 160, .65)
        brush = band(t, 1080 + i*100, 1.05)
        grains = sum(np.exp(-((t-rng.uniform(.01, .16))/.004)**2) for _ in range(17))
        tail = np.exp(-((t-.094)/.044)**2) * (.36*brush + .12*band(t, 280, .75))
        signal = attack*(hit*np.exp(-t*35) + .23*brush*grains*np.exp(-t*12) + tail)
        write("SW_Tread"+str(i+1), [signal], .65)


def splash():
    global rng
    rng = np.random.default_rng(1171)
    t = np.arange(int(RATE*.47))/RATE
    pulse = (1-np.exp(-t*270))*np.exp(-t*16)
    signal = (band(t, 215, .77)+band(t, 1350, 1.05)*.74)*pulse
    drops = np.random.default_rng(312)
    for _ in range(27):
        u = np.maximum(t-drops.uniform(.012,.26), 0)
        pitch = drops.uniform(760,3800)
        signal += .16*np.sin(2*np.pi*pitch*u*(1.+u*1.35))*np.exp(-u*105)
    write("SW_StepWater", [signal], .64)


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True, parents=True)
    beds()
    steps()
    splash()
