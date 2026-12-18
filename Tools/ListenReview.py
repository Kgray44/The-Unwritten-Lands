"""Inspect a Windward -ListenSurvey engine mix, never a microphone or the system output."""
from pathlib import Path
import re
import sys
import wave

import numpy as np


def inspect(log):
    data = log.read_text(errors="replace")
    names = re.findall(r"GENESIS_CREEK_MIX (?:begin|end) (Ford[0-9a-f]{32})", data)
    if len(names) != 2 or names[0] != names[1] or "GENESIS_CONTACT_SURVEY PASS" not in data:
        raise ValueError("Incomplete ford mix or route")
    rows = re.findall(r"GENESIS_CREEK_AUDIO t=([.\d]+) current=([.\d]+) rough=([.\d]+) "
                      r"run=([.\d]+) fast=([.\d]+) voices=(\d)/(\d)", data)
    if len(rows) < 40:
        raise ValueError("No sustained voice observations")
    series = np.array(rows, dtype=float)
    for ch, name in enumerate(("runnel", "riffle")):
        level = series[:,3+ch]
        playing = series[:,5+ch].sum()
        print(f"{name}: {playing:.0f}/{len(rows)} polls playing, peak control gain {level.max():.3f}")
        if not playing or level.max() <= .002:
            raise ValueError("Missing active voice")
    path = Path(__file__).resolve().parents[1]/"Saved/BouncedWavFiles"/(names[0]+".wav")
    with wave.open(str(path), "rb") as mix:
        if mix.getnchannels() != 2 or mix.getsampwidth() != 2:
            raise ValueError("Expected stereo PCM16")
        seconds = mix.getnframes()/mix.getframerate()
        pcm = np.frombuffer(mix.readframes(mix.getnframes()), dtype="<i2").reshape(-1, 2)/32768.
    rms = np.sqrt(np.mean(pcm**2, axis=0))
    clips = (abs(pcm) >= 32767/32768).sum()
    print(path, f"{seconds:.2f}s RMS {rms} full-scale samples {clips}")
    if not 12.5 < seconds < 13.5 or rms.min() < .0001 or clips or np.array_equal(*pcm.T):
        raise ValueError("Check duration, silence, clipping or mono output")
    print("PASS engine mix signal and voice checks. Other sounds are also in this recording.")


if __name__ == "__main__":
    inspect(Path(sys.argv[1]))
