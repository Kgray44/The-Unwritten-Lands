"""Visually isolate the stand behind the glacial arrival using real camera and walking inputs."""
from pathlib import Path
import re
import sys

SHOTS = (450, 485, 510, 535, 550, 561, 579, 608, 640, 674, 696, 717, 740)


def route():
    events = {405: "Input.+key V", 406: "Input.-key V", 425: "Genesis.BookRoute Canopy",
              522: "Input.+key W", 554: "Input.-key W", 588: "Genesis.BookRoute Roots",
              651: "Genesis.BookRoute ReturnUpland", 685: "Input.+key W", 717: "Input.-key W"}
    for f in SHOTS:
        events[f-1] = "Genesis.BookRoute Observe"
        events[f] = "Shot"
    return ",".join(f"{f}:{v}" for f, v in sorted(events.items()))


def check(path, extra):
    data = path.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "-UplandLook" in data
    assert not re.search(r"Fatal error|Ensure condition|: Error:|end=fallback|retained opening only", data)
    assert ("-UplandStand" in data) == extra
    commands = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', data)
    assert ",".join(f"{i}:{cmd}" for cmd, i in commands) == route()
    ready = data.split("CsvExecCommand : Shot",1)[0]
    for marker in ("VALLEY_READY recipe=8 available=1 producer=54530104 digest=1d843395",
                   "VERDANT_PILOT_PROOF ids=a9003f56c38e9b49 trunks=a013381e8894b023 full=01d4c212a12331f8",
                   "VALLEY_PILOT proxies=48 herbs=1010 ", "ARBOR V8 READY total=55 groups=5 skipped=0",
                   f"VALLEY_STAND registered=48 additional={12 if extra else 0} step_ms="):
        assert ready.count(marker)==1, marker
    if extra:
        for marker in ("VERDANT_UPLAND_PROOF ids=1535f2d595dafd62 trunks=431bdd1a25fec928 full=eb94c5a86e079305",
                       "VALLEY_UPLAND proxies=12 herbs=271", "ARBOR V8_UPLAND READY total=17 groups=5 skipped=0"):
            assert ready.count(marker)==1, marker
        assert "ARBOR V8_UPLAND end=travel visible=1 total=17" in data
    else:
        assert "ARBOR V8_UPLAND" not in data and "VERDANT_UPLAND" not in data
    saved = path.parents[1]/"Tests"/("BookRoute-"+path.stem)/"Saved"
    assert not list(saved.rglob("*.sav"))
    images = list((saved/"Screenshots").glob("*/ScreenShot*.png"))
    assert len(images)==len(SHOTS)
    for p in images:
        with p.open("rb") as f:
            assert f.read(24)[16:]==bytes.fromhex("00000500000002d0")
    views = re.findall(r"COVE_WEST_VIEW pawn=([^\r\n]+)", data)
    assert len(views)==len(SHOTS)
    xyz = [tuple(map(float, r.split()[0].split(","))) for r in views]
    assert max(xyz[7][:2]) < -200 and max(map(abs,xyz[-1][:2])) < 200, xyz
    yaw = [float(v.rsplit(",",1)[1]) for v in views]
    assert all(abs(a+135)<1 for a in yaw[:9]) and all(abs(a-45)<1 for a in yaw[9:]), yaw
    print(path.stem, xyz[7], re.findall(r"VALLEY_STAND [^\r\n]+", ready))
    meshes = re.findall(r"ARBOR V8 group=.*?poses=\w+|ARBOR V02 split=.*?poses=\w+",data)
    assert len(meshes)>=5
    return views, meshes


if __name__ == "__main__":
    if sys.argv[1:]==["--route"]:
        print(route())
    else:
        assert __debug__ and len(sys.argv)==3
        assert check(Path(sys.argv[1]),False)==check(Path(sys.argv[2]),True)
        print("PASS matched glacial woodland views and original trees")
