"""Replay a new solo journey with the offscreen BookRoute Slate key driver.
Use a fresh BookRoute-* private UserDir for menu and reuse it for load.
Add -WayfinderSkipFront for load so the front menu does not consume L and F5.
Pass --route menu or --route load for 24 Hz CSV commands.
"""
import argparse
import hashlib
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools"))
from Package import moss_ready, canopy_ready, wildwood_receipt, woodland_ready

ROUTES = {
    "menu": (
        "205:Genesis.BookRoute Down,215:Genesis.BookRoute Down,230:Genesis.BookRoute Frame,"
        "250:Genesis.BookRoute Enter,265:Genesis.BookRoute Down,279:Genesis.BookRoute Frame,"
        "290:Genesis.BookRoute Enter,390:Genesis.BookRoute Frame,408:Genesis.BookRoute Enter,"
        "820:Shot,831:Input.+key W,857:Shot,882:Input.+key V,883:Input.-key V,886:Shot,907:Shot,"
        "928:Shot,949:Shot,970:Shot,991:Shot,1012:Shot,1033:Shot,1054:Shot,1075:Shot,"
        "1098:Input.-key W,1120:Shot,1125:Input.+key D,1145:Input.-key D,1200:Input.+key K,"
        "1201:Input.-key K,1220:Shot,1450:Input.+key N,1451:Input.-key N,1670:Shot,"
        "1690:Input.+key F5,1691:Input.-key F5,2070:Shot,2080:Input.+key W,2130:Input.-key W,"
        "2150:Shot"),
    "load": (
        "450:Shot,465:Input.+key L,466:Input.-key L,805:Shot,900:Input.+key F5,901:Input.-key F5,"
        "1320:Shot,1330:Input.+key W,1380:Input.-key W,1400:Shot"),
}


def snapshot(profile):
    saves = sorted((profile / "Saved/SaveGames").glob("Probe_*.sav"))
    assert len(saves) == 3, saves
    digest = hashlib.sha256()
    for save in saves:
        assert 4 < save.stat().st_size <= 65536
        data = save.read_bytes()
        assert data.startswith(b"GVAS")
        digest.update(save.name.encode())
        digest.update(hashlib.sha256(data).digest())
    return digest.hexdigest()


# The two isolated passage receipts include the actual stream obstacle.
# Each tuple fixes terrain, discharge and the precise ordered planting hashes.
PASSAGES = {
    31: ("d18624af", "65600.00 spring=0.350000 mid=0.514610 outlet=0.563696",
         65585, 131757, 129, 5186, 4136, 48, 41, 761, 6,
         "73aab1c448ce0a5d", "dbcfbb8c1e1edb5e", "34d16217f1c865fc"),
    109: ("0aeba0a3", "125824.00 spring=0.227230 mid=0.341564 outlet=0.380302",
          59409, 125583, 137, 5117, 3662, 26, 24, 776, 5,
          "75e8bfa4b82b13aa", "fd56f9286e843ce5", "cdc549b1e6e04569"),
    205: ("1d843395", "81568.00 spring=0.102104 mid=0.383576 outlet=0.387033",
          69297, 135485, 162, 5953, 4270, 55, 48, 1010, 16,
          "a9003f56c38e9b49", "a013381e8894b023", "01d4c212a12331f8"),
    207: ("bf9257ba", "106976.00 spring=0.059104 mid=0.101051 outlet=0.106700",
          61153, 127321, 127, 3476, 2358, 45, 31, 700, 5,
          "dc5f0f852d7265f8", "867af61d24268f53", "a8b6ce1995114ac7"),
    222: ("88e632a1", "70928.00 spring=0.283573 mid=0.433482 outlet=0.476467",
          62817, 129001, 155, 5915, 4440, 70, 62, 934, 20,
          "3769caf02939f0a5", "531aeebca7c613aa", "d47448c031f37e0e"),
}


BOOK = {"Cove": None, "Birch": 31, "Bluff": 109, "Shelf": 205, "Sound": 207, "Gorge": 222, "Wildwood": 204, "Corrie": 232, "Ridge": 204}
UPLANDS = {"Shelf": 10, "Sound": 10, "Gorge": 11}


