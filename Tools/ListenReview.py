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
    if "-SurveyGain" in data:
        edges = re.findall(r"GENESIS_AMBIENCE muted=(\d)", data)
        samples = re.findall(r"GENESIS_MIX_GAIN t=([.\d]+) value=([.\d]+)", data)
        if edges != ["1","0"] or len(samples) != 2:
            raise ValueError("Unexpected number of audio transitions")
        (start,zero),(end,restored) = np.array(samples,dtype=float)
        if zero or restored <= 0. or abs(end-start-3.) > .04:
            raise ValueError("Wrong mute interval")
        if np.any((series[:,0] > start+.1) & (series[:,0] < end-.1)):
            raise ValueError("Muted channel probes still running")
        if not np.any((series[:,0] > end) & (series[:,0] < end+.6) & (series[:,5] == 1)):
            raise ValueError("No recovery")
        # The master can include the tail of a step. Measure inside the hold.
        def power(a,b):
            window = pcm[int(a*len(pcm)/seconds):int(b*len(pcm)/seconds)]
            return np.sqrt(np.mean(window**2))
        before,muted,after = power(3,4.5),power(6.5,7.8),power(9,11)
        print(f"gain test RMS {before:.6f} -> {muted:.6f} -> {after:.6f}")
        if muted >= .1*min(before,after):
            raise ValueError("Unexpected residual sound during mute")
    print("PASS engine mix signal and voice checks. Other sounds are also in this recording.")
    if "-SurveyPan" in data:
        banks = re.findall(r"GENESIS_BANK_PAN (?:begin|end) (Pan[0-9a-f]{32})", data)
        if len(banks) != 2 or banks[0] != banks[1]:
            raise ValueError("Incomplete bank turn")
        pan_path = path.with_name(banks[0]+".wav")
        with wave.open(str(pan_path),"rb") as pan:
            hz = pan.getframerate()
            if (pan.getnchannels(), pan.getsampwidth()) != (2,2) or abs(pan.getnframes()/hz-10.)>.25:
                raise ValueError("Unexpected bank recording")
            samples = np.frombuffer(pan.readframes(pan.getnframes()),dtype="<i2").reshape(-1,2)/32768.
        left,right = [np.sqrt(np.mean(window**2,axis=0))
                      for window in (samples[hz:2*hz],samples[8*hz:9*hz])]
        print(pan_path, "initial L/R",left,"final L/R",right)
        if left[1] <= 1.05*left[0] or right[0] <= 1.05*right[1]:
            raise ValueError("No clear right-to-left reversal in the stereo master")
        print("PASS opposite channel emphasis during the bank turn")


if __name__ == "__main__":
    inspect(Path(sys.argv[1]))
