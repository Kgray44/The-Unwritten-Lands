"""Review native game receipts for the optional furnished Windward trial."""
import math
import re
import sys
from pathlib import Path

from Verify import verify, require, frames, read
from CheckMarks import verify_slots


def chair_fit(log):
    """Read centimetres relative to the raised surface, without assuming a stationary mesh."""
    xyz = r"X=(-?\d+(?:\.\d+)?) Y=(-?\d+(?:\.\d+)?) Z=(-?\d+(?:\.\d+)?)"
    row = re.compile(r"HOME_FIT step=(\d+) (?:capsule_cm=|bone=(\w+) position_cm=)" + xyz)
    bones = {"capsule", "pelvis", "neck_01", "upperarm_l", "upperarm_r"}
    poses = {}
    previous = 0
    for line in log.splitlines():
        if "HOME_FIT " not in line:
            continue
        match = row.fullmatch(line[line.index("HOME_FIT "):].rstrip())
        require(match, "malformed chair readback")
        step, name = int(match[1]), (match[2] or "capsule").lower()
        require(step in (40, 41, 44) and step >= previous, "unexpected chair phase")
        sample = poses.setdefault(step, {})
        require(name in bones and name not in sample, "unknown or repeated chair joint")
        point = tuple(float(value) for value in match.groups()[2:])
        require(all(map(math.isfinite, point)), "nonfinite joint offset")
        sample[name] = point
        previous = step
    require(set(poses) == {40, 41, 44} and all(set(p) == bones for p in poses.values()),
            "incomplete stand, sit or rise measurements")
    before, seated, after = (poses[step] for step in (40, 41, 44))
    x, y, z = seated["pelvis"]
    require(math.hypot(x, y) <= 6.001 and abs(z - 14.5) <= 5.001, "pelvis outside chair tolerance")
    poses_logged = re.findall("HOME_POSE pelvis_cm=" + xyz, log)
    require(len(poses_logged) == 1 and math.dist(tuple(map(float, poses_logged[0])), seated["pelvis"]) < .01,
            "seat socket and accepted pose disagree")
    require(math.dist(before["pelvis"], after["pelvis"]) <= 10.002, "pelvis did not return")
    return poses


def report_fit(poses):
    print("Seat-local XYZ in cm. Origin is the surface, +X is seated forward.")
    print("Joint                    Standing                 Seated                   Risen")
    for joint in ("capsule", "pelvis", "neck_01", "upperarm_l", "upperarm_r"):
        columns = [" ".join(f"{n:7.2f}" for n in poses[step][joint]) for step in (40, 41, 44)]
        print(f"{joint:12s}", "  ".join(columns))
    start, end = poses[40]["capsule"], poses[41]["capsule"]
    print(f"Capsule displacement on sitting {math.dist(start, end):.3f} cm")


def gaze(log):
    ground = re.search(r"HOME_GAZE ground_weight=([\d.]+) amount=([\d.]+)", log)
    require(ground and all(.99 <= float(x) <= 1.01 for x in ground.groups()), "ground rest")
    base = re.search(r"HOME_GAZE standing eye_cm=(-?[\d.]+)", log)
    stood = re.search(r"HOME_GAZE stood eye_cm=(-?[\d.]+)", log)
    seat = re.search(r"HOME_GAZE seat_weight=([\d.]+) amount=([\d.]+) eye_cm=(-?[\d.]+) drop_cm=(-?[\d.]+)", log)
    require(base and seat and stood, "missing eye readback")
    weight, amount, eye, drop = map(float, seat.groups())
    require(.99 <= weight <= 1.01 and abs(amount - 30/76) <= .08, "chair posture")
    require(abs(float(base[1])-float(stood[1])) <= 3, "eye did not return")
    require(abs(drop - 30) <= 3 and abs(float(base[1])-eye-drop) < .01, "chair eye drop")
    observed = [tuple(map(float, row)) for row in re.findall(
        r"HOME_LOOK step=(\d+) alt=(\d) pose=(\d) weight=([\d.]+) yaw=(-?[\d.]+) body=([\d.]+) control=([\d.]+) remaining=([\d.]+)", log)]
    require([row[0] for row in observed] == sorted(row[0] for row in observed) and
            {row[0] for row in observed} == {70, 71, 72}, "incomplete per-frame readback")
    require(all(alt == (step != 72) and pose and weight >= .99 and max(body, control) <= .1 and
                abs(yaw) <= 82.1 and (step != 71 or abs(yaw) >= 40) and remaining >= 1.2
                for step, alt, pose, weight, yaw, body, control, remaining in observed), "posture or key dropped")
    require(all(first[-1] > second[-1] for first, second in zip(observed, observed[1:])), "invalid hold clock")
    turns = re.findall(r"HOME_GAZE step=(\d+) orbit=([\d.]+) body=([\d.]+) control=([\d.]+)", log)
    require(len(turns) >= 3 and [row[0] for row in turns] == ["70"]*(len(turns)-2)+["71", "72"], "orbit lifecycle")
    require(all(0 <= float(a) <= 82.1 and max(float(b), float(c)) <= .1 for _, a, b, c in turns), "orbit escaped")
    require(min(float(row[1]) for row in turns[-3:-1]) >= 40 and float(turns[-1][1]) <= .1, "orbit hold or return")
    cancel = [tuple(map(float, row)) for row in re.findall(
        r"HOME_CANCEL step=(\d+) time=([\d.]+) eye_cm=(-?[\d.]+) amount=([\d.]+) weight=([\d.]+)", log)]
    require(len(cancel) >= 3 and [r[0] for r in cancel] == [75]+[76]*(len(cancel)-2)+[77], "movement readback")
    require(cancel[0][-1] >= .99 and max(cancel[-1][-2:]) <= .01, "movement release")
    require(all(a[1] < b[1] for a, b in zip(cancel, cancel[1:])), "movement clock")
    jump, dt = max((abs(b[2]-a[2]), b[1]-a[1]) for a, b in zip(cancel, cancel[1:]))
    print(f"Chair drop {drop:.2f} cm, held {turns[-2][1]} degrees, largest eye step {jump:.2f} cm over {dt:.4f} s")


