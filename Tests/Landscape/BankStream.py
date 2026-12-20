"""Check worker timeouts across the real BankRestore route. Use --prior
for pre-fix evidence. Always report asset and input times independently.
"""
import argparse
import math
from pathlib import Path
import re

from BankRestore import receipt, need


def sample(first, load, prior=False):
    world, _, _ = receipt(first, load)
    def row(name):
        match, = re.findall(r"LogTemp: Display: "+name+r" (.+)",load)
        return dict(s.split("=",1) for s in match.split() if "=" in s)

    def milliseconds(value):
        x=float(value)
        need(math.isfinite(x) and x>=0, "invalid duration")
        return x

    assets=row("WILDWOOD_RETURN")
    (ready,elapsed),=re.findall(r"WILDWOOD_DRAFT ready=([01]) elapsed_ms=([\d.]+)",load)
    need(load.count("WILDWOOD_DRAFT ready=")==1, "repeated wait")
    elapsed=milliseconds(elapsed)
    wait=milliseconds(assets["wait_ms"])
    forest=row("WILDWOOD_FOREST")
    available=milliseconds(row("WOODLAND_INPUT")["elapsed_ms"])
    need(assets["resident"] in ("0","1") and available>=elapsed, "invalid return")
    if prior:
        need(assets["resident"]=="0" and wait>=1000 and elapsed<1000, "no early fallback")
    else:
        need(wait==elapsed, "worker clocks disagree")
        need(assets["resident"]=="1" or elapsed>=1000, "early asset fallback")
    need(ready=="1" or elapsed>=2000, "early field fallback")
    return dict(world=world,resident=int(assets["resident"]),wait_ms=wait,wall_ms=elapsed,
                assets_ms=milliseconds(forest["assets_ms"]),input_ms=available)


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("logs",type=Path,nargs=2,metavar="LOG")
    ap.add_argument("--prior",action="store_true")
    args=ap.parse_args()
    print(sample(*(p.read_text(encoding="utf-8-sig",errors="replace") for p in args.logs),prior=args.prior))
