"""Run a single isolated Wildwood lighting arm through Core's Unreal lease."""
import argparse
import zlib
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools"))
import Package
import UnrealLease

ARMS = {
    "A": ["-NoRadianceForest"], "B": ["-RadianceShafts"], "C": ["-RadianceCloudShadow"],
    "D": ["-RadianceShafts", "-RadianceCloudShadow"],
    "E": ["-RadianceShafts", "-RadianceCloudShadow", "-RadianceGold", "-RadianceShoulder", "-RadianceAir"],
    "Default": [], "Off": ["-NoRadianceForest"],
}
ARMS["F"] = [*ARMS["E"], "-RadianceForest"]
STILLS = (792, 873, 940, 1027, 1090, 1132, 1195, 1240, 1288, 1340, 1388, 1440, 1490)


def route(realtime, light="day"):
    # Same Cove menu and normal keyboard bindings as RQ01. Leave the
    # default lighting intact unless testing the ordinary T shift or the
    # separate Golden Coast profile with its developer weather shortcuts.
    events = {f: "Genesis.BookRoute Down" for f in (205, 215, 252, 254, 256, 259, 262, 264, 265)}
    events.update({f: "Genesis.BookRoute Enter" for f in (250, 410, 528)})
    if light != "day":
        key = "T" if light == "evening" else "Two"
        events.update({581: "Input.+key " + key, 584: "Input.-key " + key})
    if realtime:
        events.update(enumerate(("t.MaxFPS", "r.VSync", "r.DynamicRes.OperationMode",
                                 "r.ScreenPercentage", "r.SecondaryScreenPercentage.GameViewport"), 1450))
    else:
        events.update({f: "Shot" for f in STILLS})
        events.update({951: "Input.+key W", 1002: "Input.+key V", 1003: "Input.-key V",
                       1218: "Input.-key W", 1312: "Genesis.BookRoute ForestLight",
                       1400: "Genesis.BookRoute Across"})
    return ",".join(f"{k}:{v}" for k, v in sorted(events.items()))


# Preselected walking and stopped samples. Render frame trails the command by one.
CANOPY = (1075, 1091, 1107, 1133, 1165, 1196, 1241, 1289, 1341, 1389)


TRIAL_FLAGS = {1: "-LivingCanopy", 2: "-MantleCanopy", 3: "-SugarLiftCanopy", 4: "-PalmateCanopy",
               5: "-ShoulderCanopy", 6: "-ShoulderCanopy -SugarLiftCanopy"}


def canopy_args(view, hidden, living):
    if view not in ("up", "forward"):
        raise ValueError("A hidden stand or candidate requires an explicit canopy view")
    args = ["-CanopyDepth", "-O11CanopyAudit", "-RadianceCrystal", "-NoCanopyAir",
            "-CanopyDepthFrames=" + "+".join(map(str, CANOPY))]
    if view == "forward":
        args.append("-CanopySight")
    if hidden:
        args.append("-CanopyHidden")
    if living:
        args.extend(TRIAL_FLAGS[living].split())
    return args


def check_canopy(data, hidden, living, view):
    proofs = ("WOODLAND_SEATS total=8922 missing=0", "WILDWOOD_LITTER bound=1",
              "WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890",
              "trees=8922 bodies=8594 outside=8598 groups=13 ids=2f28620e5b94821d")
    if any(p not in data for p in proofs) or "RAD_CANOPY_DROP" in data:
        raise RuntimeError("Incomplete registered stand or missing depth")
    for f in CANOPY:
        station = "Walk" if f < 1219 else "Gold"
        state = f"RAD_CANOPY_STATE f={f} station={station} visible={int(not hidden)} groups=22 rows=8922"
        pitch = re.findall(rf"RAD_CANOPY f={f} .*?aim=([^,]+),", data)
        if len(pitch) != 1 or not (abs(float(pitch[0])-90) < .01 if view=="up" else abs(float(pitch[0])) < 16):
            raise RuntimeError(f"Incorrect rendered pitch at {f} for {view}")
        if data.count(state) != 1 or data.count(f"RAD_CANOPY f={f} ") != 1:
            raise RuntimeError(f"Expected one camera and depth at {f}")
    check_meshes(data, living)