def book_route(route, choice, cancel=False):
    # One fresh profile. Continue Journey is hidden and Cancel starts focused.
    more = {"Cove": "", "Birch": "255:Genesis.BookRoute Down,",
            "Bluff": "255:Genesis.BookRoute Down,260:Genesis.BookRoute Down,"}
    if choice=="Ridge":
        more[choice]="".join(f"{f}:Genesis.BookRoute Down," for f in (251,253,255,257,259,261,263,264))
    if choice=="Corrie":
        more[choice]="".join(f"{f}:Genesis.BookRoute Down," for f in (251,253,255,257,259,261,263))
    if choice in UPLANDS or choice=="Wildwood":
        more[choice] = "".join(f"{f}:Genesis.BookRoute Down," for f in (252,254,256,259,262,264)[:list(BOOK).index(choice)])
    commands = ROUTES[route].replace("265:Genesis.BookRoute Down,",
                                     more[choice] + "265:Genesis.BookRoute Down,")
    if cancel:
        commands = commands.replace("230:Genesis.BookRoute Frame,",
            "220:Genesis.BookRoute Enter,225:Genesis.BookRoute Enter,230:Genesis.BookRoute Frame,")
    return commands


# A4 is display-only. Keep the original five parent pose checks from the
# control run, then check each nonempty subgroup and its own return hash.
def broadleaf_groups(visit, book, control):
    birch = book == "Birch"
    frames = re.findall(r"ARBOR A4 original=(\d+) poses=([a-f0-9]{8})\b", visit)
    original = [re.fullmatch(r"(\d+) mesh=\w+ count=\d+ poses=([a-f0-9]{8})", p).groups() for p in control]
    assert len(frames) == 5 and frames == original
    expected = {
        ("101", "SM_RedSpruceD_Spire"): 12 if birch else 10,
        ("202", "SM_SugarMapleCove_Vault"): 1 if birch else 2,
        ("202", "SM_Broadleaf_Bower"): 1 if birch else 2,
        ("202", "SM_Broadleaf_HighFork"): 4 if birch else 1,
        ("203", "SM_SugarMaple_Reach"): 1,
        ("301", "SM_PaperBirch_Switch"): 7 if birch else 2,
        ("302", "SM_PaperBirch_Lantern"): 6 if birch else 2,
        ("302", "SM_Broadleaf_Pillar"): 8 if birch else 2,
        ("302", "SM_Broadleaf_Arch"): 8 if birch else 3,
    }
    if not birch:
        expected["203", "SM_Broadleaf_Fan"] = 1
    found = re.findall(r"ARBOR V8 group=(\d+) mesh=(\w+) count=(\d+) poses=[a-f0-9]{8} build_ms=", visit)
    assert len(found) == len(expected) == visit.count("ARBOR V8 group=")
    assert {(form, mesh): int(n) for form, mesh, n in found} == expected, found


