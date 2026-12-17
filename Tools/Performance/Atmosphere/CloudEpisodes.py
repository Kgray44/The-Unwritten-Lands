"""Describe separate opening and cloud-shadow episodes on the paired capture timeline."""
from itertools import groupby
from math import fsum


SHADOW = "GPU/VolumetricCloudShadow"
SKY = "GPU/CaptureConvolveSkyEnvMap"


def episodes(values, window):
    """Retain five-row trims and raw indices. Thresholds are descriptive only."""
    dt = values["FrameTime"]
    begin, end = 5, len(dt)-5
    stop = next((i for i in range(begin, end) if dt[i] <= 50.), end)
    shadow = values.get(SHADOW)
    sky = values.get(SKY)

    def hits(cells, limit, a, b):
        if cells is None:
            return None
        valid = [i for i in range(a, b) if cells[i] is not None and cells[i] > 0.]
        rows = [i for i in valid if cells[i] > limit]
        return dict(positive=len(valid), count=len(rows), first_rows=rows[:16])

    def describe(a, b):
        if a == b:
            return None
        return dict(begin_raw=a, end_exclusive=b, span_ms=fsum(dt[a:b]),
                    peak_frame_raw=max(range(a, b), key=dt.__getitem__),
                    over_10_shadow=hits(shadow, 10., a, b), samples=window(a, b))

    # Missing, zero or at-threshold readings interrupt a run. Never bridge
    # a gap between separate episodes or impute a recovered frame.
    run = None
    if shadow is not None:
        def elevated(i):
            return shadow[i] is not None and shadow[i] > 2.

        spans = []
        for high, indices in groupby(range(stop, end), key=elevated):
            if high:
                a = next(indices)
                spans.append((a, a + 1 + sum(1 for _ in indices)))
        if spans:
            run = max(spans, key=lambda span: span[1]-span[0])
    return dict(opening_over_50=describe(begin, stop),
                sky_over_5=hits(sky, 5., begin, end),
                longest_later_shadow_over_2=describe(*run) if run else None,
                remaining_after_run=describe(run[1], end) if run else None)