MAPLES = {11202: (955, "a419bd53", "Palmate_Vault"), 11203: (305, "9c48ed98", "Scaffold_Reach"),
          808: (99, "24ce1a2b", "Folia_Vault"), 809: (100, "c16f7d6e", "Folia_Bower"),
          810: (98, "b7189654", "Folia_HighFork"), 812: (29, "a2218f05", "Folia_Reach"),
          813: (38, "fb8eb11c", "Folia_Fan")}


def original_phases(key):
    import struct
    # Coast::Scramble followed by the UE 5.9 cluster builder in logical order.
    x = 204 ^ key
    x = ((x ^ (x >> 16)) * 0x7feb352d) & 0xffffffff
    x = ((x ^ (x >> 15)) * 0x846ca68b) & 0xffffffff
    seed = state = ((x ^ (x >> 16)) & 0x7ffffffe) + 1
    stream = bytearray()
    for _ in range(MAPLES[key][0]):
        state = (state * 196314165 + 907633515) & 0xffffffff
        stream.extend(struct.pack("<f", (state >> 9) / (1 << 23)))
    return seed, stream


def maple_rows(data, ordinal):
    flag = bool(re.search(r"(?i)(?<!\S)-OrdinalMaple(?=\s|$)", data))
    rows = re.findall(r"O11_CANOPY [^\r\n]+", data)
    parent = "M_OrdinalMaple" if ordinal else "M_SunleafMaple"
    if (flag != ordinal or len(rows) != 22 or data.count("WOODLAND_ORDINAL ") != 7*int(ordinal)
            or sum("parent=M_OrdinalMaple " in line for line in rows) != 7*int(ordinal)):
        raise RuntimeError("Wrong ordinal phase arm or group count")
    for key,(n,pose,mesh) in MAPLES.items():
        seed,stream = original_phases(key)
        receipt = f"WOODLAND_ORDINAL key={key} seed={seed} n={n} crc={zlib.crc32(stream):08x}"
        code = 203 if key in (812,813,11203) else 202
        prefix = (f"O11_CANOPY seed=204 version=2 key={key} code={code} mesh=SM_{mesh} "
                  f"parent={parent} n={n} read={n} pose={pose} same=1 shadow=1 collision=0 wpo=1 ")
        if (sum(row.startswith(prefix) for row in rows) != 1 or
                len(re.findall(re.escape(receipt)+r"(?=\r?$)",data,re.M)) != int(ordinal)):
            raise RuntimeError(f"Different original group or phase stream {key}")
    return sorted(row.replace("parent=M_OrdinalMaple ", "parent=M_SunleafMaple ") for row in rows)


def packed_phases(data, ordinal):
    """Require the GPU payload selected by the material on all seven original streams."""
    maple_rows(data, ordinal)
    done = f"WOODLAND_PHASE_DONE custom={int(ordinal)} groups=7"
    if ("WOODLAND_PHASE_INVALID" in data or data.count("WOODLAND_PHASE_DONE ") != 1 or
            data.count("WOODLAND_PHASE_GPU ") != len(MAPLES) or
            not re.search(re.escape(done)+r"\r?$", data, re.M)):
        raise RuntimeError("Incomplete packed maple phase measurement")
    for key, (n, _, _) in MAPLES.items():
        seed, stream = original_phases(key)
        prefix = (f"WOODLAND_PHASE_GPU key={key} custom={int(ordinal)} n={n} seed={seed} "
                  f"crc={zlib.crc32(stream):08x} changed=0 ")
        found = re.findall(re.escape(prefix)+r"pivot_cm=(\d+\.\d+) axis=(\d+\.\d+)\r?$",data,re.M)
        if len(found)!=1 or float(found[0][0])>.2 or float(found[0][1])>.002 or data.index(prefix)>data.index(done):
            raise RuntimeError(f"Packed maple mismatch for {key}")


