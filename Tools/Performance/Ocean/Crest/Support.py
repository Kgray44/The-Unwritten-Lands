"""Deterministic float32 model of both new gates. No shader or engine required."""
import json


def measure(*, across_limit=7.65):
    import numpy as np

    def sweep(lower, upper, count, edges):
        mid = np.array(edges, dtype=np.float32)
        return np.unique(np.concatenate((np.linspace(lower, upper, count, dtype=np.float32), mid,
                         np.nextafter(mid, np.float32(-np.inf)), np.nextafter(mid, np.float32(np.inf)))))

    def ramp(a, b, value):
        t = np.clip((value-np.float32(a))/np.float32(b-a), 0., 1.)
        return t*t*(3.-2.*t)

    # Along and across are the expression's own projected coordinates.
    x = sweep(-16, 28, 177, [-8.01, -8, -3, -1, 0, 1, 4, 13, 20, 20.01])[:, None]
    y = sweep(-10, 10, 81, [s*v for s in (-1, 1) for v in (.315, 2.835, 5.265, 7.63425, 7.65)])[None, :]
    rates = sweep(0, .6, 7, [.23207, .233, .27401, .27792, .28, .28127, .28172, .387])
    inside = (x > -8.01) & (x < 20.01) & (np.abs(y) < across_limit)
    count = active = clipped = zeros = signed = 0
    for rate in rates:
        width = (2.1+1.8*ramp(0,13,x))*(1.+.45*ramp(.233,.387,rate)*ramp(-3,1,x))
        jet = ramp(0,.28,rate)*ramp(-8,-1,x)*(1.-ramp(4,20,x))*(1.-ramp(.15,1.35,np.abs(y)/width))
        if jet.dtype != np.float32 or not np.isfinite(jet).all() or jet.min() < 0 or jet.max() > 1:
            raise ValueError("Invalid runoff model")
        if (jet[~inside] != 0).any():
            raise ValueError("Clipped a live jet")
        seam = 4.*jet*(1.-jet)
        for phase, wave, strength in ((26., -.0, 0.), (28.1, -.36, 1.88), (30.2, .109, 2.)):
            value = (wave*(1.-.38*jet+.12*seam)+.032*jet*np.sin(2.42*x-3.1*phase)
                     +.027*strength*seam*np.sin(1.37*x+2.27*phase))
            for mask in (jet != 0, inside):
                trial = np.where(mask, value, np.float32(wave))
                if value.dtype != np.float32 or not np.array_equal(value, trial):
                    raise ValueError("Lost displacement")
                signed += int(np.count_nonzero(np.signbit(value) != np.signbit(trial)))
            count += value.size
            active += int(np.count_nonzero(jet))
            clipped += int(np.count_nonzero(~inside))
            zeros += int(np.count_nonzero(value == 0))
    return dict(cases=count, live=active, exact_skips=count-active, extent_skips=clipped,
                zero_outputs=zeros, sign_changes_across_both_arms=signed)


if __name__ == "__main__":
    print(json.dumps(measure()))
