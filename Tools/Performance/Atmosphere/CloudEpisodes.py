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
    def longest(column, start, threshold):
        if column is None:
            return None

        def elevated(i):
            return column[i] is not None and column[i] > threshold

        spans = []
        for high, indices in groupby(range(start, end), key=elevated):
            if high:
                a = next(indices)
                spans.append((a, a + 1 + sum(1 for _ in indices)))
        return max(spans, key=lambda span: span[1]-span[0], default=None)

    run = longest(shadow, stop, 2.)
    depth = longest(values.get("GPU/ShadowDepths"), begin, 7.)
    # Identify the GPU episode independently of the first slow engine
    # frames. A 150-row reference must be complete and disjoint.
    gpu = longest(values.get("GPUTime"), begin, 50.)
    return dict(opening_over_50=describe(begin, stop),
                longest_gpu_over_50=describe(*gpu) if gpu else None,
                tail_150=describe(end-150, end) if end-150 >= begin and (not gpu or gpu[1] <= end-150) else None,
                longest_shadow_depths_over_7=describe(*depth) if depth else None,
                sky_over_5=hits(sky, 5., begin, end),
                longest_later_shadow_over_2=describe(*run) if run else None,
                remaining_after_run=describe(run[1], end) if run else None)


def stall_signals(values):
    """Report coincident observations only. Timings on one row may cover different work."""
    dt = values["FrameTime"]
    gpu = "GPUTime"
    visibility = "Exclusive/RenderThread/EventWait/Visibility"
    cloud = "GPU/VolumetricCloud"
    delay = "DrawSceneCommand_StartDelay"
    columns = (SHADOW, cloud, visibility, gpu, "FrameTime", delay)
    limits = (10., 10., 50., 50., 33.3, 50.)

    def reading(k, i):
        return values[k][i] if k in values else None

    def high(k, i):
        v = reading(k, i)
        return v is not None and v > limits[columns.index(k)]

    def counts(a, b):
        slow = [i for i in range(a, b) if high("FrameTime", i)]
        measured = [i for i in slow if reading(gpu, i) and reading(gpu, i) > 0]
        available = [i for i in measured if all(reading(k, i) is not None for k in columns[:3])]
        elevated = [i for i in available if all(high(k, i) for k in columns[:4])]
        return dict(rows=b-a, slow=len(slow), missing_or_zero_gpu=len(slow)-len(measured),
                    gpu_at_most_20=sum(reading(gpu, i) <= 20. for i in measured),
                    with_cloud_visibility_gpu=len(available), coincident=len(elevated),
                    first_coincident=elevated[:8], last_coincident=elevated[-1] if elevated else None)

    # Align to the longest continuous raw shadow episode over 10 ms.
    # A dropped sample ends an episode but cannot establish recovery.
    top = None
    for flag, group in groupby(range(len(dt)), key=lambda i: high(SHADOW, i)):
        if not flag:
            continue
        part = list(group)
        if not top or len(part) > len(top):
            top = part
    summary = None
    if top:
        a, b = top[0], top[-1]+1
        signals = {}
        for k, threshold in zip(columns, limits):
            high_rows = [i for i in range(a, b) if high(k, i)]
            if not high_rows:
                continue
            last = high_rows[-1]
            after = reading(k, last+1) if last+1 < len(dt) else None
            signals[k] = dict(threshold_ms=threshold, high_rows=len(high_rows),
                              last_high_in_shadow_span=last, next_raw_value=after)
        summary = dict(begin_raw=a, end_exclusive=b, span_ms=fsum(dt[a:b]), signals=signals,
                       edges=[dict(raw=i, samples={k: reading(k, i) for k in columns})
                              for i in range(max(0, b-2), min(len(dt), b+5))])
    return dict(leading=counts(0, 5), retained=counts(5, len(dt)-5),
                trailing=counts(len(dt)-5, len(dt)), longest_raw_shadow_span=summary)
