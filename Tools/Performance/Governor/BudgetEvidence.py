"""Verify #16 paired diagnostics. Never treat log frame IDs as CSV row numbers."""
import math
import re

from Tools import FrameAudit

DISPATCH, COLLECT = "GenesisBudgetDispatch", "GenesisBudgetCollect"
PATTERN = re.compile(
    r"seq=(\d{1,3}) dispatch=(\d{1,20}) collect=(\d{1,20}) "
    r"queue_ms=(\d{1,5}\.\d{4}) query_ms=(\d{1,5}\.\d{4}) lag_ms=(\d{1,5}\.\d{4}) "
    r"local=(\d{1,20}) budget=(\d{1,20}) nonlocal=(\d{1,20}) system_budget=(\d{1,20}) "
    r"pool=(-?\d{1,20}) required=(-?\d{1,20}) cached=(-?\d{1,20}) over=(-?\d{1,20}) pressure=([0123])")


def require(ok):
    if not ok:
        raise ValueError("Missing, mixed or incomplete paired GPU budget evidence")


def control(command, enabled):
    selectors = [s.strip('"').lower() for s in command.split() if s.strip('"').lower().startswith("-budgetprobe")]
    require(selectors == (["-budgetprobe"] if enabled else []))


def decode(value):
    match = PATTERN.fullmatch(value)
    require(match)
    parts = match.groups()
    seq, dispatch, collect = map(int, parts[:3])
    queued, query, lag = map(float, parts[3:6])
    local, budget, system, limit, pool, demand, cached, over, level = map(int, parts[6:])
    require(0 < seq <= 120 and dispatch < collect < 1 << 64 and queued+query+lag <= 3000.0002)
    require(max(local, budget, system, limit) < 1 << 64)
    require((budget or not local) and (limit or not system))
    require((budget == 0) == (level == 0))
    if budget:
        require(level >= (3 if local/budget >= .9 else 2 if local/budget >= .75 else 1))
    require(all(-1 <= n < (1 << 63) for n in (pool, demand, cached, over)))
    require(pool != 0 and demand != 0 and (demand > 0 or cached == over == -1))
    return dict(sequence=seq, dispatched=dispatch, collected=collect, queue_ms=queued, query_ms=query,
                lag_ms=lag, local_bytes=local if budget else None, local_budget_bytes=budget or None,
                nonlocal_bytes=system if limit else None, nonlocal_budget_bytes=limit or None,
                pool_bytes=pool, required_bytes=demand, cached_bytes=cached, over_bytes=over, pressure=level)


def columns(header, rows, name):
    require(header.count(name) == 1)
    index = header.index(name)
    result = {}
    for i, row in enumerate(rows):
        if index >= len(row) or not row[index]:
            continue
        value = float(row[index])
        require(math.isfinite(value) and value.is_integer() and 0 <= value <= 120)
        if value:
            seq = int(value)
            require(not result or seq == next(reversed(result))+1)
            result[seq] = i
    require(result)
    return result


def verify(text, header, rows, enabled):
    marks = re.finditer(r"GENESIS_BUDGET [^\n\r]*", text)
    if not enabled:
        require(next(marks, None) is None and DISPATCH not in header and COLLECT not in header)
        return None
    records = []
    for mark in marks:
        require(len(records) < 122)
        records.append((mark.start(), mark.group().removeprefix("GENESIS_BUDGET ").strip()))
    require(len(records) >= 3 and records[0][1] == "begin")
    end = re.fullmatch(r"end outstanding=([01])", records[-1][1])
    require(end and records[0][0] < text.index("Capture started. CSV ID:") <
            text.index("Capture Ended. Writing CSV") < records[-1][0] < text.index("Log file closed,"))
    samples = {}
    previous = 0
    for _, line in records[1:-1]:
        obs = decode(line)
        require(obs["sequence"] == len(samples)+1 and obs["dispatched"] >= previous)
        previous = obs["collected"]
        samples[obs["sequence"]] = obs

    issued = columns(header, rows, DISPATCH)
    received = columns(header, rows, COLLECT)
    # At most one outstanding request can cross either capture boundary.
    leading = received.keys() - issued.keys()
    trailing = issued.keys() - received.keys()
    require(not leading or leading == {min(issued)-1})
    require(not trailing or trailing == {max(received)+1})
    require(received.keys() <= samples.keys())
    require(max(issued) <= len(samples)+int(end[1]))
    pairs = sorted(issued.keys() & received.keys())
    require(pairs)
    for seq in pairs:
        require(issued[seq] <= received[seq])
    for seq in issued:
        if seq-1 in received:
            require(received[seq-1] <= issued[seq])

    aligned = [samples[s] for s in pairs]
    local = [v for v in aligned if v["local_budget_bytes"] is not None]
    system = [v for v in aligned if v["nonlocal_budget_bytes"] is not None]
    def stats(values):
        return FrameAudit.summary(list(values))
    return dict(samples=len(aligned), leading_collections=len(leading), trailing_requests=len(trailing),
                valid_local=len(local), valid_nonlocal=len(system),
                local_pct=stats(100*v["local_bytes"]/v["local_budget_bytes"] for v in local),
                min_spare_bytes=min((v["local_budget_bytes"]-v["local_bytes"] for v in local), default=None),
                nonlocal_bytes=stats(v["nonlocal_bytes"] for v in system),
                queue_ms=stats(v["queue_ms"] for v in aligned), query_ms=stats(v["query_ms"] for v in aligned),
                lag_ms=stats(v["lag_ms"] for v in aligned), csv_gap=stats(received[s]-issued[s] for s in pairs),
                streaming={k: stats(v[k] for v in aligned if v[k] >= 0)
                           for k in ("pool_bytes", "required_bytes", "cached_bytes", "over_bytes")})
