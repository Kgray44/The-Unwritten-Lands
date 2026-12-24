"""Exact private Studio water profile identity shared by successor drivers/tests.

The water-study profile is strictly nested in the existing coverage selector
namespace, not a new alternate route or broadened normal gameplay admission.
"""
import re
COVERAGE_PREFIX="WayfinderTest-Studio-Coverage-"
PROFILE_PREFIX=COVERAGE_PREFIX+"WaterAB-"
REQUIRED_FLAGS=("game","unattended","RenderOffscreen","WaymarkTest","WayfinderReview","WildwoodStudioProject","WildwoodStudioCoverage","StudioWaterWeatherWitness","SaveToUserDir")

def profile_name(tag,arm):
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]{1,110}",tag) or arm not in ("Original","Optics"):
        raise ValueError("Invalid private water study identity")
    return PROFILE_PREFIX+tag+"-"+arm

def validate_flags(args,weather):
    args=tuple(map(str,args))
    if weather not in ("calm","breeze") or any("-"+flag not in args for flag in REQUIRED_FLAGS) or "-StudioWaterWeather="+weather not in args:
        raise ValueError("Missing exact actual water weather/coverage route flag")
    users=[a.split("=",1)[1].replace("\\","/") for a in args if a.startswith("-UserDir=")]
    if len(users)!=1 or not users[0].startswith("D:/UnwrittenLands/Tests/"+PROFILE_PREFIX) or "/" in users[0][len("D:/UnwrittenLands/Tests/"):]:
        raise ValueError("Water study profile not under exact private coverage root")
    return True
