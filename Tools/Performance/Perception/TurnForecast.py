"""Offline scores for a validated TurnSurvey census and its populated tile changes.

Deadlines are first game-thread observations, not timestamps of generation or
submission. No bare tiles, pending queue, payloads or rendering are observed.
"""
from math import hypot, radians
from types import SimpleNamespace

from . import MeadowForecast as F
from .MeadowReplay import ratio
from .TurnSurvey import LEG, TOTAL, yaw_error


def require(ok):
    if not ok:
        raise ValueError("Inconsistent TurnSurvey forecast evidence")


def number(value, limit):
    return type(value) in (int, float) and -limit <= value <= limit


def counts(record, **expected):
    require(type(record) is dict and all(type(record.get(k)) is int and record[k] == v
                                         for k, v in expected.items()))


def decode(value):
    x, y = divmod(abs(value)-1, 101)
    return x-50, y-50


def changes(values, initial):
    require(type(values) is list and len(values) <= (192 if initial else 196)
            and all(type(v) is int and 1 <= abs(v) <= 101*101 for v in values)
            and values == sorted(values) and len(set(map(abs, values))) == len(values))
    added = tuple(decode(v) for v in values if v > 0)
    # Retirement order within a tick is unknown. Use the replay's XY tie break.
    retired = tuple(decode(v) for v in reversed(values) if v < 0)
    require((added and not retired) if initial else (len(added) <= 4 and len(retired) <= 192))
    return F.Delta(added=added, retired=retired)


def history(samples, census, legs, cuts):
    require(type(samples) is list and len(samples) == TOTAL+1 and type(legs) is list and len(legs) == 4
            and type(cuts) is list and len(cuts) == 3)
    counts(census, samples=TOTAL+1, replaced=0, changed=0)
    for i, leg in enumerate(legs):
        counts(leg, leg=i+1, tick=(i+1)*LEG, yaw=180*(i % 2))
        require(type(leg.get("aligned")) is int and LEG-6 <= leg["aligned"] <= LEG
                and number(leg.get("x_cm"), 20000) and number(leg.get("max_y_cm"), 100)
                and leg["max_y_cm"] >= 0 and number(leg.get("max_gap_cm"), 1e12) and leg["max_gap_cm"] >= 0)
    live, seen, retained = set(), set(), set()
    added = removed = returns = peak = population = 0
    trace = []
    for tick, row in enumerate(samples):
        require(type(row) is list and len(row) == 5)
        index, x, y, yaw, values = row
        require(type(index) is int and index == tick and number(x, 20000) and number(y, 20000)
                and number(yaw, 180))
        delta = changes(values, tick == 0)
        require(live.issuperset(delta.retired) and live.isdisjoint(delta.added))
        if tick:
            added += len(delta.added)
            removed += len(delta.retired)
            returns += sum(k in seen for k in delta.added)
        else:
            counts(census, initial=len(delta.added))
        live.difference_update(delta.retired)
        live.update(delta.added)
        seen.update(delta.added)
        require(1 <= len(live) <= 192 and len(seen) <= 256)
        peak = max(peak, len(live))
        population += len(live)

        cut = False
        if tick:
            i, offset = divmod(tick-1, LEG)
            leg = legs[i]
            error = yaw_error(yaw, leg["yaw"])
            # The producer checks the unrounded camera angle. Accepted records
            # at exactly two printed degrees can lie on either side of the edge.
            first = LEG-leg["aligned"]
            require(error >= 2-.000005 if offset < first else error <= 2+.000005)
            if i and offset <= first:
                retained.intersection_update(live)
                if offset == first:
                    counts(cuts[i-1], tick=tick, live=len(live), retained=len(retained))
            if tick % LEG == 0:
                counts(leg, batches=len(live), returns=returns, exact=returns)
                require(hypot(x-leg["x_cm"], y) <= leg["max_gap_cm"]+leg["max_y_cm"]+1)
                retained = live.copy()
            # Only the planned input turn and observed heading discontinuity
            # affect predictions. No future leg or cut totals drive scheduling.
            cut = (i > 0 and offset == 0) or yaw_error(yaw, previous_yaw) >= 90
        previous_yaw = yaw
        trace.append((F.Pose(round(tick*1_000_000/60), x, y, radians(yaw), cut), delta))

    counts(census, final=len(live), peak=peak, distinct=len(seen), added=added, removed=removed,
           returns=returns, exact=returns)
    require(all(type(census.get(k)) is int and census[k] >= 0 for k in ("valid_bounds", "unknown_bounds"))
            and census["valid_bounds"]+census["unknown_bounds"] == population)
    return trace


def score(shadow, total):
    prepared = shadow.reused+shadow.hits
    fallback = total-prepared
    unused = shadow.issued-shadow.hits-shadow.late-shadow.cancelled
    require(min(fallback, unused) >= 0 and shadow.peak_jobs <= F.MAX_COLD and shadow.peak <= F.MAX_WARM+F.MAX_COLD)
    return dict(mode="combined" if shadow.warm and shadow.predict else "warm" if shadow.warm else "forecast",
                assumed_ready_us=shadow.latency, issued=shadow.issued, hits=shadow.hits, late=shadow.late,
                cancelled=shadow.cancelled, unused_at_end=unused, invalid=shadow.invalid,
                warm_hits=shadow.reused, evicted=shadow.evicted, expired=shadow.expired,
                peak_slots=shadow.peak, peak_jobs=shadow.peak_jobs, peak_reserved_bytes=shadow.peak*F.RESERVE,
                fallback=fallback, preparation_count=fallback+shadow.issued, wasted=shadow.issued-shadow.hits,
                preparation_recall=ratio(prepared, total), prediction_recall=ratio(shadow.hits, total),
                precision=ratio(shadow.hits, shadow.issued))


def evaluate(samples, census, legs, cuts):
    """Validate private observations, then return only aggregate hypothetical scores."""
    trace = history(samples, census, legs, cuts)
    previous, initial = trace[0]
    stock = SimpleNamespace(radius=4800, live=set(initial.added))
    models = [F.Shadow(latency, warm, predict) for latency in (50_000, 200_000, 400_000)
              for warm, predict in ((True, False), (False, True), (True, True))]
    for now, delta in trace[1:]:
        stock.live.difference_update(delta.retired)
        stock.live.update(delta.added)
        for shadow in models:
            shadow.update(previous, now, stock, delta)
        previous = now
    return dict(scope="Model against observed game-thread populated arrivals. No measured readiness or savings.",
                hz=60, samples=len(trace), range_cm=stock.radius, waiting="unknown, modeled empty",
                warm_identity="tile key only", warm_ttl_us=F.TTL, horizon_us=F.HORIZON,
                assumed_slot_bytes=F.RESERVE, warm_cap=F.MAX_WARM, job_cap=F.MAX_COLD,
                added=census["added"], retired=census["removed"], returns=census["returns"],
                peak_live=census["peak"], cut_samples=sum(pose.cut for pose, _ in trace),
                models=[score(shadow, census["added"]) for shadow in models])
