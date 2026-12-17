"""Read buffered pipeline diagnostics from one closed Core Development smoke."""
import argparse
import json
from pathlib import Path
import re

from .. import Cohort, Replay

RECORD = re.compile(
    r"phase=(sample|final|engine) tick=(\d{1,4}) us=(\d{1,13}) file=(\d{1,10}) requests=(-1|\d{1,10}) "
    r"runtime=(\d{1,10}) graphics=(\d{1,10}) compute=(\d{1,10}) precached=(\d{1,10})")
END = re.compile(r"end_us=(\d{1,13}) count=(\d{1,2})")
FLAG = " -PipelineAudit"


def require(value):
    if not value:
        raise ValueError("Incomplete or inconsistent pipeline trial")


def scan(lines):
    rows = []
    stop = None

    def filtered():
        nonlocal stop
        output = False
        command = False
        for line in lines:
            if line.startswith("LogInit: Command Line:"):
                clean = line.rstrip()
                require(not command and clean.endswith(FLAG) and Cohort.COMMAND.fullmatch(clean[:-len(FLAG)]))
                command = True
                yield clean[:-len(FLAG)]+"\n"
                continue
            stamp = Replay.STAMP.match(line)
            if stamp and stamp[3].startswith("LogExit: Preparing to exit."):
                output = True
            if stamp and stamp[3].startswith("LogExit: Exiting."):
                output = False
            if "GENESIS_PIPELINE" not in line:
                yield line
                continue
            prefix = "LogTemp: Display: GENESIS_PIPELINE "
            require(output and command and stop is None and stamp and stamp[3].startswith(prefix))
            body = stamp[3][len(prefix):].strip()
            if match := END.fullmatch(body):
                stop = int(match[1])
                require(int(match[2]) == len(rows))
                continue
            m = RECORD.fullmatch(body)
            require(m and len(rows) < 16)
            tick, us, tasks, active, runtime, graphics, compute, precached = map(int, m.groups()[1:])
            require(tasks < 2**31 and max(active, runtime, graphics, compute, precached) < 2**32)
            rows.append(dict(phase=m[1], tick=tick, us=us, file_tasks=tasks,
                             active_requests=None if active == -1 else active,
                             runtime=runtime, graphics_hitches=graphics, compute_hitches=compute,
                             precached_hitches=precached))
        require(command)

    launch, _ = Replay.scan(filtered())
    band = launch["shutdown_log_intervals"]
    require(launch["binary"] == "UnwrittenLands" and launch["configuration"] == "Development"
            and launch["floor_probes"] == 240 and launch["final_dx_cm"] >= 1500
            and band and stop is not None and len(rows) >= 3)
    final, engine = rows[-2:]
    n = final["tick"]
    require(launch["floor_probes"] <= n <= 1024 and final["phase"] == "final" and engine["phase"] == "engine"
            and engine["tick"] == n and stop >= engine["us"])
    require([(r["phase"], r["tick"]) for r in rows[:-2]] ==
            [("sample", i) for i in range(1, n) if i <= 4 or i % 32 == 0])
    # Request counts are gauges. The runtime atomics are read separately and
    # can be transiently skewed. Never add them or require matching splits.
    for a, b in zip(rows, rows[1:]):
        require(all(b[k] >= a[k] for k in ("us", "runtime", "graphics_hitches",
                                         "compute_hitches", "precached_hitches")))
    require((stop-final["us"])/1000 <= launch["shutdown_ms"]+5)
    require((stop-engine["us"])/1000+5 >= band["slate_to_pre_exit_ms"])
    return dict(schema=1, qualification="NOT RUN", readings=rows,
                final_to_engine_ms=(engine["us"]-final["us"])/1000,
                engine_to_pre_exit_ms=(stop-engine["us"])/1000,
                shutdown_log_ms=launch["shutdown_ms"], slate_to_pre_exit_log_ms=band["slate_to_pre_exit_ms"])


def audit(path):
    require(path.stat().st_size <= 16 << 20)
    with path.open(encoding="utf-8-sig", errors="replace") as stream:
        return scan(stream)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    args = cli.parse_args()
    try:
        print(json.dumps(audit(args.log), indent=2, allow_nan=False))
    except Replay.Deferred:
        raise SystemExit(75)
    except (ValueError, OSError, KeyError, IndexError, OverflowError):
        cli.error("Use one complete opt-in packaged pipeline log")
