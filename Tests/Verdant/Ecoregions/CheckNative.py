"""Parser fixtures only. Never count synthetic events as native evidence."""
from Native import inspect, rows_for, north_study, panorama
from pathlib import Path


stations = Path(__file__).with_name("Stations.csv")


def fixture(digest, survey, reverse, north=False, shelf=False):
    rows = rows_for(stations, digest, survey)
    if north:
        rows = north_study(rows)
    if shelf:
        from Shelf import shelf_study
        rows = shelf_study(rows)
    if reverse:
        rows.reverse()
    count = len(rows)-1
    parents = rows[0]["Snapshot"]
    key = f"digest={digest} survey={survey} reverse={reverse}"
    lines = [f"V15_DEPOSITS trial=1 grouped=1 bound=1 digest={digest} parents={parents} crc=12b456ad",
             f"V15_BEGIN {key} parents={parents} metres={count*4}",
             f"V15_READY probes={count*16+1} radius=42 half=96"]
    if north:
        lines[1] += " side=1"
        lines.insert(1, "V15_PINCH side=1 veto=0 maxGrade=.75260")
    if shelf:
        lines[1] += " side=3"
        lines.insert(1, "V15_PINCH side=3 veto=0 maxGrade=.79368")
    stop = 0
    for i, row in enumerate(rows):
        x, y = row["X"], row["Y"]
        pose = f"x={x} y={y} feet={row['GroundM']}"
        if i < count:
            lines.append(f"V15_EDGE to={rows[i+1]['Index']} t={i+2} {pose}")
        if row["Station"]:
            yaw = row["ReverseYawDeg" if reverse else "ForwardYawDeg"] or "0"
            lines.append(f"V15_MIX trial=1 grouped=1 xy={x},{y} windPlaying=1 surfPlaying=1 windGain=.23 surfGain=.05")
            lines.append(f"V15_STOP {key} vertex={row['Index']} stop={4-stop if reverse else stop} "
                         f"{pose} yaw={yaw} projected=NA vale=1 grouped=1")
            lines.append(f"V15_VIEW stop={4-stop if reverse else stop} xyz_cm=1,2,3 direction=0,{yaw} fov=90")
            stop += 1
    lines.append(f"V15_END {key} visits=5 result=complete probe={count*16+1} t={count+5}")
    return lines


def test():
    for key in ["845b1ddb0", "845b1ddb1", "996ef6ce1", "cdc194a50", "cdc194a51"]:
        for rev in (0, 1):
            sample = fixture(key[:8], key[8], rev)
            inspect(sample, stations, "1", "1", True, True, "1")
            for old, new in [("V15_EDGE", "ABSENT"), ("complete", "stalled"), ("windPlaying=1", "windPlaying=0"),
                             ("bound=1", "bound=0"), ("projected=NA", "projected=1"), ("vale=1", "vale=0"),
                             (" feet=", " feet=100"), ("V15_STOP", "V15_BLOCK"), ("V15_VIEW", "MISSING"), ("grouped=1", "grouped=0")]:
                bad = "\n".join(sample).replace(old, new, 1).splitlines()
                try:
                    inspect(bad, stations, "1", "1", True, True, "1")
                except ValueError:
                    continue
                raise AssertionError(old)
    for rev in (0, 1):
        shelf = fixture("845b1ddb", "0", rev, shelf=True)
        assert inspect(shelf, stations, shelf=True)[3] == 320
        for old, new in [("side=3", "side=1"), ("veto=0", "veto=2"), ("probes=1281", "probes=1249"),
                         ("complete", "preflight"), ("V15_EDGE", "V15_BLOCK")]:
            try:
                inspect([s.replace(old, new) for s in shelf], stations, shelf=True)
            except ValueError:
                continue
            raise AssertionError(old)
        study = fixture("845b1ddb", "0", rev, True)
        assert inspect(study, stations, north=True)[3] == 312
        for sample, flag in [(study, False), (fixture("845b1ddb", "0", rev), True),
                             ([s.replace("veto=0", "veto=5") for s in study], True)]:
            try:
                inspect(sample, stations, north=flag)
            except ValueError:
                continue
            raise AssertionError("route arm")
    frames = []
    for stop in range(4, -1, -1):
        frames.append(f"V15_VIEW stop={stop} xyz_cm=0,30,155 direction=0,90 fov=90")
        for k, angle in enumerate(("88,90", "0,180", "0,-90", "0,0"), 1):
            xy = ("0,30", "-30,0", "0,-30", "30,0")[k-1]
            frames.append(f"DEEP_VIEW stop={stop} view={k} xyz_cm={xy},155 direction={angle} fov=90")
    assert len(panorama(frames)) == 25
    for old, new in [("view=2", "view=3"), ("88,90", "60,90"), ("0,30,155", "0,45,155"),
                     ("0,-90", "0,90"), ("fov=90", "fov=95"), ("DEEP_VIEW", "ABSENT")]:
        try:
            panorama("\n".join(frames).replace(old, new, 1).splitlines())
        except ValueError:
            continue
        raise AssertionError(old)
    for survey in ("0", "1"):
        north = survey == "0"
        for active in ("0", "1"):
            lines = fixture("845b1ddb", survey, 1, north)
            actual = [s.replace("MIX trial=1 grouped=1", f"MIX trial=0 grouped=0 timber={active}") for s in lines]
            inspect(actual, stations, north=north, timber=active)
            for bad in (f"timber={1-int(active)}", "missing=1"):
                edited = "\n".join(actual).replace(f"timber={active}", bad, 1).splitlines()
                try:
                    inspect(edited, stations, north=north, timber=active)
                except ValueError:
                    continue
                raise AssertionError(bad)
    print("Parser fixtures passed, 19 positive and 130 negative cases")


if __name__ == "__main__":
    test()
