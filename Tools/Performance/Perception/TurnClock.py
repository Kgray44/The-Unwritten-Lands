"""Cross-check Unreal's global frame counter with Windward's 60 Hz PIE clock.

Use only after TurnReceipt.session has validated and ordered the log. Unreal
prints the last three frame digits. The global counter can advance without
a world tick. A gap never moves an arrival to a different simulation tick.
"""
from .Sleeve import ROW
from .TurnSurvey import LEG
from .TurnWork import integer, require, tick_at


def witness(text, native, start_seconds):
    first = tick_at(start_seconds)
    require(0 < len(native) <= 320)
    origin = None
    updates = anchors = excess = last_tick = 0
    # Fail closed beyond one normal 10 Hz meadow interval over the entire
    # walk. This is a diagnostic admission bound, never a timing tolerance.
    budget = 6
    for line in text.splitlines():
        row = ROW.fullmatch(line)
        if not row:
            continue
        stamp = int(row[1])
        if row[3].startswith("TURN_WORK "):
            require(updates < len(native))
            phase, data = native[updates]
            updates += 1
            require(integer(data["seq"], 1, 320) == updates and min(phase,5) == anchors)
            frame = integer(data["frame"], 1, 2**63-1)
            require(frame % 1000 == stamp)
            tick = tick_at(data["game"])
            if origin is None:
                origin = frame-tick
            gap = frame-tick-origin
        elif row[3].startswith(("TURN START ", "TURN LEG ")):
            require(origin is not None and anchors < 5)
            tick = first+anchors*LEG
            anchors += 1
            # Bound the wrap using the absolute native counter on either
            # side. START and all four legs must agree with that timeline.
            gap = (stamp-tick-origin) % 1000
        else:
            continue
        require(last_tick <= tick and excess <= gap <= budget)
        if tick == last_tick:
            require(gap == excess)
        last_tick, excess = tick, gap
    require(updates == len(native) and anchors == 5)
    return dict(native_updates=updates, route_anchors=anchors, extra_editor_frames=excess)
