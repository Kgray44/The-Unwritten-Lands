"""Read one fresh log, never reuse a token from another case or process."""
import math
import re

NAMES = ("Material", "Quartermaster", "Artisan")
# Native UE log prefix or bare token used by isolated portable fixtures.
PREFIX = r"(?:\[[0-9.:-]+\]\[\s*[0-9]+\])?"
LOG = PREFIX + r"LogTemp: Display: "
BEGIN = re.compile(r"(?:" + LOG + r")?FOUNDRY_BEGIN pid=([0-9]+) index=([0-9]+) case=(\w+) world=([0-9]+) clean=1")
RESULT = re.compile(r"(?:" + LOG + r")?FOUNDRY_RESULT pid=([0-9]+) index=([0-9]+) case=(\w+) phase=(Write|Read) "
                    r"outcome=(pass|fail) seconds=([0-9]+\.[0-9]+) detail=(.+)")
END = re.compile(r"(?:" + LOG + r")?FOUNDRY_END pid=([0-9]+) count=([0-9]+)")
EXIT = re.compile(PREFIX + r"LogExit: Exiting\.")
MARKER = re.compile(r"FOUNDRY_(?:BEGIN|RESULT|END|ABORT)")


def outcomes(data, pid, cases, phase, code):
    interrupted = code in (75, 124) or "YIELD player" in data
    records = {}
    pending = None
    ensure = None
    invalid = (type(pid) is not int or pid <= 0 or not cases or len(set(cases)) != len(cases)
               or not set(cases) <= set((*NAMES, "Fault")) or phase not in ("Write", "Read") or type(code) is not int)
    ended = exited = False
    for line in data.splitlines():
        marks = MARKER.findall(line)
        exiting = "LogExit: Exiting" in line
        # One exact protocol token per line. Even a malformed or duplicate
        # terminal token after an otherwise complete session invalidates it.
        if len(marks) > 1 or (marks and exiting):
            invalid = True
            break
        if "Ensure condition failed" in line:
            if not pending or ended or exited:
                invalid = True
                break
            ensure = line[:512]
        if exiting:
            if not EXIT.fullmatch(line) or not ended or exited or pending is not None:
                invalid = True
                break
            exited = True
        if not marks:
            continue
        marker = marks[0]
        if ended or exited or marker == "FOUNDRY_ABORT":
            invalid = True
            break
        i = len(records)
        if marker == "FOUNDRY_BEGIN":
            match = BEGIN.fullmatch(line)
            if not match or pending is not None or i >= len(cases):
                invalid = True
                break
            pending = match.groups()
            if pending[:3] != (str(pid), str(i), cases[i]) or len(pending[3]) > 10 or not 0 < int(pending[3]) <= 2**32-1:
                invalid = True
                break
        elif marker == "FOUNDRY_RESULT":
            result = RESULT.fullmatch(line)
            if not result or not pending or i >= len(cases):
                invalid = True
                break
            expected = (str(pid), str(i), cases[i])
            if pending[:3] != expected or result.groups()[:4] != (*expected, phase):
                invalid = True
                break
            status, duration, detail = result.groups()[4:]
            seconds = float(duration)
            if not math.isfinite(seconds) or not detail.strip():
                invalid = True
                break
            if ensure:
                status, detail = "fail", ensure
                ensure = None
            records[cases[i]] = dict(outcome=status, seconds=seconds, actual=detail,
                                     world=int(pending[3]), clean=True)
            pending = None
        elif marker == "FOUNDRY_END":
            match = END.fullmatch(line)
            if not match or match.groups() != (str(pid), str(len(cases))) or pending is not None or i != len(cases):
                invalid = True
                break
            ended = True
    # The editor can exit zero after RequestExitWithStatus(1). Case receipts decide.
    exit_ok = code == 0 or (code == 1 and any(r["outcome"] == "fail" for r in records.values()))
    ok = (not invalid and exit_ok and ended and exited and pending is None
          and len(records) == len(cases) and "Fatal error" not in data)
    for name in cases:
        if interrupted or not ok:
            reason = "yield or timeout" if interrupted else "incomplete or inconsistent session"
            if not pid and code == 75:
                reason = "lease unavailable"
            state = "blocked" if not pid else ("interrupted" if interrupted else "fail")
            record = records.setdefault(name, dict(actual=reason, seconds=None))
            if "outcome" in record:
                record["observedBeforeInterruption"] = record["outcome"]
            record.update(outcome=state, failure=reason)
        else:
            record = records[name]
            record["failure"] = record["actual"] if record["outcome"] == "fail" else None
    return records
