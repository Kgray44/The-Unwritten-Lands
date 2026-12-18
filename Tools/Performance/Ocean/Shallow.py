"""073/074 observation only. Print a synthetic check, never a source patch.

Shore.cpp:325-345 (073), 333-353 (074) blends the waterline into the contact centre. A zero
blend leaves the helper call observable. UE 5.9 SkinnedMeshComponent.cpp
3678-3709 reaches GetBoneTransform, whose leader and component bounds
diagnostics include lines 2601, 2607 and 2620. SkinnedMeshComponent.h
1395-1396 declares virtual socket operations. Neither ordinary finite
arithmetic nor a quiet capture
proves that querying a mesh has no effects. Keep the stock call at 4 cm.

Model one horizontal component in Python double precision using the generic
UnrealMathUtility.h interpolation (1124-1126) and SmoothStep (2363-2374).
This cannot establish compiled vector bits, query counts or game performance.
"""
from hashlib import sha256
import json
from math import inf, isfinite, nextafter
from pathlib import Path
from struct import pack


PINS = {
    # 074 adds wake phase integration and material parameters around the same
    # contact calculation. This probe models neither phase nor rendering.
    "Shore.cpp": (
        # 096 adds local sound dispatch after PlantFoot. The waterline,
        # mesh query and blend above that call are byte-identical to 095.
        "5f2efcedc5653d275a49fdfbe43014c828238de92c43a73eefa04a53e8ec4c47",
        # 080 adds camera cleanup on shore return. Contact blend is unchanged.
        "3652bc2de7c290e8a5713ba8578d4aec1c778e02c59b10a4301cfd6dbac5b09d",
        "3665bbee18e2e46fa8172f069d0cc6526a1e03c40cd0bf7a5d0506b1fde2e0a0",  # 073
        "71b521d1bed2b73fdfeda7149e9a35a5cf25d5e3e8eb7e85dbe357b5ecbcff16",  # 074
    ),
    "CoastStep.h": ("fd1ac43e5cd93b6ea560ba7d616bf1d442bfde8fe47fc3ce2c8f65a8bac0efc1",),
}


def check(name, data):
    if name not in PINS or sha256(data.replace(b"\r\n", b"\n")).hexdigest() not in PINS[name]:
        raise ValueError("Recheck 073/074 contact semantics after source drift")


def verify_sources():
    root = Path(__file__).resolve().parents[3] / "Source/UnwrittenLands"
    for name in PINS:
        with (root / name).open("rb") as source:
            check(name, source.read(131073))


def smooth(lo, hi, x):
    t = max(0., min(1., (x-lo)/(hi-lo)))
    return t*t*(3.-2.*t)


def observe(depth, lookup, *, centre=2., base=1., immersed=3.):
    """Synthetic stock path. The callback represents the *whole* helper.

    None in place of a callback means no mesh. A callback returning None
    models a failed lookup. Preserve all callbacks, including failures and
    zero weights. Reject invalid fixture geometry rather than certify it.
    """
    def finite(x):
        if type(x) not in (int, float) or not isfinite(x):
            raise ValueError("Unsupported synthetic geometry")
        return float(x)

    depth, centre, base, immersed = map(finite, (depth, centre, base, immersed))
    if depth <= 0.:
        return dict(state="dry")
    line = lookup() if lookup is not None else None
    blend = smooth(4., 19., depth)
    at = centre if line is None else finite(centre + blend*(finite(line)-centre))
    merge = smooth(68., 94., immersed)
    final = finite(at + merge*(base-at))
    weight = smooth(0., 3.5, depth)
    return dict(state="no-mesh" if lookup is None else "fallback" if line is None else "resolved",
                blend=blend, first_weight=weight, second_weight=weight*(1.-merge),
                component=final, centre_bits_preserved=pack(">d", at) == pack(">d", centre))


def report():
    verify_sources()
    calls = []

    def socket():
        calls.append(1)
        return 8.

    values = (.0, .25, 3.5, nextafter(4., -inf), 4., nextafter(4., inf), 11.5, 19.)
    samples = [dict(depth_cm=d, **observe(d, socket)) for d in values]
    signed = observe(4., lambda: 0., centre=-0., base=-1.)
    return dict(synthetic=True, decision="retain stock socket queries", samples=samples,
                synthetic_callbacks=len(calls), signed_zero_example=signed)


if __name__ == "__main__":
    print(json.dumps(report(), allow_nan=False, indent=2))
