"""Generate an original stereo rainfall loop in Local/Audio, without playback.

The continuous wash and short impacts wrap at the loop boundary. Atmosphere
and shelter levels are controlled by the listener in game, not baked fades.
"""
import numpy as np

if __package__:
    from .CoastSound import RATE, OUT, write
else:
    from CoastSound import RATE, OUT, write


def rainfall(seconds=19):
    n = int(seconds*RATE)
    rng = np.random.default_rng(12237)
    frequency = np.fft.rfftfreq(n, 1/RATE)

    def texture(center, width):
        spectrum = np.fft.rfft(rng.standard_normal(n))
        shape = np.exp(-.5*(np.log2(np.maximum(1.,frequency)/center)/width)**2)
        shape[frequency<65.] = 0.
        layer = np.fft.irfft(spectrum*shape, n=n)
        return layer/layer.std()

    # Diffuse rain beyond individual drops. Only low frequencies and
    # the broad changes in density are shared across the stereo image.
    broad = texture(520,.85)
    knots = rng.uniform(.81,1.13,37)
    envelope = np.interp(np.arange(n)*len(knots)/n, np.arange(len(knots)),knots,period=len(knots))
    stereo = np.stack([envelope*(.41*broad+.62*texture(1580,1.05)+.38*texture(4900,.74))
                       for _ in range(2)])
    # Individual nearby taps span soil thuds, splashing gravel and the
    # higher, hollow resonance of drops hitting open water.
    index = np.arange(round(.035*RATE))
    t = index/RATE
    for _ in range(int(seconds*108)):
        onset = rng.integers(n)
        pan = rng.uniform(-.93,.93)
        tone = rng.uniform(470.,2800.)
        decay = rng.uniform(148.,430.)
        gain = rng.uniform(.45,1.95)*envelope[onset]
        attack = 1.-np.exp(-t*5100.)
        noise = rng.normal(size=len(t))
        tap = .8*noise-.27*np.roll(noise,1)
        resonance = np.sin(2*np.pi*t*tone*(1.+t*rng.uniform(.4,5.)))
        signal = gain*attack*(tap*np.exp(-t*decay*1.52)+.68*resonance*np.exp(-t*decay))
        for side in (0,1):
            offset = round((1-side*2)*pan*8)
            stereo[side,(index+onset+offset)%n] += signal*np.sqrt(.5+pan*(side-.5))
    stereo -= stereo.mean(axis=1,keepdims=True)
    return stereo


if __name__=="__main__":
    OUT.mkdir(exist_ok=True, parents=True)
    write("SW_Showers",rainfall(),.57)
