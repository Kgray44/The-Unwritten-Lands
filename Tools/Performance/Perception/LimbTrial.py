"""Print the reviewed FootSurvey-only diff, or check a full signed survey."""
import argparse
import difflib
from hashlib import sha1
import inspect
from pathlib import Path
import math
import re
import sys

from . import Sleeve
from Tools.Performance.Meadow.MeadowPatch import once

ROOT = Path(__file__).resolve().parents[3]
TARGET = "Content/Python/FootSurvey.py"
PINS = {
    TARGET: "b023532a93d9e7758b50892a8c665086e6ff58d1",
    "Content/Python/CreekReview.py": "665ef144eee7a738dac933a7151a13e2b4314fd1",
    "Source/UnwrittenLands/CoastWake.h": "5ff3cd1810a49194d5083a61ccc622a816230bdd",
    "Source/UnwrittenLands/Shore.cpp": "25ef42e847de9f4ae584bc7cb50b8d52cf0bbb7d",
    "Source/UnwrittenLands/Spindrift.cpp": "ef33c4e57cb52c448c0b29a4909e336cacd48740",
    "Tools/WaterContact.py": "8a0b6acecf1a7ee34088a904cf08affa2f8e5833",
}
SPRAY = "Source/UnwrittenLands/Spindrift.cpp"
FOAM = {TARGET: "51bb45d0cec744bfb85806a07da1995420accbe7",
        SPRAY: "7b5f57f960796f8eefb4210b8187e346e171f5ec"}
TIDE = {TARGET: "c4a62919cb5773958ae18e8b8c37412a2e45b00a", SPRAY: FOAM[SPRAY]}


SHINS = {TARGET: "6fd7d06e48e305ecafc8bad201548105e93f6759", SPRAY: FOAM[SPRAY],
         "Content/Python/CreekReview.py": "83f51696c092c91b037518e533106d2239281e5c",
         "Source/UnwrittenLands/Shore.cpp": "bc2a18144cc76cd5972028288ab5d4b28caa9a65"}
# The bank survey adds 7 to its accepted version list. The signed
# contact instrumentation and foot sequence are byte-identical.
BANK = "Content/Python/CreekReview.py"
BANK7 = {**PINS, **SHINS, BANK: "ad03c62c265f8f611d503d72407abf4be0a9be6a"}
# The optional wake comparison and dust tint are separate from foot phase.
WINDWARD = {**BANK7, TARGET: "232662a55b704f4251093ef5712d342f4c04778b",
            SPRAY: "552dfc20bd3f56228fc97ae1027a69639e45fec2"}
# SurveyWakePartial changes the side-view material control only. Never
# mix that visual arm into a signed leg-phase reference capture.
PARTIAL = {**WINDWARD, TARGET: "1458c2704c967a7ce3c22690c99ece83b81a03f3"}
# Per-boot foam weighting changes shading but leaves the signed phase inputs
# alone. Require the revised survey alongside this authoring program.
BOOT = {**PARTIAL, "Tools/WaterContact.py": "2384d4e017153edef5eb1c8040e04d016172d73e"}
# 088 adds a transient material recompile to the optional flat-slope arm.
# Accept only the matching survey and reject the actual override below.
SLOPE = {**BOOT, BANK: "a9fe5c584c82659a6f860afc4909f7d07e6ecd84"}
ARMS = (PINS, {**PINS, **FOAM}, {**PINS, **TIDE}, {**PINS, **SHINS}, BANK7, WINDWARD, PARTIAL, BOOT, SLOPE)


def advance_error(previous, current, dt, prior_speed):
    # Single-walker Chord survey only. Two continuous wet lanes at fixed 60 Hz.
    # Preserve the sign through float phase wrap. The 0.0005 rad tolerance
    # covers material float rounding and the existing 0.0001 flow deadband.
    period = 200.*math.pi
    if not (abs(dt-1./60.) < .0001 and 0. <= previous <= period+.00005
            and 0. <= current <= period+.00005 and 0. <= prior_speed < math.inf):
        raise ValueError("Invalid phase input or missed survey tick")
    expected = dt*(1.7+2.1*min(prior_speed, 4.))
    error = abs(math.remainder(current-previous, period)-expected)
    if error > .0005:
        raise ValueError("Limb advance disagrees with previous water slip")
    return error


def digest(raw):
    return sha1(b"blob %d\0" % len(raw)+raw).hexdigest()


def checked(name, raw):
    data = raw.replace(b"\r\n", b"\n")
    if len(raw) > 131072 or digest(data) not in {arm[name] for arm in ARMS}:
        raise ValueError("Review changed contact input")
    return data.decode("utf8")


