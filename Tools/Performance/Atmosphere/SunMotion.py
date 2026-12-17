"""Replay the default Golden Coast to Moonlit Waters blend without running a renderer."""
import json
import math


def smooth(t):
    u = min(1., max(0., t))
    return u * u * (3. - 2. * u)


def sample(t, reverse=False):
    # CoastClimate.h, SetFaceDefaults, ClimateAt, ApplyFace and ApplyNight.
    # 10 s transition, 8.5 s sky, 18 s full settle. Use the shortest yaw arc.
    u = smooth(t / 8.5)
    moon = 1. - u if reverse else u
    elevation = 9. - 17. * moon
    yaw = 157. + 36. * moon
    return (elevation, yaw), 8. * (1. - moon)**3, .17 * smooth((moon - .45) / .55)


def direction(pose):
    el, az = map(math.radians, pose)
    return math.cos(el)*math.cos(az), math.cos(el)*math.sin(az), math.sin(el)


def tip(pose):
    # Planar ground and a 10 m vertical occluder. No VSM or visibility inference.
    el, az = map(math.radians, pose)
    length = 10. / math.tan(el)
    return length * math.cos(az), length * math.sin(az)


def angle(a, b):
    return math.degrees(2 * math.asin(min(1., math.dist(direction(a), direction(b)) / 2)))


def simulate(threshold, reverse=False, max_hold_s=.3):
    if not math.isfinite(threshold) or threshold < 0 or not math.isfinite(max_hold_s) or max_hold_s <= 0:
        raise ValueError("Invalid threshold")
    last, _, _ = sample(0., reverse)
    changes = dual = 0
    moved_at = 0.
    max_error = max_shift = jump = 0.
    for tick in range(1, 181):
        now = tick / 10.
        requested, sun, moon = sample(now, reverse)
        dual += sun > 0 and moon > 0
        if requested != last and (angle(last, requested) >= threshold or
                                  now - moved_at >= max_hold_s - 1e-9 or now >= 8.5):
            changes += 1
            jump = max(jump, angle(last, requested))
            moved_at, last = now, requested
        max_error = max(max_error, angle(last, requested))
        if min(last[0], requested[0]) >= 2.:
            max_shift = max(max_shift, math.dist(tip(last), tip(requested)))
    return dict(reverse=reverse, threshold_deg=threshold, changes=changes, both_positive_ticks=dual,
                max_error_deg=max_error, max_step_deg=jump, max_tip_error_m_above_2deg=max_shift,
                settled=last == sample(18., reverse)[0])


if __name__ == "__main__":
    for reverse in (False, True):
        for threshold in (0., .05, .25, .5, 1.):
            print(json.dumps(simulate(threshold, reverse), allow_nan=False))
