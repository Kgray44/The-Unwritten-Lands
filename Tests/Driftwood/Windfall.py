"""Compare two closed StormView visits against the same physical spruce.
python -B Tests/Driftwood/Windfall.py EVIDENCE TESTS NEW_OUTPUT.html
Use the parent directories of Storm153A.log and BookRoute-Storm153A.
The two linked placement parents are a narrower result than two-sided
visual coverage. One airborne particle can contribute several updates.
"""
import argparse
import base64
import json
from pathlib import Path
import re
import struct
import sys

import StormPlants

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"Verdant"/"Zephyr"))
import StormView

need = StormPlants.require


def linked(logs):
    arms = StormView.compare(*logs)
    need(max(max(a["counts"]) for a in arms) <= 600, "review chart range")
    rows = []
    worlds = set()
    for log in logs:
        result = StormPlants.check(log)
        worlds.add(result["tree"][0])
        need("Log file closed," in log and not re.search(r"Fatal error|Ensure condition|: Error:", log),
             "failed session")
        need(result["hits"] == 0 and log.count("source=eye craft=") == 2 and
             len(re.findall(r"WOODLAND_CONTACT .*source=eye .* water=dry ", log)) == 2,
             "different contact")
        rows.append(sorted(re.findall(r"STORM_PLANT (.+)", log)))
    need(len(worlds) == 2 and rows[0] == rows[1] and len(rows[0]) == 11, "different plant set")
    plants = []
    parents = {}
    for row in rows[0]:
        d = dict(p.split("=") for p in row.split())
        name = {"503":"Fern", "411":"Moss", "412":"Maple seedling"}[d["code"]]
        dist = float(d["distance_m"])
        plants.append([dist, name, float(d["sun"])])
        parents.setdefault(d["parent"], []).append((name, round(dist, 2)))
    first, second = logs
    observations = re.findall(r"ZEPHYR_BARK (.+)", first)
    need(len(observations) == 7 and "ZEPHYR_BARK " not in second, "changed slide profile")
    (generation,) = re.findall(r"WOODLAND_BODY installed=1 version=3303 source=\d+ generation=(\d+)", first)
    ticks = set()
    hits = set()
    flank = first.split("REGION_SITE name=StormLeft ", 1)[1].split("REGION_SITE name=StormRight ", 1)[0]
    for raw in observations:
        fields = [s.split("=",1) for s in raw.split()]
        d = dict(fields)
        tick = int(d["tick"])
        need(len(d) == len(fields) and d["generation"] == generation and
             d["event"] == "9537249463940356182" and d["framed"] == d["drawn"] == d["sliding"] == d["fitted"] == "1"
             and d["embedded"] == "0" and -.001 <= float(d["min_mm"]) <= float(d["max_mm"]) < 1000,
             "wrong or unframed contact")
        need(tick not in ticks and raw in flank and
             flank.index(raw) < flank.index(f'ZEPHYR_STORM generation={generation} event={d["event"]} tick={tick} '),
             "stale slide")
        ticks.add(tick)
        matches = parents.get(d["parent"], [])
        need(len(matches) == 1, "ambiguous placement parent")
        hits.add(matches[0])
    need(hits == {("Fern", 3.90), ("Moss", 2.40)} and sorted(plants)[0][:2] == [.65809, "Fern"],
         "different source trees")
    return dict(arms=arms, plants=sorted(plants))


def build(evidence, tests, output):
    logs = [(evidence/f"Storm153{suffix}.log").read_text(encoding="utf8") for suffix in "AB"]
    data = linked(logs)
    photos = []
    for suffix, log in zip("AB", logs):
        for j, frame in enumerate((320, 822, 120, 622), 4):
            name = f"ScreenShot{j:05}"
            need(re.search(rf'\]\[\s*{frame}\]LogCore: Display: Tracing Screenshot "{name}" taken with size: 1280 x 720', log),
                 "missing timed capture")
            path = tests/f"BookRoute-Storm153{suffix}/Saved/Screenshots/WindowsEditor/{name}.png"
            need(path.stat().st_size < 4000000, "unexpected screenshot size")
            png = path.read_bytes()
            need(png.startswith(b"\x89PNG\r\n\x1a\n") and struct.unpack(">II", png[16:24]) == (1280,720),
                 "unexpected screenshot")
            photos.append("data:image/png;base64," + base64.b64encode(png).decode())
    template = Path(__file__).with_name("Windfall.html").read_text(encoding="utf8")
    need(template.count("const data=DATA;") == 1 and len(set(photos)) == 8, "template or captures")
    page = template.replace("DATA", json.dumps(dict(data, photos=photos)))
    need(output.suffix == ".html" and len(page) < 44000000, "unexpected output")
    with output.open('x', encoding='utf8') as out:
        out.write(page)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("evidence", "tests", "output"):
        parser.add_argument(arg, type=Path)
    build(**vars(parser.parse_args()))
