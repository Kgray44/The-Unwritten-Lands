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

def opening_recovery(values, release, wind):
    """Locate a cloud-heavy opening and independent return below each threshold.

    Keep untrimmed starts and phase boundaries. Different GPU and game-thread
    channels use different clocks. A shared raw index is not a render frame ID.
    """
    shadow = values.get(SHADOW)
    if shadow is None:
        return None
    start = next((i for i, v in enumerate(shadow[:5]) if v and v > 10.), None)
    if start is None:
        return None
    end = next((i for i in range(start, len(shadow)) if not shadow[i] or shadow[i] <= 10.), len(shadow))
    dt = values["FrameTime"]
    # Keep processing local to this episode. Do not label a later hitch
    # after the next control input as recovery of the initial spike.
    stop = min(end+12, wind)
    first = max(start, 5)
    result = {}
    for key, threshold in ((SHADOW, 10.), ("GPU/VolumetricCloud", 10.), (SKY, 5.),
                           ("GPUTime", 40.), ("FrameTime", 40.)):
        column = values.get(key)
        if column is None:
            continue
        hits = [i for i in range(first, min(end, wind)) if column[i] and column[i] > threshold]
        if not hits:
            continue
        # Require three consecutive positive measured values. Don't treat
        # blank or zero GPU timestamps as a recovered pass.
        recovered = next((i for i in range(hits[-1]+1, stop-2)
                          if all(v and v <= threshold for v in column[i:i+3])), None)
        last = recovered if recovered is not None else stop
        peak = max((i for i in range(first, last) if column[i]), key=column.__getitem__)
        result[key] = dict(threshold_ms=threshold, peak_raw=peak, peak_ms=column[peak],
                           first_three_below_or_equal_raw=recovered,
                           above=sum(bool(v and v > threshold) for v in column[first:last]),
                           missing_or_zero=sum(not v for v in column[first:last]))
    return dict(raw_shadow_start=start, shadow_end_exclusive=end,
                already_high_at_capture=start == 0, release_raw=release,
                shadow_high_before_release=sum(i < release for i in range(start, end)),
                retained_search_end=stop, signals=result,
                shadow_span_frame_intervals_ms=fsum(dt[start:end]))