def chair_correction(log):
    """Evaluate the optional geometry and movement trial separately from ChairB."""
    require("HOME_CONTROL F8 accepted chair behind walker" in log, "missing use from behind")
    views = re.findall(r"HOME_VIEW before=(\d) first=(\d) yaw=(-?[\d.]+)", log)
    require([v[:2] for v in views] == [("1", "1"), ("0", "0")], "V did not leave first person under Alt")
    before, after = (float(view[2]) for view in views)
    require(40 <= abs(before) <= 82.1 and abs(before-after) <= .101, "V changed the held heading")
    rows = []
    for line in log.splitlines():
        if "HOME_CLOTH " not in line:
            continue
        match = re.fullmatch(r"HOME_CLOTH step=(\d+) time=(\d+\.\d+) triangles=(\d+) board=(\d+) posts=(\d+) seat=(\d+)",
                             line[line.index("HOME_CLOTH "):].strip())
        require(match, "malformed garment sample")
        rows.append(tuple(map(float, match.groups())))
    require(4 <= len(rows) <= 64 and [row[0] for row in rows] == [41]+[44]*(len(rows)-2)+[75],
            "missing rest or repeated use")
    require(all(a[1] < b[1] for a, b in zip(rows, rows[1:])), "garment clock")
    require(len({row[2] for row in rows}) == 1 and 0 < rows[0][2] <= 65536, "missing or changed garment mesh")
    peaks = [int(max(column)) for column in list(zip(*rows))[3:]]
    require(not any(peaks), f"cloak triangle intersections at back, posts or seat {peaks}")
    cancel = [tuple(map(float, match)) for match in re.findall(
        r"HOME_CANCEL step=\d+ time=([\d.]+) eye_cm=(-?[\d.]+) amount=([\d.]+) weight=([\d.]+)", log)]
    require(len(cancel) >= 3 and cancel[0][3] >= .99 and cancel[-1][2] <= .01, "missing release")
    require(all(b[2] <= a[2]+.002 for a, b in zip(cancel, cancel[1:])), "chair lowering resumed during release")
    require(any(.01 < amount < cancel[0][2]-.01 and weight < .99 and
                cancel[0][1]+.5 < eye < cancel[-1][1]-.5 for _, eye, amount, weight in cancel[1:-1]),
            "no intermediate camera height during movement release")
    return len(rows), int(rows[0][2])


def confirm(log):
    digest = verify(log, "solo")
    gaze(log)
    matches = re.findall(r"HOME_GRASS stage=(\d+) tiles=(\d+) original=(\d+) masked=(\d+)", log)
    require([row[0] for row in matches] == ["2", "4", "5"], "missing terrain lifecycle")
    require(len(set(row[1:] for row in matches)) == 1, "unstable grass population")
    tiles, before, after = map(int, matches[0][1:])
    require(0 < tiles <= 4 and before > after >= 0, "invalid clump counts")
    pose = re.findall(r"HOME_POSE pelvis_cm=(.*?) wrist_l=(.*?) wrist_r=(.*?) lower=([\d.]+)", log)
    require(len(pose) == 1, "missing seated pose")
    require(abs(float(pose[0][3]) - 30/76) < .08, "unexpected chair eye correction")
    offset = 0
    for marker in ("HOME_GAZE ground_weight=", "HOME_GRASS stage=2", "HOME_GRASS stage=4", "HOME_GRASS stage=5",
                   "HOME_CHECK packed light preserved and retrieved", "HOME_POSE pelvis_cm=", "HOME_CHAIR surface_cm=46.00",
                   "HOME_GAZE seat_weight=", "HOME_GAZE step=71", "HOME_GAZE step=72", "HOME_STAND pelvis_delta_cm=",
                   "HOME_GAZE stood eye_cm=", "HOME_CANCEL step=77", "HOME_CHECK movement ended second chair use",
                   "HOME_CONTROL F7 Enter turned window onto socket 1",
                   "HOME_CONTROL single Delete retained door, F8 opened and cancelled removal",
                   "HOME_CHECK entered by movement", "HOME_TRIAL PASS step=14"):
        where = log.find(marker, offset)
        require(where >= 0, f"missing or out of order {marker}")
        offset = where + len(marker)
    return digest, (tiles, before, after), pose[0]


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("saved", type=Path)
    parser.add_argument("--chair-d", action="store_true", help="require garment and W release evidence")
    args = parser.parse_args()
    source, saved = args.source, args.saved
    text = read(source)
    if "HOME_FIT " in text:
        # Report the measured pose even if a subsequent action failed.
        # The route and save must still pass separately below.
        report_fit(chair_fit(text))
    crc, grass, seat = confirm(text)
    if args.chair_d:
        require("HOME_FIT " in text, "missing seat-local samples")
        checks, triangles = chair_correction(text)
        print(f"PASS {checks} cloak samples of {triangles} triangles and intermediate W eye height")
    verify_slots(saved / "SaveGames", crc)
    series = frames(text, saved)
    print("PASS native grass recovery (tiles, original, masked)", grass)
    print("PASS chair pose, light storage, rotated window and cancel removal", seat)
    for step in (25, 6, 42, 44, 45, 60, 62, 7, 51, 9, 13):
        hold = [f for _, n, f in series if n == step]
        require(hold, f"no frames for step {step}")
        print("Preview step", step, hold[len(hold)//2].name)
