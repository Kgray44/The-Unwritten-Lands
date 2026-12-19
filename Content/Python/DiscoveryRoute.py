"""Run a scoped regression in the integration checkout, including paths with spaces."""
from pathlib import Path
import runpy
import unreal as u

options = set(u.SystemLibrary.get_command_line().split())
assert {"-WaymarkTest", "-unattended"} <= options
routes = {"-GazeWren": "Wren", "-GazeRoute": "Route", "-GazePair": "Pair",
          "-GazeSettings": "Menu", "-GazeGrove": "Grove", "-GazeMotion": "Comfort",
          "-GazeRest": "Rest"}
chosen = [script for flag, script in routes.items() if flag in options]
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
source = root / "Source" / "UnwrittenLands"
body_routes = {"-GroundWalk":"EmbodimentGround", "-DuetWalk":"EmbodimentDuet"}
body = [script for flag,script in body_routes.items() if flag in options]
if {"-VerdantReview", "-ResponseReview"} & options:
    assert len({"-VerdantReview", "-ResponseReview"} & options)==1
    assert not body and not chosen and "-WildsRoute" not in options
    script = root / "Tests" / "Verdant" / "Valley.py"
elif "-WildsRoute" in options:
    assert not body and not chosen and "-LivingWilds" in options
    script = root / "Tests" / "Wildlife" / "Route.py"
elif "-OrbitWalk" in options:
    assert not body and chosen == ["Pair"] and "-CompanionTest" in options
    chosen.clear()
    script = source / "Character" / "Tests" / "EmbodimentOrbit.py"
elif body:
    assert len(body) == 1 and not chosen
    assert not {"-IslandOutfit","-GazeWalk","-GazeProbe","-FieldCamera"}.intersection(options)
    assert ("-CompanionTest" in options) == ("-DuetWalk" in options)
    script = source / "Character" / "Tests" / (body[0]+".py")
elif "-IslandOutfit" in options:
    assert not chosen and "-FieldCamera" not in options
    script = source / "Character" / "Tests" / "EmbodimentRain.py"
elif "-GazeWalk" in options:
    assert not chosen and {"-FreeGaze","-FieldCamera"} <= options
    assert not {"-CompanionTest","-FieldEdges","-GazeProbe"}.intersection(options)
    script = root / "Tests" / "FreeGaze" / "WindwardWalk.py"
elif "-FieldCamera" in options:
    assert not chosen and {"-FreeGaze", "-FieldEdges"} <= options
    name = "FieldPair.py" if "-CompanionTest" in options else "FieldWalk.py"
    script = source / "Equipment" / "Tests" / name
elif not chosen and "-GazeProbe" in options:
    chosen.append("Override")
else:
    assert len(chosen) == 1
if chosen:
    script = root / "Tests" / "FreeGaze" / (chosen[0] + ".py")
runpy.run_path(str(script), run_name="__main__")
