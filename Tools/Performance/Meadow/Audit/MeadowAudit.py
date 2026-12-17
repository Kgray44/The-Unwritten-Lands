"""Bounded B05 log reader for 034. Aggregate by update, never by frame or world guess."""

from collections import Counter
import re

from Tools.FrameAudit import summary


LIMIT_US = 1500
MAX_ROWS = 20000
MAX_TICKS = 1200
COUNTS = "tick budgeted added retired queued_add queued_retire tiles".split()
TIMES = "scan_us retire_us add_us max_add_us max_retire_us total_us".split()
WORK = re.compile(" ".join([k + r"=(\d{1,9})" for k in COUNTS] +
                          [k + r"=(\d{1,10}\.\d{3})" for k in TIMES]))
SETTLED = re.compile(r"eye=-?\d+/-?\d+ tiles=(\d{1,9}) batches=(\d{1,9}) patches=(\d{1,9}) lod_scale=(\d{1,3}\.\d{2})")
PAIR = re.compile(r"host=(\d{1,9}) peer=(\d{1,9}) shared=(\d{1,9})")
ISSUE = re.compile(r"Fatal error|Ensure condition failed|Assertion failed|: Error:|out of video memory|"
                   r"queue overflow|GENESIS_\w+ FAIL|video memory has been exhausted", re.I)
SHOT = re.compile(r"Tracing Screenshot|Screenshot (?:taken|saved)|LogScreenshot:|"
                  r"LogInit: Command Line:.*(?:-\w*shots?\b|highresshot|takescreenshot)", re.I)


def work_sample(payload):
    match = WORK.fullmatch(payload)
    if not match:
        raise ValueError("Malformed work sample")
    data = match.groups()
    row = dict(zip(COUNTS, map(int, data)))
    row.update(zip(TIMES, map(float, data[len(COUNTS):])))
    if not 1 <= row["tick"] <= MAX_TICKS or row["budgeted"] > 1 or row["added"] > row["tiles"]:
        raise ValueError("Invalid tick, trial or tile counters")
    if row["added"] > 4 or (row["budgeted"] and (row["retired"] > 4 or row["tiles"] > 176)):
        raise ValueError("Update exceeded control or trial bounds")
    if not row["budgeted"] and row["queued_retire"]:
        raise ValueError("Unexpected deferred control removal")
    for op, count in (("add", "added"), ("retire", "retired")):
        maximum = row["max_" + op + "_us"]
        total = row[op + "_us"]
        if (maximum > total or (not row[count] and total)
                or total > row[count] * (maximum + .0005) + .000501):
            raise ValueError("Inconsistent operation maximum")
    # Four separately printed values can differ by 2 ns after rounding.
    if abs(sum(round(row[k]*1000) for k in TIMES[:3]) - round(row["total_us"]*1000)) > 2:
        raise ValueError("Phases do not account for total update")
    return row


def describe(rows):
    over = [r for r in rows if r["total_us"] > LIMIT_US]
    settled = [r["tick"] for r in rows if not r["queued_add"] and not r["queued_retire"]]
    stats = {key: summary([r[key] for r in rows]) for key in ("scan_us", "retire_us", "add_us", "total_us")}
    for name, count in (("add", "added"), ("retire", "retired")):
        maxima = [r["max_" + name + "_us"] for r in rows if r[count]]
        backlog = [r["queued_" + name] for r in rows]
        streak = longest = 0
        for pending in backlog:
            streak = streak + 1 if pending else 0
            longest = max(streak, longest)
        stats[name] = dict(operations=sum(r[count] for r in rows),
                           max_per_active_update_us=summary(maxima),
                           updates_with_single_overrun=sum(v > LIMIT_US for v in maxima),
                           backlog_updates=sum(v > 0 for v in backlog),
                           longest_backlog_updates=longest,
                           peak_queued=max(backlog), last_queued=backlog[-1])
    worst = max(rows, key=lambda r: r["total_us"])
    return dict(stats, count=len(rows), total_overruns=len(over),
                overruns_with_retirements=sum(r["retired"] > 0 for r in over),
                overruns_without_single_overrun=sum(
                    max(r["max_add_us"], r["max_retire_us"]) <= LIMIT_US for r in over),
                worst_tick=worst["tick"], worst_excess_us=round(max(0, worst["total_us"] - LIMIT_US), 3),
                settled_updates=len(settled), first_observed_settled_tick=settled[0] if settled else None,
                settled_at_last_observation=bool(settled and settled[-1] == rows[-1]["tick"]))


