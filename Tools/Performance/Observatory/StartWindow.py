"""Use the same complete retained engine rows for O00 and O06 readouts."""
import math


def split(dt, release, window):
    # Inputs are validated positive FrameTime milliseconds in CSV row order.
    # Never include the release marker to complete a short opening.
    if not 5 < release < len(dt)-5:
        raise ValueError("Missing retained sprint or release")
    if math.fsum(dt[5:release]) < 1000.:
        return dict(first_second=None, after_first_second=None)
    left, right = 6, release
    while left < right:
        mid = (left+right)//2
        if math.fsum(dt[5:mid]) < 1000.:
            left = mid+1
        else:
            right = mid
    return dict(first_second=window(5, left), after_first_second=window(left, len(dt)-5))


def aligned(report, count, window):
    # The GT callback has a different clock. Use the original frame bounds
    # instead of accumulating callback time or CPU deltas for a new cut.
    first, rest = report.get("first_second"), report.get("after_first_second")
    if first is None and rest is None:
        return dict(first_second=None, after_first_second=None)
    if first is None or rest is None or not (
            first["begin_raw"] == 5 < first["end_exclusive"] == rest["begin_raw"]
            <= report["phases"]["sprint"]["end_exclusive"] < rest["end_exclusive"] == count-5):
        raise ValueError("Inconsistent opening boundaries")
    stop = first["end_exclusive"]
    return dict(first_second=window(5, stop), after_first_second=window(stop, count-5))
