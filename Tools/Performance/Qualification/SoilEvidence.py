"""Verify #15 material identity independently from paired weather and timing evidence."""
import re

ARMS = ("Loam", "LoamFaded", "StreamDeposits", "StreamDepositsFaded")
OTHER = {"-loamtrial", "-loambed", "-deposittrial", "-depositbed", "-slatestudy",
         "-pairbalanced", "-keeppiequality", "-raindial", "-windoverrides"}
FIELDS = ("texture", "resolution", "pool", "dyn", "screen", "aa", "vsync", "cap")


def valid(ok):
    if not ok:
        raise ValueError("Invalid or mixed soil trial evidence")


def check_command(command, arm):
    tokens = [t.strip('"') for t in command.split()]
    selected = [t for t in tokens if t.lower().startswith("-soilarm")]
    valid(arm is None or arm in ARMS)
    valid(selected == ([] if arm is None else ["-SoilArm=" + arm]))
    valid(not OTHER.intersection(t.lower().split("=")[0] for t in tokens))


def receipts(text, arm):
    markers = list(re.finditer(r"GENESIS_SOIL_[^\r\n]*", text))
    if arm is None:
        valid(not markers)
        return None
    valid(arm in ARMS and len(markers) == 8)
    valid(not re.search(r"Failed to compile Material|Default Material will be used|"
                        r"Log(?:ShaderCompilers|Material): Error:|missing cached shader map.*M_(?:Loam|StreamDeposits)",
                        text, re.I))
    begin = text.index("Capture started. CSV ID:")
    stop = text.index('CSVEvent "Cmd: CsvProfile STOP"')
    passed = text.index("GENESIS_PAIR PASS")
    valid(markers[4].end() < begin < stop < markers[5].start() and markers[-1].end() < passed)
    valid({m.group().strip() for m in markers[:2]} ==
          {f"GENESIS_SOIL_BOUND role={role} arm={arm}" for role in ("host", "peer")})
    settings = []
    for phase, index in (("join", 2), ("finish", 5)):
        for offset, role in enumerate(("host", "peer")):
            valid(markers[index+offset].group().strip() ==
                  f"GENESIS_SOIL_ARM phase={phase} role={role} arm={arm} mi=MI_{arm} master=M_{arm} verified=1")
        control = markers[index+2].group().strip()
        pattern = (rf"GENESIS_SOIL_SETTINGS phase={phase} texture=(\d) resolution=(\d{{1,3}}\.\d{{3}}) "
                   r"pool=(-?\d{1,7}) dyn=(0) screen=(-?\d{1,3}\.\d{3}) aa=(\d) vsync=([01]) cap=(-?\d{1,4}\.\d{3})")
        match = re.fullmatch(pattern, control)
        valid(match)
        settings.append(match.groups())
    valid(settings[0] == settings[1])
    return dict(arm=arm, configured={k: float(v) if "." in v else int(v)
                                     for k, v in zip(FIELDS, settings[0])},
                measured_view_sizes=None, material_gpu_cost_ms=None)
