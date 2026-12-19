"""Dedicated unattended single-process listen PIE proof. No shared map edits."""
import os
from pathlib import Path
import time
import traceback
import unreal as u

args = set(u.SystemLibrary.get_command_line().split())
assert {"-unattended", "-RenderOffscreen", "-HomesteadPair", "-SaveToUserDir",
        "-WaymarkTest", "-HomesteadTrial"} <= args


def fail():
    u.log_error(traceback.format_exc())
    u.log("HOME_PAIR FAIL setup or tick")
    u.SystemLibrary.quit_editor()


def tick(_dt):
    global until, ending
    try:
        if ending:
            if not level.is_in_play_in_editor() or time.monotonic() > until:
                u.unregister_slate_post_tick_callback(callback)
                u.SystemLibrary.quit_editor()
            return
        signal = os.environ.get("UNWRITTEN_REVIEW_YIELD")
        if result.exists() or (signal and Path(signal).exists()) or time.monotonic() > until:
            if not result.exists():
                u.log_error("HOME_PAIR deferred or timed out")
            ending = True
            until = time.monotonic() + 8
            level.editor_request_end_play()
    except Exception:
        u.unregister_slate_post_tick_callback(callback)
        fail()


try:
    saved = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
    result = saved / "HomePair.txt"
    assert "H01Trial" in str(saved) and not result.exists()
    level = u.get_editor_subsystem(u.LevelEditorSubsystem)
    until = time.monotonic() + 85
    ending = False
    callback = u.register_slate_post_tick_callback(tick)
    settings = level.get_play_settings()
    settings.set_editor_property("play_net_mode", u.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process", True)
    settings.set_editor_property("play_number_of_clients", 2)
    settings.set_editor_property("launch_separate_server", False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    if "callback" in globals():
        u.unregister_slate_post_tick_callback(callback)
    fail()
