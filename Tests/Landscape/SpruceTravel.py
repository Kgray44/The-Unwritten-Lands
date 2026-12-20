"""Distance sensitivity study on Arbor's actual samples. No new meshes.

Replay each key along the same straight 1.58 m line on level ground,
then oscillate the observer across one threshold. Distances and 720 px
focal length are study inputs, not a logged player route.
"""
from pathlib import Path
import struct
import argparse


def detail(key, d, old=None, quality=1.):
    px = 11.24*720/max(.1,d)*quality*(.94+.12*(key&1023)/1023)
    bounds = (490.,185.,84.)
    lod = 3 if old is None else old
    while lod and px >= bounds[lod-1]*(1.08 if old is not None else 1.):
        lod -= 1
    while lod < 3 and px < bounds[lod]*(.92 if old is not None else 1.):
        lod += 1
    return lod


def inspect(folder):
    plans = {}
    for k in range(4):
        rows = {}
        for lod in range(4):
            path = folder/f"{k}_{lod}.bin"
            with path.open("rb") as f:
                vertices, indices, stamp = struct.unpack("<IIQ",f.read(16))
            if not stamp or stamp in plans or (lod and stamp != first):
                raise ValueError("Unmatched or duplicate individual key")
            first = stamp
            rows[lod] = vertices*40+indices*4
        plans[stamp] = rows

    for scale in (1.,.76,.54):
        changes = payload = jitter = direct = 0
        spans = [0]*4
        for key, sizes in plans.items():
            last = None
            for step in list(range(260,-1,-1))+list(range(1,261)):
                tier = detail(key,step*.5,last,scale)
                if last is not None and abs(last-tier)>1:
                    raise ValueError("Skipped a detail tier at walking increments")
                if tier != last:
                    payload += sizes[tier]
                    changes += int(last is not None)
                spans[tier] += 1
                last = tier
            for bound in (490.,185.,84.):
                d = 11.24*720*scale*(.94+.12*(key&1023)/1023)/bound
                held = raw = detail(key,d*.99,None,scale)
                for i in range(20):
                    eye = d*(1.01 if i%2 == 0 else .99)
                    a,b = detail(key,eye,held,scale), detail(key,eye,None,scale)
                    jitter += int(a != held)
                    direct += int(b != raw)
                    held,raw = a,b
        if changes != 6*len(plans) or jitter or direct!=60*len(plans):
            raise ValueError("Unstable detail transition or unreachable tier")
        print(scale, "per-tier observations", *spans, "changes",changes,"packed stream bytes",payload,
              "1 percent dither, stateless and held", direct, jitter)


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder",type=Path)
    inspect(parser.parse_args().folder)
