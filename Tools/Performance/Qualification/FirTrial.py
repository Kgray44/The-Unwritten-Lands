"""Validate #20 separately from both production and the 054 multi-observer route."""
import re

ARMS = ("control", "spray", "bark", "wind", "surface", "both")
SELECTOR = re.compile(r"-sprays|GENESIS_SPRAYS", re.I)


def control(line, arm):
    if arm is None:
        if SELECTOR.search(line):
            raise ValueError("Use the fir experiment reader")
        return
    flags = [v.strip('"') for v in line.split() if SELECTOR.search(v)]
    if (arm not in ARMS or flags != ["-SpraysArm="+arm] or
            any(s in line.lower() for s in ("-nativefirlod", "-outlet", "-classiccoast", "-stoneaudit",
                                             "-ringage", "-ringfixed"))):
        raise ValueError("Missing or mixed fir experiment")


def verify(text, arm, recipe, trees):
    if arm is None:
        control(text, None)
        return None
    marks = list(re.finditer(r"GENESIS_SPRAYS[^\r\n]*", text, re.I))
    stop = list(re.finditer(r'CSVEvent "Cmd: CsvProfile STOP" \[Frame \d+\]', text))
    count = {4: 7342, 5: 7357}.get(recipe)
    expected = [f"GENESIS_SPRAYS {phase} arm={arm} worlds=2 firs_each={count} authored_m=145"
                for phase in ("join", "finish")]
    if (count is None or trees != [count] or arm not in ARMS or
            [m.group().strip() for m in marks] != expected or len(stop) != 1 or
            not text.index("GENESIS_CREEK_PAIR PASS") < marks[0].start() < text.index("GENESIS_PAIR joined ")
            < text.index("Capture started. CSV ID:") < stop[0].start() < marks[1].start()
            < text.index("GENESIS_PAIR PASS local listen server and remote client")):
        raise ValueError("Incomplete or out-of-order fir experiment")
    return dict(arm=arm, worlds=2, firs_each=count, authored_m=145)
