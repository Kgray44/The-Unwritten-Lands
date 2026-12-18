"""Offscreen, isolated PIE only. Exercise the existing Wayfinder menu and two local views."""
import time
import traceback
from pathlib import Path

import unreal as ue
from GenesisPlayer import player_launched

args = ue.SystemLibrary.get_command_line().split()
flags = [arg.lower() for arg in args]
if (not {"-unattended", "-waymarktest", "-identitypair", "-renderoffscreen", "-freegaze",
         "-wayfinderpair", "-companiontest", "-savetouserdir"} <= set(flags)
        or [arg for arg in flags if arg.startswith("-multihome=")] != ["-multihome=127.0.0.1"]):
    raise RuntimeError("Use only the leased offscreen loopback test")
try:
    saved = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())).resolve()
    roots = [Path(arg.split("=", 1)[1].strip('"')).resolve() for arg in args if arg.lower().startswith("-userdir=")]
    if (not __debug__ or len(roots) != 1 or not roots[0].name.startswith("IdentityTest-")
            or roots[0] not in saved.parents or list(saved.glob("Wayfinder/*/Wardrobe.txt"))):
        raise RuntimeError("Require assertions and a fresh isolated user directory")
    level = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
except Exception:
    ue.log_error("IW_PAIR FAIL isolated profile\n" + traceback.format_exc())
    ue.SystemLibrary.quit_editor()
    raise
gs = ue.GameplayStatics
deadline = time.monotonic() + 150
phase, due = 0, 2.5


def finish(result):
    global phase, deadline
    ue.log("IW_PAIR " + result)
    phase, deadline = -1, time.monotonic() + 9
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def choose(hud, *entries):
    for entry in entries:
        if not hud.review_field_choice(entry):
            raise AssertionError(entry)


def detail(pawn):
    dress = pawn.get_component_by_class(ue.ExplorerWardrobe)
    attire = pawn.get_component_by_class(ue.ExplorerAttire)
    colour = dress.portrait.get_material(0).get_vector_parameter_value("SkinTone")
    mask = sum(1 << i for i, part in enumerate((dress.tunic, dress.boots, dress.cloak))
               if part.is_visible())
    pack = bool(pawn.get_component_by_class(ue.ExplorerGear).pack)
    assert pack == dress.has_pack_contact()
    brow = dress.portrait.get_material(0).get_scalar_parameter_value("BrowHalfWidthCm")
    return (attire.worn, mask, round(colour.r, 4), len(dress.portrait.get_children_components(False)), round(brow, 3), pack)


def step(_):
    global phase, due
    if phase < 0:
        if not level.is_in_play_in_editor() or time.monotonic() > deadline:
            ue.unregister_slate_post_tick_callback(handle)
            ue.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            return finish("DEFER")
        assert time.monotonic() < deadline, "timeout"
        worlds = ue.EditorLevelLibrary.get_pie_worlds(False)
        host = next((w for w in worlds if gs.get_game_mode(w)), None)
        peer = next((w for w in worlds if not gs.get_game_mode(w)), None)
        if not host or not peer or gs.get_time_seconds(host) < due:
            return
        left, right = [gs.get_all_actors_of_class(w, ue.Character) for w in (host, peer)]
        a, d = [gs.get_player_character(w, 0) for w in (host, peer)]
        if len(left) != 2 or len(right) != 2 or not a or not d:
            return
        pawns = [a, next(p for p in left if p != a), next(p for p in right if p != d), d]
        if not all(p.get_component_by_class(ue.IdentityFitting) for p in pawns):
            return
        local, guest = [gs.get_player_controller(w, 0).get_hud() for w in (host, peer)]
        states = [detail(p) for p in pawns]
        ue.log(f"IW_PAIR phase={phase} views={states}")
        delay = .75
        if phase == 0:
            assert len(set(states)) == 1
            guest.open_field_menu()
            choose(guest, "Wardrobe", "Appearance", "Preset", "Done", "Clothing", "Hat", "Backpack", "Outer layer", "Done")
        elif phase == 1:
            assert len(set(states[:3])) == 1 and states[3][:2] == (7, 6)
            assert states[3][2] != states[1][2] and states[3][3:] == (1, .402, True) and states[1][4] == .305
            assert not local.is_field_menu_open()
            choose(guest, "Discard changes")
            guest.close_field_menu()
        elif phase == 2:
            assert len(set(states)) == 1 and not list(saved.glob("Wayfinder/*/Wardrobe.txt"))
            guest.open_field_menu()
            choose(guest, "Wardrobe", "Appearance", "Preset", "Done", "Clothing", "Hat", "Backpack", "Outer layer",
                   "Done", "Apply & return")
            # Still in this client tick. The old authority face or layer must
            # not arrive on top of a new preview opened immediately after Apply.
            guest.open_field_menu()
            choose(guest, "Wardrobe")
            assert not guest.review_field_choice("Appearance")
            assert guest.is_field_menu_open()
            guest.close_field_menu()
            ue.log("IW_PAIR immediate guest reentry held")
        elif phase == 3:
            assert states[1] == states[3] and states[1][:2] == (6, 6) and states[1][4:] == (.402, True)
            assert states[0] == states[2] and states[0][2] != states[1][2]
            guest.open_field_menu()
            choose(guest, "Wardrobe", "Clothing", "Restore trail clothes", "Done", "Discard changes")
            guest.close_field_menu()
            assert detail(d) == states[3]
            local.open_field_menu()
            choose(local, "Wardrobe", "Clothing", "Cloak", "Footwear", "Done", "Apply & return")
        elif phase == 4:
            assert states[0] == states[2] and states[0][:2] == (1, 1)
            assert states[1] == states[3] and states[1][:2] == (6, 6)
            profiles = list(saved.glob("Wayfinder/*/Wardrobe.txt"))
            assert len(profiles) == 2
            assert len({p.read_text(encoding="utf8").split("|")[1] for p in profiles}) == 2
            choose(local, "Open", "Sit down")
            choose(guest, "Open", "Sit down")
            delay = 2.2
        elif phase == 5:
            assert all(p.get_component_by_class(ue.ExplorerExpression).seated_amount() > .99 for p in pawns)
            gs.get_player_controller(peer, 0).get_hud().open_field_menu()
            choose(guest, "Wardrobe", "Rotate")
        elif phase == 6:
            ue.SystemLibrary.execute_console_command(peer, "Shot ShowUI", gs.get_player_controller(peer, 0))
        elif phase == 7:
            choose(guest, "Discard changes")
            guest.close_field_menu()
            choose(guest, "Open", "Stand up")
            choose(local, "Open", "Stand up")
            delay = 2.2
        else:
            assert all(p.get_component_by_class(ue.ExplorerExpression).seated_amount() < .01 for p in pawns)
            assert states[1] == states[3] and states[0] == states[2] and states[1] != states[0]
            return finish("PASS private cancel, guest and host fits, separate profiles, seated and standing")
        phase += 1
        due = gs.get_time_seconds(host) + delay
    except Exception:
        ue.log_error(traceback.format_exc())
        finish(f"FAIL {phase}")


handle = ue.register_slate_post_tick_callback(step)
try:
    settings = level.get_play_settings()
    settings.set_editor_property("play_net_mode", ue.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process", True)
    settings.set_editor_property("play_number_of_clients", 2)
    settings.set_editor_property("launch_separate_server", False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    ue.log_error(traceback.format_exc())
    finish("FAIL launch")