def check_meshes(data, living, ordinal=False):
    if ordinal:
        if living != 4:
            raise RuntimeError("Ordinal check requires Palmate")
        maple_rows(data, True)
    elif "WOODLAND_ORDINAL " in data or "parent=M_OrdinalMaple " in data:
        raise RuntimeError("Unexpected ordinal material")
    if living in (5, 6):
        models = re.findall(r"O11_CANOPY [^\n]*?key=11203 [^\n]+", data)
        if (data.count("WOODLAND_SHOULDER active=1 snapshot=7a44f0a524e30890 lists=1") != 1 or
                data.count("WILDWOOD_HILLSIDE mesh=SM_Shoulder_Reach count=305") != 1 or
                len(models) != 1 or not models[0].rstrip().endswith(
                    "key=11203 code=203 mesh=SM_Shoulder_Reach parent=M_SunleafMaple n=305 read=305 "
                    "pose=9c48ed98 same=1 shadow=1 collision=0 wpo=1 stop=14500 fade=28000,35000 "
                    "scale=0.720000 bounds=1.080000 extent=343.5388,329.7436,528.5632 "
                    "lo=35.0000,35.0000,8.0000 hi=35.0000,35.0000,8.0000 nanite=0 tiers=4 "
                    "geometry=26992,25959,1,1.00000000|8525,6525,1,0.41999999|"
                    "3585,2277,1,0.14500000|538,464,1,0.05500000")):
            raise RuntimeError("Changed Reach tier, pose or registration")
        if living == 5 and data.count("key=11202 code=202 mesh=SM_Bankwood_Vault parent=M_SunleafMaple "
                                      "n=955 read=955 pose=a419bd53 same=1 ") != 1:
            raise RuntimeError("Shoulder-only comparison lost the original hillside Vault")
    elif "WOODLAND_SHOULDER active=1" in data or "WILDWOOD_HILLSIDE mesh=SM_Shoulder_Reach " in data:
        raise RuntimeError("Unexpected Shoulder substitution")
    if living in (3, 4, 6):
        tag, model = ("SUGAR", "SugarLift") if living != 4 else ("PALMATE", "Palmate")
        parent = "M_OrdinalMaple" if ordinal else "M_SunleafMaple"
        expected = (f"key=11202 code=202 mesh=SM_{model}_Vault parent={parent} "
                    "n=955 read=955 pose=a419bd53 same=1 ")
        rows = re.findall(r"O11_CANOPY [^\n]*?key=11202 [^\n]+", data)
        if (data.count(f"WOODLAND_{tag} active=1 snapshot=7a44f0a524e30890 lists=1") != 1 or
                len(re.findall(r"WOODLAND_(?:SUGAR|PALMATE) active=", data)) != 1 or
                data.count(f"WILDWOOD_HILLSIDE mesh=SM_{model}_Vault count=955") != 1 or
                len(rows) != 1 or expected not in rows[0]):
            raise RuntimeError("Slope maple registration incomplete")
        if " extent=295.8058,288.7279,620.2116 " not in rows[0]:
            raise RuntimeError("Slope maple extended bounds changed")
        if living == 4 and not rows[0].rstrip().endswith(
                "nanite=0 tiers=4 geometry=27564,26413,1,1.00000000|10427,8017,1,0.41999999|"
                "4202,2627,1,0.14500000|599,518,1,0.05500000"):
            raise RuntimeError("Palmate render tiers differ from the reviewed budgets")
    if living == 2 and data.count("WOODLAND_MANTLE active=1 snapshot=7a44f0a524e30890 lists=6") != 1:
        raise RuntimeError("Mantle display registration incomplete")
    for i, name in enumerate(("Pennon", "Drape", "Saddle")):
        mesh = "SM_" + {1: "Living", 2: "Mantle"}.get(int(living), "Canopy") + "_" + name
        if f"WILDWOOD_CROWNS slot={i} mesh={mesh} " not in data or f"WILDWOOD_HILLSIDE mesh={mesh} " not in data:
            raise RuntimeError(f"Missing installed crown {mesh}")


def sampled_views(data, sun_pair=False):
    # The engine prefix rolls over at 1000. Recover the actual frame at
    # each requested view from the route start, never from a nominal delay.
    matches = re.findall(r"\[ *(\d+)\]LogTemp: Display: DEEP_VIEW stop=(\d) view=(\d+) "
                         r"xyz_cm=([^ ]+) direction=([^ ]+)", data)
    bearings = (1,5,6) if sun_pair else (1,)
    result = []
    prev = 1090
    for stamp,stop,bearing,xyz,angles in matches:
        prev += (int(stamp)-prev) % 1000
        if int(bearing) in bearings:
            result.append((prev,stop,int(bearing),xyz,angles))
    expected = [(str(n),b) for n in range(5) for b in bearings]
    actual = [(r[1],r[2]) for r in result]
    if (sorted(actual)!=expected or any(r[2]!=bearings[i%len(bearings)] for i,r in enumerate(result))
            or prev>4000 or any(b[0]-a[0]<8 for a,b in zip(result,result[1:]))):
        raise ValueError("Missing or overlapping crossing views")
    return result


