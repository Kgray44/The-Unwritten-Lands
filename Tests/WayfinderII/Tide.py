"""Render the two original Wayfinder UI one-shots for native SoundWave import.
No samples, playback, import, asset replacement or third-party libraries.
"""
from math import cos, exp, pi, sin, sqrt
from pathlib import Path
from random import Random
from struct import pack
import wave

RATE = 48000
DEST = Path(__file__).resolve().parents[2] / "Local" / "WayfinderII" / "Audio"


def render(select):
    rng = Random(1053)
    # Short, dry wooden contact. A second, much softer brass resonance
    # distinguishes a deliberate selection from stepping past an option.
    modes = [(410, 0.50, .012), (698, .31, .009), (1278, .16, .006)]
    if select:
        modes.extend([(875, .16, .043), (1314, .08, .026), (2351, .025, .016)])
    size = int(RATE * (.185 if select else .065))
    data = []
    dust = 0.
    for i in range(size):
        t = i / RATE
        dust = .76 * dust + .24 * rng.uniform(-1, 1)
        dry = .55 * dust * exp(-t / .0035)
        tone = sum(gain * sin(2*pi*hz*t) * exp(-t / decay) for hz, gain, decay in modes)
        edge = min(1., i / 66., (size-1-i) / 480.)
        data.append((dry + tone) * (.5 - .5*cos(pi*edge)))
    ceiling = .29 if select else .21
    scale = ceiling * 32767 / max(map(abs, data))
    pcm = [round(x * scale) for x in data]
    assert pcm[0] == pcm[-1] == 0 and max(map(abs, pcm)) < 10000
    assert abs(sum(pcm)/size) < 15
    assert .01 < sqrt(sum(x*x for x in pcm)/size)/32768 < .1
    return pack("<%dh" % size, *pcm)


if __name__ == "__main__":
    DEST.mkdir(parents=True, exist_ok=True)
    for name in ("TideStep", "TideSelect"):
        pcm = render(name == "TideSelect")
        path = DEST / (name + ".wav")
        if not path.exists():
            with wave.open(str(path), "wb") as out:
                out.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
                out.writeframes(pcm)
        with wave.open(str(path), "rb") as src:
            assert src.getparams()[:4] == (1, 2, RATE, len(pcm)//2)
            assert src.readframes(src.getnframes()) == pcm
            print(name, src.getnframes(), "frames verified")
