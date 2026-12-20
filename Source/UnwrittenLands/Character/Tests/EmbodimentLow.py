"""Events and receipts for a private, fresh BookRoute profile at 24 Hz.
Use -game -FreeGaze -FieldCamera -CrouchReview and the ordinary BookRoute guards.
No launcher. Supply the existing runner with route(), allow 24 frames to drain,
and pass its log text to verify(). Include the 10 original Shot frames for review.
"""
import math
import re

shots = (112, 121, 133, 157, 196, 222, 260, 286, 338, 393)


def route():
    events = {80: "Genesis.BookRoute LowStart", 144: "Genesis.BookRoute LowLine"}
    for frame, key, duration in ((100, "F5", 2), (115, "C", 9), (146, "B", 2),
                                 (166, "B", 2), (188, "V", 2), (205, "C", 2),
                                 (218, "C", 2), (235, "V", 2), (242, "W", 55),
                                 (249, "LeftShift", 22), (307, "C", 2),
                                 (320, "C", 2), (333, "C", 2), (345, "W", 40)):
        events[frame] = "Input.+key " + key
        events[frame+duration] = "Input.-key " + key
    for i in shots:
        assert i not in events
        events[i] = "Shot"
    for i in range(98, 399):
        if 113 <= i <= 132 or 201 <= i <= 232 or 350 <= i <= 377 or i % 3 == 0:
            events.setdefault(i, "Genesis.BookRoute Low" + str(i))
    return dict(sorted(events.items()))


def verify(text):
    expected = {i for i, cmd in route().items() if cmd.startswith("Genesis.BookRoute Low") and cmd[-1].isdigit()}
    rows = {}
    assert text.count("LOW_START beam=") == 1
    for line in text.splitlines():
        if "LOW_SAMPLE " not in line:
            continue
        data = {k: float(v) for k, v in re.findall(r"(\w+)=([\w.+-]+)", line.split("LOW_SAMPLE ", 1)[1])}
        i = int(data["i"])
        assert i not in rows and all(math.isfinite(v) for v in data.values()), line
        rows[i] = data
    assert rows.keys() == expected, (expected-rows.keys(), rows.keys()-expected)
    assert text.count("GENESIS_NOTICE No waymarks yet") == 1
    assert "GENESIS_NOTICE Give the journey a moment." not in text
    # A sustained key emits multiple pressed events under Enhanced Input.
    # Once down, preserve the same request until the next physical edge.
    for i in sorted(expected):
        if 117 <= i <= 124:
            assert rows[i]["want"] and rows[i]["down"], rows[i]
    start = rows[111]
    assert start["empty"] and not start["first"] and not start["kit"], start
    assert start["half"] > 80 and start["thigh"] > 25 and start["shin"] > 25
    for i, row in rows.items():
        assert abs(row["dt"]-1/24) < .001 and row["ground"] == 1, row
        assert abs(row["base"]-start["base"]) < 1.5, row
        assert abs(row["half"]-(68 if row["down"] else start["half"])) < .15, row
        assert all(abs(row[k]-start[k]) < .25 for k in ("thigh", "shin")), row
        if 126 <= i <= 204 or 229 <= i <= 345:
            assert row["down"] and row["speed"] < 169, row
        if 126 <= i <= 142:
            assert 39 < start["hip"]-row["hip"] < 54 and min(row["kneeL"],row["kneeR"]) > 20, row
            assert all(abs(row[k]-start[k]) < 4 for k in ("left", "right")), row
        if 153 <= i <= 163:
            assert row["kit"] > 0 and not row["first"], row
        if 199 <= i <= 234:
            assert row["first"] and row["kit"] == 0, row
        if 212 <= i <= 217:
            assert not row["down"], row
        if 303 <= i <= 345:
            assert abs(row["roof"]-150) < .1 and row["head"] < 149 and not row["first"], row
            if 312 <= i <= 318 or i >= 339:
                assert row["want"] == 0, row
            if 324 <= i <= 330:
                assert row["want"] == 1, row
    eyes = [rows[i]["eye"] for i in sorted(rows) if 201 <= i <= 232]
    assert 38 < max(eyes)-min(eyes) < 68, eyes
    # Every input edge has its own CSV slot. Normalize differences over missing frames.
    view = [rows[i] for i in sorted(rows) if 201 <= i <= 232 or 113 <= i <= 132]
    peak = max(abs(b["eye"]-a["eye"])/(b["f"]-a["f"]) for a,b in zip(view,view[1:]) if b["i"]-a["i"] < 4)
    assert peak < 21, peak
    strides = [row for i,row in rows.items() if 255 <= i <= 294]
    assert max(r["speed"] for r in strides) > 155
    assert max(r["footX"] for r in strides)-min(r["footX"] for r in strides) > 15
    assert strides[-1]["cloth"] > strides[0]["cloth"]
    end = rows[396]
    assert end["x"] > 570 and not end["down"] and not end["want"] and abs(end["hip"]-start["hip"]) < 6, end
    assert any(r["down"] and not r["want"] and r["roof"] > 0 for i,r in rows.items() if i > 345)
    assert not any(not r["down"] and r["x"] < 510 for i,r in rows.items() if i >= 345)
    return dict(samples=len(rows), peak_eye_cm_per_frame=peak, hip_drop=start["hip"]-rows[132]["hip"],
                exit_x=end["x"], max_low_speed=max(r["speed"] for r in strides))