def level_views(data):
    result=[]
    prev=1090
    for stamp,n,eye,aim in re.findall(
            r"\[ *(\d+)\]LogTemp: Display: V15_VIEW stop=(\d) xyz_cm=([^ ]+) direction=([^ ]+) ",data):
        step=(int(stamp)-prev)%1000
        if step<8:
            raise ValueError("Overlapping level views")
        prev+=step
        result.append((prev,n,eye,aim))
    if sorted(r[1] for r in result)!=list("01234") or prev>4000:
        raise ValueError("Missing level view")
    return result


def upward_stops(data, sun_pair=False):
    return [r[0] for r in sampled_views(data,sun_pair)]


def check_upward(data, frames, hidden, living, sun_pair=False):
    if "RAD_CANOPY_DROP" in data or "WOODLAND_SEATS total=8922 missing=0" not in data:
        raise ValueError("Incomplete crossing")
    stops = [(n,xyz,aim) for _,n,_,xyz,aim in sampled_views(data,sun_pair)]
    for f,(stop,xyz,angles) in zip(frames,stops,strict=True):
        [(eye,aim)] = re.findall(rf"RAD_CANOPY f={f} .*?sight=1 candidate={int(living)} .*?eye=([^ ]+) aim=([^ ]+)", data)
        if len(re.findall(rf"RAD_CANOPY_STATE f={f} station=\w+ visible={int(not hidden)} groups=22 rows=8922",data))!=1:
            raise ValueError("Missing tree registration")
        for x,y in zip((eye+","+aim).split(","),(xyz+","+angles+",0").split(","),strict=True):
            if not abs(float(x)-float(y)) < .006:
                raise ValueError(f"Incorrect rendered view at stop {stop} frame {f}")


def check_regions(data,reverse,floor=None):
    if (data.count("CANOPY_REGIONS enabled=1 snapshot=7a44f0a524e30890 total=8922")!=1 or
            re.findall(r"CANOPY_STOP digest=845b1ddb snapshot=7a44f0a524e30890 survey=\d reverse="
                       +str(int(reverse))+r" stop=(\d) ",data)!=list("43210" if reverse else "01234")):
        raise ValueError("Missing or changed stand census")
    if floor:
        [(apply,tried,read,changed)]=re.findall(
            r"LL_CANOPY_FLOOR apply=(\d) tried=(\d+) read=(\d+) invalid=0 candidate=(\d+) ",data)
        if (int(apply)!=int(floor=="local") or not int(tried)==int(read)>=int(changed)>0 or
                data.count("V15_VALE digest=845b1ddb parents=7a44f0a524e30890 ")!=5):
            raise ValueError("Missing rooted floor evidence")


def check_crossing(data, crossing, reverse, third, living, sun_pair=False, ordinal=False):
    code = ("A","B","C","D","Check","West","Bend").index(crossing)
    edges = (8, 4, 8, 9, 10, 6, 4)[code]
    start = (0, 11, 19, 47, 94, 0, 0)[code]
    probes = edges*16 + 1
    recorded = lambda pattern: list(map(int, re.findall(pattern, data)))
    order = list(range(5))
    targets = list(range(1, edges+1))
    if reverse:
        order.reverse()
        targets = list(range(edges-1, -1, -1))
    marker = (f"LL_CROSS arm={code+1} digest=845b1ddb first={start} last={start+edges} "
              f"reverse={int(reverse)} treatment={int(living)}")
    if (data.count(marker) != 1 or data.count(f"V15_READY probes={probes} ") != 1 or
            recorded(r"V15_EDGE to=(\d+) ") != targets or
            recorded(r"V15_STOP .*? stop=(\d+) ") != order or recorded(r"V15_VIEW stop=(\d+) ") != order or
            re.findall(r"DEEP_VIEW stop=(\d+) view=(\d+)", data) !=
            ([] if third else [(str(i), str(j)) for i in order for j in range(1, 7 if sun_pair else 5)]) or
            len(re.findall(rf"V15_END digest=845b1ddb .*?reverse={int(reverse)} result=complete "
                           rf"probe={probes} target={targets[-1]} visits=5 ", data)) != 1):
        raise RuntimeError("Crossing incomplete. Inspect V15_SUPPORT, V15_BLOCK and V15_END")
    if "WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 " not in data:
        raise RuntimeError("Wrong adult population")
    check_meshes(data, living, ordinal)


