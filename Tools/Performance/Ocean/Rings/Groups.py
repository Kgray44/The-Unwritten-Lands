"""Independent NumPy FP32 support model, never a timing or GPU wave estimate."""
import json

import numpy as np

from .Rings import stock, variant

F, U = np.float32, np.uint32
AIM = (F(65.93479707), F(-27.99476551))
CELLS = ((98, -42), (41, -73), (-9, -68))
# 055 regular pullback. These 24 readings alone are measured. Offsets,
# phases, derivatives, cross-stream velocities and pixel groups are synthetic.
RAIN = [.6574, .7906, .9027, .9758]+[1.]*20
LAYOUTS = ((8, 4, 1.), (4, 8, 1.), (8, 4, .25))
STEPS = (.002, .008, .03, .06, .10)


def smooth(a, b, x):
    w = np.clip((x-F(a))/(F(b)-F(a)), F(0), F(1))
    return w*w*(3-2*w)


def frac(v):
    return v-np.floor(v)


def layers(px, py, time, vx, vy, footprint):
    """Follow all three hashes and clamped signed advections in cell units."""
    ax, ay = F(1), F(0)
    speed = np.sqrt(vx*vx+vy*vy)
    for layer, cell in enumerate(CELLS):
        size = F(.67)+F(.19)*F(layer)
        u, v = (px*ax+py*ay)/size, (py*ax-px*ay)/size
        if (int(np.floor(u[0, 0])), int(np.floor(v[0, 0]))) != cell:
            raise ValueError("Nominal aim or grid rotation changed")
        i, j = (np.floor(q).astype(np.int32).view(U) for q in (u, v))
        salt = i*U(0x8da6b343) ^ j*U(0xd8163841) ^ U(((layer+1)*0x71c64a31) & 0xffffffff)
        salt = (salt ^ (salt >> 16))*U(0x7feb352d)
        salt ^= salt >> 15
        rate = 1.08+.73*(salt >> 16).astype(F)/65536.
        tick = time*rate+(salt & 65535).astype(F)/65536.
        h = salt ^ (np.floor(tick).astype(np.int32).view(U)*U(0x9e3779b9))
        h = (h ^ (h >> 16))*U(0x7feb352d)
        h = (h ^ (h >> 15))*U(0x846ca68b)
        h ^= h >> 16
        delay = .16*(h >> 28).astype(F)/15
        age = np.clip((frac(tick)-delay)/(1-delay), F(0), F(1))
        life = smooth(0, .064, age)*(1-smooth(.39, .97, age))
        # Both components share the smaller allowance for drift.
        def component(grid, bits, current):
            centre = .332+.336*(bits & 1023).astype(F)/1023
            travel = current*(.36*(1-delay)/(rate*size*(1+speed)))
            room = .168-np.sign(current)*(centre-.5)
            portion = np.maximum(room, 0)/np.maximum(np.abs(travel), .00001)
            return frac(grid)-centre, travel, portion
        x, tx, capx = component(u, h, vx*ax+vy*ay)
        y, ty, capy = component(v, h >> 10, vy*ax-vx*ay)
        carried = np.minimum(1, np.minimum(capx, capy))*age
        x, y = x-tx*carried, y-ty*carried
        d2 = x*x+y*y
        radius = np.sqrt(d2+.000009)
        width = np.clip(F(.022)+F(.54)*footprint/size, F(.022), F(.057))
        echo = .13+.04*((h ^ (h >> 10)) & 255).astype(F)/255
        # Count potential contributions BEFORE cancellations and rounding in
        # the final slope and highlights. No amplitude or epsilon threshold.
        main = np.abs(radius-.036-age*.242) < width
        tail = (np.abs(radius-.002-age*echo) < width) & (age > .12)
        crater = (radius < .071) & (age < .24)
        needed = (life > 0) & (main | tail | crater)
        if any(a.dtype != F or not np.all(np.isfinite(a)) for a in (life, age, d2, radius, echo)):
            raise ValueError("Non-finite arithmetic or promoted precision")
        yield age, life, d2, needed
        ax, ay = F(.8)*ax-F(.6)*ay, F(.8)*ay+F(.6)*ax


def groups(layout, step):
    cols, rows, aspect = layout
    # Each of 64 patches uses the 24 rain samples at half-second intervals.
    patch, sample = (q.reshape(-1, 1) for q in np.indices((64, len(RAIN))))
    lane = np.arange(cols*rows)
    x = F((patch % 8)*.37)+F(lane % cols)*step
    y = F((patch // 8)*-.37)+F(lane // cols)*(step*F(aspect))
    px, py = AIM[0]+x, AIM[1]+y
    vx = np.array([-.49847, .49847, 0, 2.4, -2.4, .08, -.9, .5], F)[patch % 8]
    vy = np.array([.15258, -.15258, 0, -2.4, 2.4, -.02, .8, .5], F)[patch % 8]
    time = F(sample)*F(.5)+F(patch // 8)*F(37.163)
    drops = np.sqrt(np.array(RAIN, F)[sample])*(1-smooth(.031, .11, step))
    if not np.all(drops > .001):
        raise ValueError("Only compare wet groups that pass the original outer test")
    return layers(px, py, time, vx, vy, step)


def measure(layout, step, *, negative=False):
    rows = {}
    for age, life, d2, needed in groups(layout, F(step)):
        for arm, limit in (("fixed", F(.34)), ("age", .094+.242*age)):
            if negative and arm == "age":
                limit = F(.08)
            keep = (life > 0) & (d2 < limit*limit)
            if np.any(needed & ~keep):
                raise ValueError("Lost a live contribution")
            active = keep.sum(axis=1)
            stats = rows.setdefault(arm, dict(groups=0, empty=0, mixed=0, full=0, lanes=0, skipped=0, needed=0))
            stats["groups"] += len(active)
            stats["empty"] += int((active == 0).sum())
            stats["full"] += int((active == keep.shape[1]).sum())
            stats["mixed"] += int(((active > 0) & (active < keep.shape[1])).sum())
            stats["lanes"] += keep.size
            stats["skipped"] += int((~keep).sum())
            stats["needed"] += int(needed.sum())
    return rows


def report():
    src = stock()[0]
    for arm in ("fixed", "age"):
        variant(src, arm)
    for layout in LAYOUTS:
        for step in STEPS:
            yield dict(layout=layout, metres=step, counts=measure(layout, step))


if __name__ == "__main__":
    print(json.dumps(list(report()), indent=2))
