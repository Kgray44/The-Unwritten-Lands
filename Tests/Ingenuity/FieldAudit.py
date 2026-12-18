"""Verify the isolated Windward proof and actual in-engine stills."""
import math
from pathlib import Path
import re
import struct
import sys


def require(test, reason):
    if not test:
        raise ValueError(reason)


def audit(text, root):
    require(not re.search(r"Fatal error:|Assertion failed:|Ensure condition failed:|INGENUITY FIELD FAIL", text),
            "runtime failure")
    markers = re.findall(r"INGENUITY FIELD motion ([^\r\n]*)", text)
    require(markers in ([], ["active"]), "motion profile")
    release = "menu=1 rebuild=1 stale=1 lamps=2 wind=1 released=1 ac=3 motor=1"
    require(re.findall(r"INGENUITY FIELD PASS ([^\r\n]*)", text) ==
            [release + (" motion=1" if markers else "")], "unverified release")
    require("INGENUITY FIELD mounted temporary stand parts=4" in text, "no stand")
    require(re.fullmatch(r"IGE02-Field-\d{8}-\d{6}", root.name), "private profile")
    for arg in ("-IngenuityFieldReview", "-WaymarkTest", "-RenderOffscreen", "-unattended", "-SaveToUserDir"):
        require(arg in text, arg)
    commands = re.findall(r"INGENUITY FIELD chose (.*?) parts=(\d) gate=(\d) layout=(\d)", text)
    brakes = re.findall(r"INGENUITY FIELD brake step=(\d+) ([^\r\n]+)", text)
    require([step for step, _ in brakes] == (["51", "52", "77", "78"] if markers else []),
            "brake samples")
    if markers:
        require(sum(n == "Brake" for n, *_ in commands) == 3, "brake commands")
        start = 0
        for token in ("motion active", "shot=Windturn ", "chose Brake ", "brake step=51 ", "brake step=52 ",
                      "chose Change load ", "shot=Return ", "chose Brake ", "brake step=77 ", "brake step=78 ",
                      "PASS "):
            at = text.find("INGENUITY FIELD "+token, start)
            require(at >= start, "brake route "+token)
            start = at+1
    for step, values in brakes:
        row = {k:float(v) for k,v in re.findall(r"(\w+)=(\S+)", values)}
        require(all(math.isfinite(v) for v in row.values()) and abs(row["residual_J"]) < 1e-7 and
                0 <= row["shaft_rad_s"] <= 9 and 0 <= row["pump_rad_s"] <= 550, "brake "+step)
        if step in ("52", "78"):
            require(row["shaft_rad_s"] == row["pump_rad_s"] == row["settling"] == 0, "stopped "+step)
        elif step == "51":
            require(row["pump_rad_s"] == 0 and row["settling"] == 1, "wind brake")
        else:
            require(row["shaft_rad_s"] == 0 and row["settling"] == int(row["pump_rad_s"] > 0),
                    "impeller brake")
    require([(n, p) for n,p,g,c in commands if n in ("Remove module","Fit next module")] ==
            [("Remove module", "3"), ("Fit next module", "4")], "reassembly")
    for name, expected, index in (("Open gate one step","12341234",2), ("Close gate one step","32103210",2),
                                  ("Change circuit","123",3)):
        require("".join(r[index] for r in commands if r[0] == name) == expected, name)
    shots = {}
    for name, values in re.findall(r"INGENUITY FIELD shot=(\w+) (.+)", text):
        row = {k:float(v) for k,v in re.findall(r"(\w+)=(\S+)", values)}
        require(all(math.isfinite(v) for v in row.values()) and abs(row["residual_J"]) < 1e-7, name)
        shots[name] = row
    require(list(shots) == ["Arrival","Readings","Operate","Lanterns","Output","Wind","Freewind","Windturn",
                            "Delta","Return"], "route")
    require(sum(n=="Cycle alternator wiring" for n,*_ in commands)==3 and
            sum(n=="Drive pump with DC motor" for n,*_ in commands)==1, "drive controls")
    ac, pump = shots["Delta"], shots["Return"]
    require(ac["hz"]>0 and ac["watts"]==0 and ac["a_W"]==ac["b_W"]==ac["c_W"]>0, "AC bank")
    require(pump["rpm"]==0 and pump["return_L_s"]<0 and pump["motor_W"]>0 and
            pump["battery_J"] < ac["battery_J"] and pump["hz"]==0, "motor return")
    for name in shots:
        files = list(root.rglob("Field-"+name+".png"))
        require(len(files) == 1 and files[0].stat().st_size > 4000, name+" image")
        with files[0].open("rb") as stream:
            header = stream.read(24)
        require(header.startswith(b"\x89PNG\r\n\x1a\n") and min(struct.unpack(">II", header[16:])) >= 600,
                name+" dimensions")
    start, run, wind = shots["Arrival"], shots["Lanterns"], shots["Wind"]
    require(start["upper_L"] == 900 and start["battery_J"] == 0 and start["rpm"] == 0, "initial state")
    require(run["upper_L"] < 900 and min(run["battery_J"],run["watts"],run["rpm"],run["a_W"]) > 0
            and run["a_W"] == run["b_W"], "power path")
    require(wind["wind_mps"] >= 0, "wind unavailable")
    for label in ("Freewind","Windturn"):
        row = shots[label]
        require(row["wind_mps"] >= 0 and row["watts"] == 0 and row["upper_L"] == wind["upper_L"], "unloaded wind")
        if 3.5 <= row["wind_mps"] < 25:
            require(row["rpm"] > 0, "rotor failed to turn")
    return shots


if __name__ == "__main__":
    print("PASS private field",audit(Path(sys.argv[1]).read_text(encoding="utf-8-sig", errors="replace"),
                                     Path(sys.argv[2])))
