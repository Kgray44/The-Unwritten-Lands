"""Index the original editor outputs. Never retime, replace or label game pixels."""
import hashlib
from pathlib import Path
import re
import struct
import sys
import wave

log = Path(sys.argv[1]).read_text(encoding="utf-8",errors="replace")
saved = Path(__file__).resolve().parents[2]/"Saved"
prefix, = re.findall(r"WILDS_CLIP prefix=(Wilds\d+)",log)
captures = list((saved/"Screenshots").glob("*/"+prefix+"-*.png"))
frames = re.findall(r"WILDS_SHOT ([\w-]+) frame=(\d+) t=([\d.]+)",log)
assert len(captures)==len(frames)>0,(len(captures),len(frames))
shots = {}
sizes = set()
hashes = set()
for label, frame, instant in frames:
    path, = (item for item in captures if item.name==f"{prefix}-{label}-{int(frame):04d}.png")
    data = path.read_bytes()
    assert data[:8]==b"\x89PNG\r\n\x1a\n" and data[-8:-4]==b"IEND", path
    sizes.add(struct.unpack(">II",data[16:24]))
    shots.setdefault(label,[]).append((int(frame),float(instant)))
    hashes.add(hashlib.sha256(data).hexdigest())
print(prefix, len(frames), "raw frames,",len(hashes),"unique files,", sizes)
assert len(sizes)==1 and len(hashes)==len(frames)
for label, group in shots.items():
    start, end = group[0], group[-1]
    print(label, start[0], end[0], "duration between first and last",round(end[1]-start[1],3))
    for (n,t),(m,u) in zip(group,group[1:]):
        assert m==n+1 and abs(u-t-1/24)<.0011,(label,n,t,m,u)
if "-WildsFilm" in log:
    for label in ("gull","pool"):
        assert len(shots[label+"-visible"])==len(shots[label+"-hidden"])==1
    assert len(shots["gull"])==48
if "-DeterministicAudio" in log:
    bounce, = saved.glob("BouncedWavFiles/"+prefix+".wav")
    with wave.open(str(bounce),"rb") as wav:
        assert wav.getnframes()>2*wav.getframerate() and wav.getsampwidth()==2
        pcm = wav.readframes(wav.getnframes())
        peak = max(abs(x) for x, in struct.iter_unpack("<h",pcm))
        assert peak>0
        print("Master mix",wav.getnchannels(),"channels",wav.getframerate(),"Hz",wav.getnframes(),"frames, peak",peak)
print("PASS capture integrity and time deltas. Inspect the actual images and sound separately.")
