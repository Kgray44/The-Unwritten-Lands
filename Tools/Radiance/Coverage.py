"""Bench-only coverage experiment in output pixels. No game, save or physics writes."""
import math
from statistics import pstdev


def projected(width, depth_cm=590., diameter_cm=.78, hfov_deg=66.):
    """Ideal round strand perpendicular to sight, no aspect crop."""
    if min(width, depth_cm, diameter_cm) <= 0 or not 0 < hfov_deg < 180:
        raise ValueError("invalid perspective")
    return diameter_cm * width / (2 * depth_cm * math.tan(math.radians(hfov_deg / 2)))


def smooth_max(x, y, band=.18):
    return max(x, y) + max(0., band - abs(x-y))**2 / (4*band)


def trial(reference_px, ring, gauge=1., gap_px=math.inf, target=2., band=.08):
    """Use one common gain per gauge family. Exact end rings seat into the boots.
    gap_px, when supplied, is the available extra diameter before a projected contact.
    """
    if not (0 <= ring <= 12 and 0 < gauge and 0 < reference_px and 0 <= gap_px):
        raise ValueError("invalid coverage")
    # Smoothly join physical width, trial target and 65% maximum growth.
    goal = smooth_max(reference_px, target, band)
    capped = -smooth_max(-goal, -1.65*reference_px, band)
    t = min(1., min(ring, 12-ring)/2.)
    growth = max(0., capped-reference_px)*gauge*t*t*(3.-2.*t)
    return reference_px*gauge + min(growth, gap_px)


def phase_error(diameter, filtered=False, angle=0.):
    """Standard deviation of integrated 1D coverage across subpixel phases.
    Analytic box filter is an ideal control, not an Unreal rendering result.
    """
    # Column through an infinite straight line. Divide by cos to cover the
    # angled section, then normalize back to perpendicular width.
    cosine = math.cos(math.radians(angle))
    radius = diameter/(2*cosine)
    extent = math.ceil(radius)+2
    def coverage(phase):
        distance = [abs(i-phase) for i in range(-extent, extent+1)]
        if filtered:
            return sum(max(0., min(d+.5, radius) - max(d-.5, -radius)) for d in distance)
        return sum(d < radius for d in distance)
    return cosine * pstdev(coverage((i+.5)/256) for i in range(256))


def sweep(width):
    totals = [0.] * 3
    count = 0
    for depth in range(450, 741, 10):
        p = projected(width, depth)
        for i, d in enumerate((p, trial(p, 6), trial(p, 6, target=2.2, band=.18))):
            for angle in range(0, 46, 5):
                totals[i] += phase_error(d, angle=angle)
        count += 10
    return [round(t / count, 4) for t in totals]


if __name__ == "__main__":
    print("width physical_px trial_px point_sd trial_sd box_sd")
    for width in (1280, 1920, 2048, 2560, 3840):
        p = projected(width)
        q = trial(p, 6)
        print(width, *(f"{x:.4f}" for x in (p, q, phase_error(p), phase_error(q), phase_error(p, True))))
    print("width mean_sd_physical mean_sd_2px mean_sd_2.2px")
    for width in (1280, 1920, 2048, 2560, 3840):
        print(width, *sweep(width))
