"""Motion during a hypothetical upload, not native timing or measured gameplay.

Reuse four actual Arbor keys and a fixed walking height. For each transition
sample an observer approaching from just outside the hysteresis range,
including simultaneous optics and a second local observer. Test returning
towards a freshly requested downgrade from an already committed finer tier.
"""
from pathlib import Path
from struct import unpack
import argparse
from SpruceTravel import detail


def replay(folder):
    keys = set()
    counts = dict(moved=0,zoom=0,second=0,retreat=0,hysteresis=0)
    for k in range(4):
        with (folder / f"{k}_1.bin").open("rb") as stream:
            key = unpack("<IIQ",stream.read(16))[2]
        if not key or key in keys:
            raise ValueError("bad fixture")
        keys.add(key)
        for quality in (1.,.76,.54):
            for tier,limit in enumerate((490.,185.,84.)):
                middle = 11.24*720.*quality*(.94+.12*(key&1023)/1023)/limit
                d = middle/.91
                candidate = detail(key,d,tier,quality)
                if candidate!=tier+1:
                    raise ValueError("fixture did not request a downgrade")
                for step in range(1,17):
                    now = d-.25*step
                    for mode,distance in (("moved",now),("zoom",d/4.),("second",min(d,3.))):
                        needed = detail(key,distance,tier,quality)
                        counts[mode]+=int(candidate>needed)
                    if detail(key,d+.25*step,tier,quality)<candidate:
                        raise ValueError("harmless retreat refused")
                    counts["retreat"]+=1
                    # Re-evaluating against the pending tier would let a
                    # stale downgrade through in the overlapping band.
                    old = detail(key,middle,tier,quality)
                    wrong = detail(key,middle,candidate,quality)
                    if not old<candidate==wrong:
                        raise ValueError("lost committed hysteresis")
                    counts["hysteresis"]+=1
    if counts["moved"]==0 or any(counts[m]!=576 for m in counts if m!="moved"):
        raise ValueError("failed arm")
    print("576 cases per arm",counts)


if __name__=="__main__":
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument("folder",type=Path)
    replay(args.parse_args().folder)