def patch(root=ROOT):
    inputs = {}
    for name in PINS:
        with (root/name).open("rb") as src:
            inputs[name] = checked(name, src.read(131073))
    original = inputs[TARGET]
    arm = {name: digest(text.encode()) for name, text in inputs.items()}
    if arm not in ARMS:
        raise ValueError("Mixed survey and foam inputs")
    if arm[TARGET] in (SHINS[TARGET], WINDWARD[TARGET], PARTIAL[TARGET]):
        from .MeadowReplay import verify_sources
        expected = "windward7" if arm in (WINDWARD, PARTIAL, BOOT, SLOPE) else "recipe7" if arm == BANK7 else "080"
        if verify_sources(root) != expected:
            raise ValueError("Mixed bank and contact survey versions")
    text = instrument(original)
    return "".join(difflib.unified_diff(original.splitlines(True), text.splitlines(True),
                                       "a/"+TARGET, "b/"+TARGET))


def instrument(original):
    checked(TARGET, original.encode("utf8"))
    text = once(original, "class ContactSurvey:", inspect.getsource(advance_error)+"\n\nclass ContactSurvey:")
    text = once(text, "        self.phase_checks=0", """        self.phase_checks=0
        self.advance="-CheckLimbAdvance" in u.SystemLibrary.get_command_line().split()
        self.slips=None
        self.error=0.""")
    text = once(text, "                self.phase_checks+=1", """                if self.advance:
                    for old,new,slip in zip((a,b),(pair.r,pair.g),self.slips):
                        self.error=max(self.error,advance_error(old,new,now-stamp,slip))
                self.phase_checks+=1
            if self.advance:
                flows=[self.stream.get_vector_parameter_value("LegFlow"+str(i)) for i in range(2)]
                self.slips=[math.hypot(v.r,v.g) for v in flows]""")
    text = once(text, '                u.log(f"GENESIS_FORD continuous=', '''                if self.advance:
                    u.log(f"GENESIS_LIMB_ADVANCE comparisons={2*self.phase_checks} max_error_rad={self.error:.9f}")
                u.log(f"GENESIS_FORD continuous=''')
    return text


def receipt(log):
    def require(ok):
        if not ok:
            raise ValueError("Incomplete or inconsistent limb advance trial")
    flags, = re.findall(r"LogInit: Command Line: (.*)", log)
    words = flags.lower().split()
    for flag in ("-footsurvey", "-legaudit", "-stepreview", "-checklimbadvance", "-deterministic",
                 "-fps=60", "-steeringaudit", "-coastshots", "-outletsaved"):
        require(words.count(flag) == 1)
    require(flags.split().count("-CheckLimbAdvance") == 1)
    require("-streamfoamcontrol" not in flags.lower() and "GENESIS_FOAM_CONTROL" not in log)
    require("-surveybaseline" not in flags.lower() and "-stepburst" not in flags.lower())
    require(not re.search("-surveywake|-surveyflatlimb", flags, re.I)
            and not re.search("GENESIS_(?:WAKE_TRIAL|LIMB_SLOPE)", log, re.I))
    require(len([s for s in words if s.startswith("-fps=")]) == 1)
    require(not re.search(r"Traceback \(most recent|GENESIS_\w+ (?:FAIL|YIELD|DEFER)|"
                          r"Capture started\. CSV ID:|: (?:Error|Fatal):|Ensure condition failed", log, re.I))
    require(log.count("GENESIS_LIMB_ADVANCE") == log.count("Log file closed,") == 1)
    require(log.index("GENESIS_FORD dry ") < log.index("GENESIS_LIMB_ADVANCE") <
            log.index("GENESIS_FORD continuous=") < log.index("GENESIS_CONTACT_SURVEY PASS") <
            log.index("Log file closed,"))
    count, peak = re.search(r"GENESIS_LIMB_ADVANCE[^\r\n]*", log).group().split(" ")[1:]
    require(re.fullmatch(r"comparisons=\d{1,5}", count) and re.fullmatch(r"max_error_rad=0\.\d{9}", peak))
    intervals, = re.findall(r"GENESIS_FORD continuous=(\d{1,5}) ", log)
    require(3000 < int(intervals) <= 3820 and int(count.split("=")[1]) == 2*int(intervals))
    require(float(peak.split("=")[1]) <= .0005)
    return Sleeve.check(log)+" "+count+" "+peak


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--log", type=Path)
    args = parser.parse_args()
    if args.log:
        with args.log.open("rb") as stream:
            data = stream.read((12 << 20)+1)
        if len(data) > 12 << 20:
            parser.error("Oversized survey")
        print(receipt(data.decode("utf-8-sig", errors="replace")))
    else:
        sys.stdout.buffer.write(patch().encode("utf8"))
