"""Check a disposable Cove -> random island -> Cove walk, then a cold return.

Use --route save or --route load for the two csvExecCmds strings at 24 Hz.
Run with SAVE_LOG PROFILE after the first exit. Keep the printed SHA-256.
Run with SAVE_LOG PROFILE RESTART_LOG SHA256 after the second exit.
"""
import argparse
import hashlib
import re
from pathlib import Path


ROUTES = {
    "save": "450:Shot,461:Input.+key W,571:Input.-key W,600:Shot,620:Input.+key K,621:Input.-key K,"
            "870:Input.+key N,871:Input.-key N,1180:Shot,1230:Input.+key F5,1231:Input.-key F5,"
            "1630:Shot,1640:Input.+key W,1680:Input.-key W,1700:Shot",
    "load": "450:Shot,465:Input.+key L,466:Input.-key L,805:Shot,900:Input.+key F5,901:Input.-key F5,"
            "1320:Shot,1330:Input.+key W,1380:Input.-key W,1400:Shot",
}


def snapshot(profile):
    files = sorted((profile / "Saved/SaveGames").glob("CoveProbe_*.sav"))
    assert len(files) == 2, files
    sha = hashlib.sha256()
    for file in files:
        assert 4 < file.stat().st_size <= 65536
        data = file.read_bytes()
        assert data.startswith(b"GVAS")
        sha.update(file.name.encode())
        sha.update(hashlib.sha256(data).digest())
    return sha.hexdigest()


def check(text, route):
    assert "LogExit: Exiting." in text and "-ValleyReturn" in text
    assert not re.search(r": Error:|Fatal error|Ensure condition|end=fallback|Incompatible save", text)
    events = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
    assert ",".join(f"{i}:{cmd}" for cmd, i in events) == ROUTES[route], events
    actions = re.findall(r"VALLEY_RETURN action=(\w+) version=(\d+) id=([0-9A-Fa-f]{32}) "
                         r"digest=([0-9a-f]{8}) x=([-\d.]+) y=([-\d.]+)", text)
    assert text.count("VALLEY_RETURN action=") == len(actions)
    other, home = actions[-2:]
    assert other[:2] == ("visited", "7") and home[:2] == ("visited", "8")
    assert other[2] != home[2] and other[3] != home[3] == "13780f7c"
    if route == "save":
        assert actions[:-2] == [("saved", *home[1:]), ("saved", *other[1:])]
    else:
        assert len(actions) == 2
    assert re.findall(r"GENESIS_ISLAND digest=(\w+)", text) == [home[3], other[3], home[3]]
    assert text.count("VALLEY_GENESIS recipe=8") == 2
    _, first, last = text.split("VALLEY_GENESIS recipe=8")
    first = first.split("ARBOR V8 end=travel", 1)[0]
    assert text.count("ARBOR V8 end=travel visible=1 total=28 ") == 2
    for visit in first, last:
        for receipt in (
            "VALLEY_READY recipe=8 available=1 producer=54530103 digest=13780f7c",
            "GENESIS_BASIN area_m2=84064.00 spring=0.317936 mid=0.458541 outlet=0.515194",
            "GENESIS_REACH prepared=1 verify=1 mismatches=0 vertices=63505 ",
            "VERDANT_PILOT_PROOF ids=2a6aa01eb9609e6a trunks=0f41108fc0a7ac08 full=b3740891b6d0247a",
            "VALLEY_PILOT proxies=23 herbs=872 ",
            "ARBOR V02 selected=3896 ",
            "ARBOR V02 READY control=0 total=5395 digest=13780f7c",
            "ARBOR V8 READY total=28 groups=5 skipped=0 digest=13780f7c",
        ):
            assert visit.count(receipt) == 1, receipt
        assert visit.index("ARBOR V8 READY") < visit.index("CsvExecCommand : Shot")
    poses = r"ARBOR V8 group=(.+?) build_ms="
    groups = re.findall(poses, last)
    assert len(groups) == 5 and groups == re.findall(poses, first)
    # The receipt describes the requested location. Check the actual pawn too.
    x, y = map(float, home[-2:])
    assert 1000 < x < 3000 and abs(y) < 1
    landed = last.split("VALLEY_RETURN action=visited version=8")[1]
    still, walking = landed.split("CsvExecCommand : Input.+key W")
    floor = r"FindFloor: BP_ThirdPersonCharacter.*?location X=([-\d.]+) Y=([-\d.]+)"
    points = re.findall(floor, still)
    assert len(points) > 100
    assert all(abs(float(a)-x) < 1 and abs(float(b)-y) < 1 for a, b in points[-50:])
    assert float(re.findall(floor, walking)[-1][0]) > x + 400
    return other, home, groups


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--route", choices=ROUTES)
    parser.add_argument("args", nargs="*")
    opts = parser.parse_args()
    if opts.route:
        print(ROUTES[opts.route])
    elif not __debug__ or len(opts.args) not in (2, 4):
        parser.error("use assertions and supply SAVE_LOG PROFILE [RESTART_LOG SHA256]")
    else:
        log, profile, *restart = opts.args
        result = check(Path(log).read_text(errors="replace"), "save")
        digest = snapshot(Path(profile))
        if restart:
            assert digest == restart[1], "waymark bytes or names changed"
            assert result == check(Path(restart[0]).read_text(errors="replace"), "load")
        print("PASS", "cold restart" if restart else "round trip", result[1], digest)
