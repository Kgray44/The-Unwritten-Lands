"""Print a focused integration diff for Core. Never modify the shared route."""
import difflib
from hashlib import sha1
from pathlib import Path

PATH = "Content/Python/Companion.py"
PIN = "b7584e9bfcbcfe85695201b7175b49086b8c40e2"
PIN_073 = "df3fff66208fd6f32847e5405a000fdd2293159d"  # v6 lists only, stop unchanged
PATCH = '''        # Stop on the original paired PIE context. Querying the editor
        # world while PIE is running emits a LogUtils error in UE 5.9.
        worlds = u.EditorLevelLibrary.get_pie_worlds(False) if level.is_in_play_in_editor() else []
        hosts = [w for w in worlds if gs.get_game_mode(w)]
        if len(hosts)!=1:
            u.log_error("GENESIS_PAIR_TRACE FAIL stop host unavailable")
            return
        host = hosts[0]
        controller = gs.get_player_controller(host,0)
        if not u.SystemLibrary.is_valid(controller):
            u.log_error("GENESIS_PAIR_TRACE FAIL stop controller unavailable")
            return
        u.SystemLibrary.execute_console_command(host,"Trace.Stop",controller)
        u.log("GENESIS_PAIR_TRACE stop")'''


def proposed(source):
    raw = source.encode("utf8")
    if sha1(b"blob %d\0" % len(raw)+raw).hexdigest() not in (PIN, PIN_073):
        raise ValueError("Review the changed Companion trace context")
    old = '''        editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
        u.SystemLibrary.execute_console_command(editor.get_editor_world(),"Trace.Stop")
        u.log("GENESIS_PAIR_TRACE stop")'''
    if source.count(old) != 1:
        raise ValueError("Expected one editor-world stop")
    result = source.replace(old, PATCH)
    compile(result, PATH, "exec")
    return result


def patch(source):
    return "".join(difflib.unified_diff(source.splitlines(True), proposed(source).splitlines(True),
                                        "a/"+PATH, "b/"+PATH))


if __name__ == "__main__":
    print(patch((Path(__file__).resolve().parents[3]/PATH).read_text(encoding="utf8")), end="")
