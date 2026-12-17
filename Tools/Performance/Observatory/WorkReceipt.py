"""Closed, settled Wren diagnostic. One game thread across the entire PIE process."""
import argparse
import csv
import json
from pathlib import Path
import re

TAG = "GENESIS_WORK"
FIELDS = ("Ordinal", "WallUs", "User", "Kernel", "Moves", "Steps", "NoStep", "Displays")
COLUMNS = ["ULWork"+name for name in FIELDS]
INTEGER = re.compile(r"(?:0|[1-9][0-9]{0,8})")
SUM = re.compile(TAG+r" complete raw=(\d{1,4})"+
                 "".join(" "+k+r"=(\d{1,13})" for k in ("wall", "user", "kernel", "moves", "steps", "zero", "displays")))


def require(ok):
    if not ok:
        raise ValueError("Incomplete or inconsistent game-thread work diagnostic")


def control(command, enabled):
    tokens = command.removesuffix('"').split(" ")
    flags = [token for token in tokens if token.lower().startswith("-workaudit")]
    require(flags == (["-WorkAudit"] if enabled else []))
    if not enabled:
        return command
    tokens.remove("-WorkAudit")
    return " ".join(tokens)


def verify(text, header, rows, report, enabled):
    marks = list(re.finditer(TAG+r"[^\r\n]*", text, re.I))
    columns = [name for name in header if name.lower().startswith("ulwork")]
    if not enabled:
        require(not marks and not columns)
        return None
    n = len(rows)
    require(10 < n == report["raw"] <= 3000 and sorted(columns) == sorted(COLUMNS))
    require(len(marks) == 2 and marks[0].group().strip() == TAG+" begin clock=thread100ns trim=5")
    require(not re.search(r"GENESIS_PAIR_TRACE|-PairTrace|Cmd:\s*Trace\b", text, re.I))
    require(text.index("Capture started. CSV ID:") < marks[0].start() <
            text.index("Capture Stop requested") < marks[1].start() < text.index("Log file closed,"))
    final = SUM.fullmatch(marks[1].group().strip())
    require(final and int(final[1]) == n)
    indices = [header.index(name) for name in COLUMNS]
    values = []
    for index, row in enumerate(rows):
        require(len(row) > max(indices))
        cells = [row[j] for j in indices]
        require(all(INTEGER.fullmatch(x) for x in cells))
        order, wall, user, kernel, moves, steps, zero, displays = map(int, cells)
        require(order == index+1 and wall <= 60000000 and max(user, kernel) <= 600000000)
        require((wall == user == kernel == 0) if not index else wall > 0)
        require(moves <= 4096 and displays <= moves and zero <= moves and moves-zero <= steps <= 10*(moves-zero))
        if "GameThread/WandererTunic" not in header:
            require(zero+displays <= moves)
        values.append((wall, user, kernel, moves, steps, zero, displays))
    require([sum(x) for x in zip(*values)] == list(map(int, final.groups()[1:])))

    def window(begin, end):
        require(5 <= begin < end <= n-5)
        block = values[begin:end]
        wall, user, kernel, moves, steps, zero, displays = map(sum, zip(*block))
        # Accounting can arrive in large increments. Do not calculate a per-row
        # utilization or subtract CPU time from the engine's elapsed GT scope.
        return dict(begin_raw=begin, end_exclusive=end, intervals=end-begin,
                    callback_ms=wall/1000, user_ms=user/10000, kernel_ms=kernel/10000,
                    gt_cpu_ms_per_interval=(user+kernel)/10000/len(block),
                    gt_cpu_ms_per_callback_s=100*(user+kernel)/wall,
                    zero_cpu_deltas=sum(not (u or k) for _, u, k, *_ in block),
                    moves=moves, steps=steps, no_step_moves=zero, display_calls=displays,
                    steps_per_callback_s=1000000*steps/wall, cloth_cpu_ms=None, per_role=None)

    retained = window(5, n-5)
    require(retained["steps"] and retained["gt_cpu_ms_per_interval"] > 0)
    phases = {}
    cursor = 5
    for name in ("sprint", "released", "wind_change", "restored"):
        selected = report["phases"][name]
        require(cursor == selected["begin_raw"])
        phases[name] = window(cursor, selected["end_exclusive"])
        cursor = selected["end_exclusive"]
    require(cursor == n-5)
    from Tools.Performance.Observatory import StartWindow
    return dict(scope="paired PIE game thread", retained=retained, phases=phases,
                **StartWindow.aligned(report, n, window))


def main(argv=None):
    from Tools.Performance.Atmosphere import Opening
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("profile", type=Path)
    args = cli.parse_args(argv)
    try:
        result = Opening.check(args.log, args.profile, wren=True, settled=True, work_audit=True)
        print(json.dumps(result["work_audit"], indent=2, allow_nan=False))
    except (OSError, ValueError, IndexError, KeyError, OverflowError, ZeroDivisionError, csv.Error):
        cli.error("Invalid, mismatched or unsupported game-thread diagnostic")


if __name__ == "__main__":
    main()
