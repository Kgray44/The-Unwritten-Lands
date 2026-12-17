"""Observe the already installed meshes before the ordinary paired CSV run.

Call only in the same admitted, disposable editor used by Companion.py. Remove
this Python hook before Core's capture starts. Do not load any extra assets.
"""
import traceback

from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from EmbodimentFinish import desired_finish, fitted_head

args = u.SystemLibrary.get_command_line().split()
portrait_override = desired_finish(u,args)
# PowerShell may split an unquoted dotted address after '='. Refuse a
# malformed or duplicate multihome before requesting either play world.
if [s.lower() for s in args if s.lower().startswith("-multihome")] != ["-multihome=127.0.0.1"]:
    if "-unattended" in args:
        u.SystemLibrary.quit_editor()
    raise RuntimeError("The paired trial requires one intact loopback address argument")
assert all(v in args for v in ("-unattended", "-PairAudit", "-CompanionTest"))
if {arg.strip('"').lower() for arg in args} & {"-explorershots", "-benchmark", "-usefixedtimestep", "-checkexplorermantle"}:
    u.SystemLibrary.quit_editor()
    raise RuntimeError("Exclude screenshots, fixed clocks and full mantle verification from paired timing")
expected = "SM_WindwardFace" if "-ExplorerClassicPortrait" not in args else "SM_WandererHead"
if "-ExplorerBriar" in args:
    assert "-ExplorerClassicPortrait" not in args
    expected = fitted_head(args)
equipped = "-ExplorerOutfit" in args
if portrait_override:
    assert equipped and expected == fitted_head(args)
finish = portrait_override or "M_BriarFace"


def verify(_delta):
    try:
        if Companion.done or Companion.stage != 0:
            raise RuntimeError("missed the pre-capture window")
        worlds = u.EditorLevelLibrary.get_pie_worlds(False)
        if len(worlds) != 2:
            return
        teams = [u.GameplayStatics.get_all_actors_of_class(w, u.Character) for w in worlds]
        if any(len(team) != 2 for team in teams):
            return
        for team in teams:
            for walker in team:
                wardrobe = walker.get_component_by_class(u.ExplorerWardrobe)
                if not equipped:
                    assert not wardrobe
                    continue
                if not wardrobe or not wardrobe.portrait:
                    return
                assert wardrobe.portrait.get_editor_property("static_mesh").get_name() == expected
                if expected == fitted_head(args):
                    face = wardrobe.portrait.get_material(0)
                    assert face.get_editor_property("parent").get_name() == finish
                tunic = "SK_RidgeTunic" if "-ExplorerRidge" in args else "SK_HillTunic"
                assert wardrobe.tunic.get_skinned_asset().get_name() == tunic
                for garment in (wardrobe.cloak, wardrobe.boots, wardrobe.tunic):
                    assert garment and garment.is_visible()
        if equipped:
            u.log(f"EMBODY_TUNIC PASS copies=4 asset={tunic}")
        u.log(f"EMBODY_BENCH PASS copies=4 portrait={expected if equipped else 'none'}"
              + (f" finish={finish}" if equipped and expected == fitted_head(args) else ""))
    except Exception:
        u.log_error(traceback.format_exc())
        u.log_error("EMBODY_BENCH FAIL")
    u.unregister_slate_post_tick_callback(probe)


probe = u.register_slate_post_tick_callback(verify)
import Companion  # registers Core's normal paired walk after the one-shot probe
