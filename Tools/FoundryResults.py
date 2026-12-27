"""Read one fresh log, never reuse a token from another case or process."""
import re

NAMES = ("Material", "Quartermaster", "Artisan")
BEGIN = re.compile(r"FOUNDRY_BEGIN pid=(\d+) index=(\d+) case=(\w+) world=(\d+) clean=1$")
RESULT = re.compile(r"FOUNDRY_RESULT pid=(\d+) index=(\d+) case=(\w+) phase=(Write|Read) "
                    r"outcome=(pass|fail) seconds=(\d+\.\d+) detail=(.+)$")


def outcomes(data, pid, cases, phase, code):
    interrupted = code in (75, 124) or "YIELD player" in data
    records = {}
    pending = None
    ensure = None
    unscoped_error = False
    for line in data.splitlines():
        if "FOUNDRY_BEGIN " in line:
            match = BEGIN.search(line)
            if not match or pending is not None:
                break
            pending = match.groups()
        if "Ensure condition failed" in line:
            if not pending:
                unscoped_error = True
                break
            ensure = line[:512]
        if "FOUNDRY_RESULT " not in line:
            continue
        result = RESULT.search(line)
        i = len(records)
        if not result or not pending or i >= len(cases):
            break
        expected = (str(pid), str(i), cases[i])
        if pending[:3] != expected or result.groups()[:4] != (*expected, phase):
            break
        status, duration, detail = result.groups()[4:]
        if ensure:
            status, detail = "fail", ensure
            ensure = None
        records[cases[i]] = dict(outcome=status, seconds=float(duration), actual=detail,
                                 world=int(pending[3]), clean=True)
        pending = None
    # The editor can exit zero after RequestExitWithStatus(1). Case receipts decide.
    exit_ok = code == 0 or (code == 1 and any(r["outcome"] == "fail" for r in records.values()))
    ok = (pid and exit_ok
          and len(records) == len(cases) and data.count("FOUNDRY_BEGIN ") == len(cases)
          and data.count("FOUNDRY_RESULT ") == len(cases)
          and f"FOUNDRY_END pid={pid} count={len(cases)}" in data
          and "LogExit: Exiting" in data and "Fatal error" not in data
          and "FOUNDRY_ABORT" not in data and not unscoped_error)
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