def run(key, arm, realtime, ev=None, light="day", crystal=None, canopy=None, hidden=False, living=False,
        crossing=None, reverse=False, third=False, depth_stops=None, canopy_wind=False, sun_pair=False,
        floor=None, regions=False, no_drift=False, groves=None, reel=False, pace=False, ordinal=False, clearance=False, phase_gpu=False, growth=False, clear_day=False):
    if clear_day and (arm != "Default" or light != "day" or ev is not None or realtime):
        raise ValueError("Use the fixed default daylight profile for the SDR comparison")
    if growth and not clearance:
        raise ValueError("Use --growth with --clearance for the registered Palmate survey")
    if phase_gpu and (living != 4 or not crossing or not canopy_wind or not depth_stops or not regions
                      or any((clearance, hidden, third, groves, sun_pair, pace, reel, floor))):
        raise ValueError("Use --phase-gpu on a separate visible Palmate crossing with wind and depth")
    if clearance and (living != 4 or not crossing or not canopy_wind or not depth_stops or not regions
                      or any((ordinal, hidden, third, groves, sun_pair, pace, reel, floor))):
        raise ValueError("Use --clearance alone with visible --palmate --regions and first-person crossing wind and depth")
    if ordinal and not (living == 4 and crossing and canopy_wind and depth_stops and regions and not third):
        raise ValueError("Use --ordinal-maple with --palmate --regions and first-person crossing wind and depth")
    if pace and (crossing!="A" or living or depth_stops or canopy_wind or third or hidden or sun_pair or
                 floor or no_drift or groves or reel or reverse):
        raise ValueError("Use ordinary first-person Pines for the capture-free timing walk")
    if reel and (crossing!="A" or not depth_stops or not canopy_wind or hidden or reverse or
                 third or sun_pair or groves or floor or no_drift):
        raise ValueError("Motion uses the visible outward Pines walk with active weather and depth")
    if groves and (not crossing or groves not in ("control","slope") or
                   floor or living or sun_pair or hidden or (depth_stops and not canopy_wind)):
        raise ValueError("Groves require a separate ordinary crossing with original trees and floor")
    if no_drift and not (crossing and depth_stops and canopy_wind):
        raise ValueError("Isolate airborne debris only on wind-checked depth crossings")
    if (floor or regions) and not crossing:
        raise ValueError("Stand controls need a crossing")
    if floor and (floor not in ("control","local") or living or depth_stops or sun_pair):
        raise ValueError("Isolate plants on unchanged visible stock crowns")
    if sun_pair and (not crossing or third):
        raise ValueError("Sun pair requires a first-person crossing")
    if living in (2,3,4,5,6) and not canopy_wind:
        raise ValueError("New crown trials require registered wind and depth")
    if canopy_wind and not (canopy or depth_stops):
        raise ValueError("Crown wind readings require scheduled depth samples")
    if not re.fullmatch(r"ForestLight[0-9]+[A-Za-z0-9]+", key):
        raise ValueError(key)
    log = Package.LOG / (key + ".log")
    folder = Package.ROOT / "Tests" / ("BookRoute-" + key)
    if log.exists() or folder.exists():
        raise FileExistsError(key)
    cmd = [Package.UE / "Engine/Binaries/Win64/UnrealEditor.exe",
           Path("UnwrittenLands.uproject").resolve(), "/Game/UnwrittenLands/Worlds/Maps/L_Windward",
           "-game", "-unattended", "-RenderOffscreen", "-NoSplash", "-NoSound", "-FreeGaze",
           "-FieldCamera", "-WaymarkTest", "-BookRoute", "-CoveMenuReview", "-VerdantRoam",
           "-LivingWilds", "-NoLiveCoding", "-NoP4", "-NoRestoreOpenAssets", "-NoAutoRecompile",
           "-Windowed", "-ForceRes", "-ResX=1600", "-ResY=900", "-NoIni", "-SaveToUserDir",
           "-UserDir=" + folder.as_posix(), "-abslog=" + log.as_posix(), *ARMS[arm]]
    if clear_day:
        cmd.append("-ClearDayShoulder")
    if light == "golden":
        cmd.append("-FaceControls")
    if realtime:
        cmd.extend(["-csvGpuStats", "-csvCategories=GPUMem", "-ExitAfterCsvProfiling"])
    else:
        cmd.extend(["-Deterministic", "-fps=24", "-seconds=66", "-RadianceReview",
                    "-RadianceClarity", "-RadianceField", "-ZephyrAudit", "-ZephyrSight", "-RadianceLightStart=1320",
                    "-RadianceLightCount=48"])
    cmd.extend([f"-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES={2100 if realtime else 1536}",
                "-csvExecCmds=" + route(realtime, light)])
    count = len(STILLS)
    if crystal:
        if realtime or ev is not None or light != "day" or arm != "Default":
            raise ValueError("Use the ordinary daylight profile for Crystal comparisons")
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools/Radiance"))
        import CrystalWalk
        commands = [v for v in route(False).split(",") if int(v.split(":")[0]) <= 528]
        suffix = CrystalWalk.events(60)
        count = suffix.count(":Shot")
        cmd = [v for v in cmd if not str(v).startswith(("-ExecCmds=", "-csvExecCmds=", "-fps=", "-seconds=", "-RadianceLight"))]
        import CrystalModes
        settings = CrystalModes.settings(crystal)
        cmd.extend(["-RadianceCrystal", "-O11MotionSplit", "-fps=60", "-seconds=31",
                    "-RadianceCapeVelocity", "-RadianceCapeMaterial=/Game/UnwrittenLands/Radiance/M_CapeMotion.M_CapeMotion",
                    "-ExecCmds=" + ",".join(settings), "-csvExecCmds=" + ",".join(commands + [suffix])])
    if crossing:
        if realtime or crystal or light != "day" or arm != "Default" or (hidden and not depth_stops) or canopy or ev is not None:
            raise ValueError("Crossing uses normal gameplay lighting and unmodified camera")
        commands = [v for v in route(False).split(",") if int(v.split(":")[0]) <= 528]
        cmd = [v for v in cmd if not str(v).startswith(("-ExecCmds=", "-csvExecCmds=", "-seconds=", "-RadianceLight"))]
        duration = 182
        if depth_stops:
            # Keep the regular walk camera. At each preselected stop its first
            # panorama view is up at 88 degrees. Validate the submitted pose.
            if third or not re.fullmatch(r"ForestLight[0-9]+[A-Za-z0-9]+", depth_stops):
                raise ValueError("Use a completed first-person crossing as the rehearsal")
            rehearsal = (Package.LOG / (depth_stops + ".log")).read_text(errors="replace")
            check_crossing(rehearsal, crossing, reverse, False, False, sun_pair)
            if "LogExit: Exiting" not in rehearsal or "RAD_STOP pending=0" not in rehearsal:
                raise ValueError("Unfinished rehearsal")
            if groves:
                if "-LivingCanopyGrovesControl" not in rehearsal or "GROVE_STAND active=0 " not in rehearsal:
                    raise ValueError("Use a completed grove control walk")
                frames = [r[0] for r in level_views(rehearsal)]
            else:
                frames = upward_stops(rehearsal, sun_pair)
            if reel:
                if frames != [1133,1305,1463,1623,1784]:
                    raise ValueError("Pines timing changed")
                # The regular upward still follows the first clip. Request additional
                # frames during the dwell and the subsequent real walking segment.
                frames = [f+24 for f in frames]
                cmd.append("-CanopyReel")
                commands.extend(f"{f}:Shot" for f in (*range(1132,1156), *range(1203,1227)))
            cmd.extend(("-CanopyDepth", "-CanopySight", "-CanopyDepthFrames=" + "+".join(map(str,frames))))
            if hidden:
                cmd.append("-CanopyHidden")
            duration = (max(frames)+240)//24+1
        count = 5 if third else 35 if sun_pair else 73 if reel else 25
        if pace:
            duration=86
            count=0
            cmd.extend(("-CanopyPace", "-csvGpuStats", "-csvCategories=GPUMem"))
            if pace=="original":
                cmd.append("-OriginalVault")
        if sun_pair:
            cmd.append("-CanopyWalkLight")
        if floor or regions or groves:
            cmd.append("-LivingCanopyRegions")
        if groves:
            cmd.append("-LivingCanopyGroves")
            if groves=="control":
                cmd.append("-LivingCanopyGrovesControl")
        if no_drift:
            cmd.append("-ZephyrOff")
        if floor:
            cmd.extend(("-LivingCanopyFloor", "-WoodlandFloorWitness"))
            if floor=="control":
                cmd.append("-LivingCanopyFloorControl")
        if not third:
            commands.extend(("1002:Input.+key V", "1003:Input.-key V"))
            cmd.append("-DeepwoodWalk")
        commands.append("1090:Genesis.BookRoute V15Canopy" + crossing + ("Reverse" if reverse else ""))
        cmd.extend(["-WoodlandSample", "-WoodlandWalkShots", "-LivingCanopyWalk", "-O11CanopyAudit",
                    "-NoCanopyAir", f"-seconds={duration}", "-RadianceCrystal",
                    "-ExecCmds=DisableAllScreenMessages,r.DynamicRes.OperationMode 0,"
                    "r.SecondaryScreenPercentage.GameViewport 100,r.ScreenPercentage "
                    f"100,CsvProfile FRAMES={24*(duration-2)}",
                    "-csvExecCmds=" + ",".join(commands)])
        if living:
            cmd.extend(TRIAL_FLAGS[living].split())
        if ordinal:
            cmd.append('-OrdinalMaple')
        if clearance:
            cmd.append('-LivingCanopyClearance')
            if growth:
                cmd.append('-MapleGrowth')
        if phase_gpu:
            cmd.append('-MaplePhaseGPU')
    elif third or reverse or depth_stops:
        raise ValueError("Select a crossing")
    elif canopy or hidden or living:
        if realtime or crystal or light != "day" or arm != "Default":
            raise ValueError("Canopy comparisons require the fixed ordinary daylight walk")
        cmd = [v for v in cmd if not str(v).startswith("-ExecCmds=")]
        cmd.extend(canopy_args(canopy, hidden, living))
        cmd.append("-ExecCmds=DisableAllScreenMessages,r.DynamicRes.OperationMode 0,"
                   "r.SecondaryScreenPercentage.GameViewport 100,r.ScreenPercentage 100,CsvProfile FRAMES=1536")
    if ev is not None:
        if realtime or not -10 <= ev <= 16:
            raise ValueError(ev)
        cmd.extend(["-RadianceCloudEdit", f"-RadianceCloudEV={ev}"])
    if canopy_wind:
        if "-CanopyDepth" not in cmd:
            raise ValueError("Missing registered depth frames")
        cmd.append("-CanopyWind")
    code = UnrealLease.run("core", key, 8 << 30, 6 << 30, list(map(str, cmd)))
    if code:
        raise SystemExit(code)
    data = log.read_text(errors="replace")
    if ("LogExit: Exiting" not in data or "UPLANDS digest=845b1ddb " not in data or
            re.search(r"Ensure condition failed|Fatal error|: Error:", data)):
        raise RuntimeError("Check runtime, world and exit in " + str(log))
    if clear_day and "CANOPY_SDR day=1.0000 in=0.6000 expected=0.6000 applied=1 out=0.6000 threshold=0.1500 strength=0.7500" not in data:
        raise RuntimeError("No matched daylight shoulder on an SDR walking view")
    if ("GENESIS_FACE selected=1 " in data) != (light == "golden"):
        raise RuntimeError("Wrong weather profile")
    if not realtime:
        shots = list((folder / "Saved/Screenshots").rglob("ScreenShot*.png"))
        if len(shots) != count or "RAD_FIELD" not in data or "RAD_VIEW" not in data:
            raise RuntimeError("Missing evidence for " + key)
        for tag in ("RAD_SUN", "RAD_FIELD", "RAD_FOG", "RAD_CLOUD", "RAD_VIEW"):
            print(re.findall(tag + r" .*", data)[-1])
    if crossing:
        if no_drift and data.count("ZEPHYR_CONTROL budget=0 disabled=1 ")!=1:
            raise RuntimeError("Unconfirmed airborne debris control")
        check_crossing(data, crossing, reverse, third, living, sun_pair, ordinal)
        if phase_gpu:
            packed_phases(data, ordinal)
        if clearance:
            if "-LivingCanopyClearance" not in data:
                raise RuntimeError("Missing plant measurement command")
            sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"Verdant"/"Biosphere"))
            from BranchFloor import registered
            gaps=registered(data)
            if growth:
                from BranchFloor import selected
                layout=selected(data, gaps)
                print("Growth survey, provisional only",len(layout))
        if pace:
            mesh="SM_Palmate_Vault" if pace=="field" else "SM_Bankwood_Vault"
            if (data.count(f"key=11202 code=202 mesh={mesh} parent=M_SunleafMaple n=955 read=955 pose=a419bd53 same=1 ")!=1
                    or "RAD_SITE f=" in data or "RAD_CANOPY f=" in data or "Tracing Screenshot" in data or "WOODLAND_SEATS total=8922 missing=0" not in data):
                raise RuntimeError("Uncontrolled hillside timing walk")
        if floor or regions or groves:
            check_regions(data,reverse,floor)
        if groves:
            sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Landscape"))
            from CanopyGroves import read
            print("Groves",read(log,groves=="slope")["stand"])
        if depth_stops:
            if groves:
                if frames != [r[0] for r in level_views(data)]:
                    raise RuntimeError("Changed level view timing")
            else:
                if frames != upward_stops(data,sun_pair):
                    raise RuntimeError("Changed stop timing")
                check_upward(data, frames, hidden, living,sun_pair)
    if canopy:
        check_canopy(data, hidden, living, canopy)
    print("Closed", key)


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("key")
    p.add_argument("--crystal", choices=("native", "auto", "tsr", "fog", "off", "fxaa", "taa", "75", "85", "150"))
    p.add_argument("arm", choices=ARMS)
    p.add_argument("--realtime", action="store_true")
    p.add_argument("--ev", type=float)
    p.add_argument("--light", choices=("day", "evening", "golden"), default="day")
    p.add_argument("--canopy", choices=("up", "forward"))
    p.add_argument("--canopy-wind", action="store_true", help="Read registered adult wind at each depth sample")
    p.add_argument("--hidden", action="store_true")
    forms = p.add_mutually_exclusive_group()
    forms.add_argument("--living", action="store_true")
    forms.add_argument("--shoulder", action="store_const", const=5, dest="living")
    forms.add_argument("--shoulder-sugar", action="store_const", const=6, dest="living")
    p.add_argument("--phase-gpu", action="store_true", help="Read the original or custom maple phase from GPU Scene, exclude from timing")
    p.add_argument("--clear-day", action="store_true", help="Match the Windows 177 daylight input without a second scale reduction")
    p.add_argument("--growth", action="store_true", help="Compare provisional branch directions against the registered Palmate stand")
    p.add_argument("--clearance", action="store_true", help="Measure lower registered plant envelopes, exclude from timing")
    p.add_argument("--ordinal-maple", action="store_true", help="Verify original variation through custom data slot zero")
    forms.add_argument("--palmate", action="store_const", const=4, dest="living")
    forms.add_argument("--sugar", action="store_const", const=3, dest="living")
    forms.add_argument("--mantle", action="store_const", const=2, dest="living")
    p.add_argument("--no-drift", action="store_true", help="Diagnostic crossing with the Zephyr particle budget disabled on all four passes")
    p.add_argument("--pace",choices=("original","field"),help="Full first-person walk with no screenshots or depth reads")
    p.add_argument("--reel",action="store_true",help="Two 24 Hz Pines clips with ordinary airborne motion")
    p.add_argument("--regions", action="store_true", help="Classify stops using the registered tree population")
    p.add_argument("--groves", choices=("control","slope"), help="Inspect additional sheltered saplings on the unchanged inland stand")
    p.add_argument("--floor", choices=("control","local"), help="Compare existing plant heights at fixed anchors")
    p.add_argument("--sun-pair", action="store_true", help="Add views toward and away from the direct sun")
    p.add_argument("--crossing", choices=("A","B","C","D","Check","West","Bend"))
    p.add_argument("--reverse", action="store_true")
    p.add_argument("--third", action="store_true")
    p.add_argument("--depth-stops", metavar="REHEARSAL", help="Measure the five upward views and any requested sunlight pairs")
    args = p.parse_args()
    run(args.key, args.arm, args.realtime, args.ev, args.light, args.crystal, args.canopy, args.hidden, args.living,
        args.crossing, args.reverse, args.third, args.depth_stops, args.canopy_wind, args.sun_pair, args.floor, args.regions, args.no_drift, args.groves, args.reel, args.pace, args.ordinal_maple, args.clearance, args.phase_gpu, args.growth, args.clear_day)