def audit(log, route, current=False, passage=None, humus=False, book=None, cancel=False, control=None, ordinary=False, prior_terrain=None):
    data = log.read_text(errors="replace")
    upland = book in UPLANDS
    if upland:
        assert current and "-Arbor" not in data and "-ValleyUplands" not in data
    elif control is not None:
        assert book in ("Birch", "Bluff")
        assert bool(re.search(r"-ArborVariety\b", data)) != ordinary
    else:
        assert "-ArborVariety" not in data and "ARBOR A4 " not in data
    n_groups = UPLANDS.get(book, 5 if control is None else (9 if book == "Birch" else 10))
    assert ("-CoveHumus" in data) == humus and (not humus or passage is not None)
    if book:
        assert current and passage is None and not humus
        assert "-CoveMenuReview" in data and "-CovePassage" not in data
        assert not re.search(r"-CoveMenu\d+\b|-CoveWest|-CoveSupports", data)
        passage = BOOK[book]
    # A cold start must recover the previous geography from the mark alone.
    if route == "load":
        assert "-WildwoodRidge" not in data
    if book == "Ridge":
        assert "-WildwoodRidge" not in data
    ridge = book == "Ridge" or book == "Wildwood" and (
        prior_terrain == "cdc194a5" if route == "load" else "-WildwoodRidge" in data)
    if ridge:
        assert "-WildwoodAretes" not in data and "-CorrieRelief" not in data and "-WildwoodCompare" not in data
        terrain="cdc194a5"
    elif book=="Corrie":
        terrain="996ef6ce"
    elif book=="Wildwood":
        terrain = "845b1ddb"
    elif passage is None:
        terrain, basin = "13780f7c", "84064.00 spring=0.317936 mid=0.458541 outlet=0.515194"
        vertices, sampled, fitted, forest, selected = 63505, 129673, 130, 5395, 3896
        trees, proxies, herbs, vault = 28, 23, 872, 8
        ids, trunks = "2a6aa01eb9609e6a", "0f41108fc0a7ac08"
        proof = ""
    else:
        if not book:
            assert current and "-CovePassage" in data and "-CoveMenuReview" in data
            assert set(re.findall(r"-CoveMenu(\d+)\b", data)) == {str(passage)}
        (terrain, basin, vertices, sampled, fitted, forest, selected, trees,
         proxies, herbs, vault, ids, trunks, full) = PASSAGES[passage]
        proof = " full=" + full
    assert "LogExit: Exiting." in data and "-VerdantGenesis" not in data
    assert not re.search(r": Error:|Fatal error|Ensure condition|end=fallback|Incompatible save", data)
    events = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', data)
    expected = book_route(route, book, cancel) if book else ROUTES[route]
    if cancel and route == "menu":
        assert book
        # Activate the focused Cancel, reopen the picker and choose a valley.
        assert data.index('Genesis.BookRoute Enter" [Frame 290]') < data.index("VALLEY_RETURN action=saved")
    assert ",".join(f"{i}:{cmd}" for cmd, i in events) == expected, events
    actions = re.findall(r"VALLEY_RETURN action=(\w+) version=(\d+) id=([0-9A-Fa-f]{32}) "
                         r"digest=([0-9a-f]{8}) x=([-\d.]+) y=([-\d.]+)", data)
    assert data.count("VALLEY_RETURN action=") == len(actions), actions
    other, home = actions[-2:]
    assert other[:2] == ("visited", "7") and home[:2] == ("visited", "8")
    assert other[2] != home[2] and other[3] != home[3] == terrain
    if route == "menu":
        assert re.findall(r"GENESIS_BOOK key=(\w+) handled=1", data) == re.findall(
            r"Genesis.BookRoute (Down|Enter)", expected)
        assert actions[0][:4] == ("saved", *home[1:4])
        assert actions[1] == ("visited", *actions[0][1:])
        assert actions[2:-2] == [("saved", *home[1:]), ("saved", *other[1:])]
    else:
        assert len(actions) == 2
    visits = data.split("VALLEY_GENESIS recipe=8")[1:]
    assert len(visits) == (2 if route == "menu" else 1)
    groups = ridge_stamps = None
    for visit in visits:
        if book in ("Wildwood","Corrie","Ridge"):
            proof=wildwood_receipt(visit,ridge=ridge,corrie=book=="Corrie", cover="-WildwoodFloorControl" not in data,
                                   vale="-WildwoodHerbControl" not in data, litter="WILDWOOD_LITTER building=" in visit)
            assert proof and (groups is None or proof==groups), proof
            if ridge:
                assert f"WILDS_FOREST digest={terrain} enabled=1 squirrels=5 families=1 " in visit
                stamps=tuple(re.findall(r"WILDWOOD_(REGROWTH|COPSE) proposed=(\d+) added=(\d+) ids=([a-f0-9]{16})",visit))
                assert len(stamps)==2 and all(int(a)>=int(b)>0 for _,a,b,_ in stamps)
                assert frozenset(row[0] for row in stamps)=={"REGROWTH","COPSE"}
                assert ridge_stamps is None or ridge_stamps==stamps
                ridge_stamps=stamps
                groups=proof
                continue
            if "WILDWOOD_DISPLAY generation=" in visit and "-WildwoodCompare" not in data:
                assert woodland_ready(visit.split("CsvExecCommand : Input.+key N",1)[0],corrie=book=="Corrie")
            if re.search(r"WILDWOOD_VALE forms=\d+ moss=",visit) and "-WildwoodCompare" not in data and "-WildwoodHerbControl" not in data:
                assert moss_ready(visit,corrie=book=="Corrie")
            groups=proof
            continue
        if upland:
            assert visit.count(f"UPLANDS digest={terrain} ") == 1
        elif passage is not None:
            assert visit.count(f"COVE_PASSAGE digest={terrain} ") == 1
        for receipt in (
            f"VALLEY_READY recipe=8 available=1 producer={54530104 if upland else 54530103} digest={terrain}",
            f"GENESIS_BASIN area_m2={basin}",
            f"GENESIS_REACH prepared=1 verify=1 mismatches=0 vertices={vertices} ",
            "VERDANT_SURFACES rock=MI_Gneiss soil=MI_" + ("Humus" if humus else "Fracture" if current else "Escarpment"),
            f"fields=1 sampled={sampled} ",
            f"VERDANT_PILOT_PROOF ids={ids} trunks={trunks}{proof}",
            f"VALLEY_PILOT proxies={proxies} herbs={herbs} ",
            f"ARBOR V02 selected={selected} ",
            f"ARBOR V02 READY control=0 total={forest} digest={terrain}",
            f"ARBOR V8 READY total={trees} groups={n_groups} skipped=0 digest={terrain}",
            f"WILDS_COVE digest={terrain} recipe=8 fitted={fitted} ",
            "VERDANT_ARRIVAL placed=1 fallback=0 ",
        ):
            assert visit.count(receipt) == 1, receipt
        if upland:
            assert canopy_ready(visit, book)
            assert "ARBOR forest crown slot=" not in visit
            assert visit.count("ARBOR V8 shoots=M_RedSpruceCove form=101") == 1
        elif current:
            flags = re.findall(r"-(Arbor\w+|ValleyFracture|Cove\w+Control)\b", data)
            if set(flags) == {"ArborParentControl"}:
                assert book in ("Birch", "Bluff") and control is None and not ordinary
            else:
                assert set(flags) == ({"ArborVariety"} if control is not None and not ordinary else set())
            assert re.findall(r"ARBOR forest crown slot=(\d+) .*?trial=M_RedSpruceCove shorter=0",visit)==["0","1","2"]
            assert visit.count("ARBOR V8 shoots=M_RedSpruceCove form=101")==1
            if control is None:
                assert visit.count(f"ARBOR V8 group=202 mesh=SM_SugarMapleCove_Vault count={vault} ")==1
            else:
                broadleaf_groups(visit, book, control)
        assert visit.index("VALLEY_PILOT proxies=") < visit.index("VERDANT_ARRIVAL")
        poses = re.findall(r"ARBOR V8 group=(.+?) build_ms=", visit)
        assert len(poses) == n_groups and (groups is None or poses == groups)
        groups = poses
    x, y = map(float, home[-2:])
    assert 4600 < x < 4900 and abs(y) > 200
    landed = visits[-1].split("VERDANT_ARRIVAL placed=1")[1]
    still, walking = landed.split("CsvExecCommand : Input.+key W")
    floor = r"FindFloor: BP_ThirdPersonCharacter.*?location X=([-\d.]+) Y=([-\d.]+)"
    points = re.findall(floor, still)
    assert len(points) > 50
    assert all(abs(float(a)-x) < 1 and abs(float(b)-y) < 1 for a, b in points[-50:])
    assert float(re.findall(floor, walking)[-1][0]) > x + 400
    return other, home, (groups, ridge_stamps) if ridge else groups


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--book", choices=BOOK)
    parser.add_argument("--cancel", action="store_true")
    parser.add_argument("--ordinary-variety", action="store_true", help="Require the varied canopies without a trial switch")
    parser.add_argument("--variety-control", type=Path, help="Original five-group menu log for a matched ArborVariety walk")
    parser.add_argument("--humus", action="store_true")
    parser.add_argument("--passage", type=int, choices=(31,109))
    parser.add_argument("--detail", action="store_true", help="Require the 112 defaults")
    parser.add_argument("--route", choices=ROUTES)
    parser.add_argument("files", nargs="*")
    args = parser.parse_args()
    if args.route:
        print(book_route(args.route, args.book, args.cancel) if args.book else ROUTES[args.route])
    else:
        assert len(args.files) in (2, 4), "MENU_LOG PROFILE [LOAD_LOG PRIOR_SHA256]"
        control = None
        if args.ordinary_variety:
            assert args.variety_control and args.book in ("Birch", "Bluff")
        if args.variety_control:
            assert args.book in ("Birch", "Bluff")
            control = audit(args.variety_control, "menu", True, book=args.book, cancel=args.cancel)[2]
        menu = audit(Path(args.files[0]), "menu", args.detail or bool(args.book), args.passage, args.humus, args.book, args.cancel, control, args.ordinary_variety)
        digest = snapshot(Path(args.files[1]))
        if len(args.files) == 4:
            assert digest == args.files[3]
            assert menu == audit(Path(args.files[2]), "load", args.detail or bool(args.book), args.passage, args.humus, args.book, control=control, ordinary=args.ordinary_variety, prior_terrain=menu[1][3])
        print("PASS", menu[1], digest)