def audit(lines, expected=None, trim=0):
    """Check sequence before symmetric trim. A tick count cannot prove traversal."""
    if (type(trim) is not int or trim < 0 or (expected is not None and
            (type(expected) is not int or not 1 <= expected <= MAX_TICKS or 2 * trim >= expected))):
        raise ValueError("Invalid tick count or symmetric trim")
    warnings, issues = Counter(), set()
    rows, snapshots, pair = [], [], None
    exited = closed = paired = pair_pass = False
    builds = 0
    for line in lines:
        if closed and line.strip():
            raise ValueError("Data after log closure")
        if "Log file closed," in line:
            if not exited:
                raise ValueError("Closure before exit")
            closed = True
        builds += "GENESIS_ISLAND digest=" in line
        if "GENESIS_MEADOW_WORK_LIMIT" in line:
            issues.add("truncated work stream")
        if "GENESIS_REVIEW YIELD" in line:
            issues.add("yield")
        if ISSUE.search(line):
            issues.add("engine diagnostic")
        if SHOT.search(line):
            issues.add("screenshot")
        if ": Warning:" in line:
            if "LogModelContextProtocol: Warning: Data transmitted via this plugin" in line:
                warnings["LogModelContextProtocol"] += 1
            elif "LogTextureGraph: Warning: serialize Var v-1: NOT FOUND for None" in line:
                warnings["LogTextureGraph"] += 1
            else:
                warnings["other"] += 1
        if "LogExit: Exiting." in line:
            if exited:
                raise ValueError("Multiple exits")
            exited = True
        if "GENESIS_PAIR PASS " in line:
            pair_pass = pair is not None and not exited
        if "GENESIS_PAIR " in line or ("LogInit: Command Line:" in line and "-pairaudit" in line.lower()):
            paired = True
        match = re.search(r"\bGENESIS_(MEADOW_WORK|MEADOW|PAIR_MEADOW)\b(.*)", line)
        if not match:
            continue
        if exited or len(rows) + len(snapshots) >= MAX_ROWS:
            raise ValueError("Late or excessive records")
        key, payload = match[1], match[2].strip()
        if key == "MEADOW_WORK":
            row = work_sample(payload)
            if rows and (row["budgeted"] != rows[-1]["budgeted"] or row["tick"] <= rows[-1]["tick"]):
                raise ValueError("Mixed control, trial, worlds or tick restart")
            if (rows and row["tick"] == rows[-1]["tick"] + 1
                    and row["tiles"] != rows[-1]["tiles"] + row["added"] - row["retired"]):
                raise ValueError("Unaccounted change in resident tiles")
            rows.append(row)
        elif key == "MEADOW":
            s = SETTLED.fullmatch(payload)
            if not s or not int(s[2]) <= min(int(s[1]), int(s[3])):
                raise ValueError("Malformed settled record")
            snapshots.append(dict(tiles=int(s[1]), batches=int(s[2]), patches=int(s[3]), lod_scale=float(s[4])))
        else:
            p = PAIR.fullmatch(payload)
            if pair or not p or not 0 < int(p[3]) <= min(int(p[1]), int(p[2])):
                raise ValueError("Ambiguous or invalid pair coverage")
            paired = True
            pair = dict(host=int(p[1]), peer=int(p[2]), shared=int(p[3]))

    if rows and (paired or builds > 1):
        raise ValueError("Untagged work cannot be assigned to multiple worlds or builds")
    if not exited or not closed:
        issues.add("incomplete exit")
    if paired and not pair_pass:
        issues.add("incomplete pair")
    if warnings["other"]:
        issues.add("review warnings")
    report = dict(schema=1, warnings=dict(warnings), unassigned_settled=snapshots, pair_batches=pair,
                  pair_pass_marker=pair_pass, observed_work=len(rows), work=None)
    if rows:
        if expected is None:
            raise ValueError("Supply independently verified --expected-ticks for one actor")
        missing = expected - sum(r["tick"] <= expected for r in rows)
        extra = len(rows) + missing - expected
        if missing or extra:
            issues.add("unexpected tick coverage")
        report.update(budgeted=rows[0]["budgeted"], threshold_us=LIMIT_US,
                      expected=expected, missing=missing, extra=extra,
                      trim_each_end=trim, raw_overruns=sum(r["total_us"] > LIMIT_US for r in rows))
        if not issues:
            report["work"] = describe(rows[trim:len(rows) - trim])
    elif expected is not None or trim or not pair:
        issues.add("missing work")
    return dict(report, issues=sorted(issues))
