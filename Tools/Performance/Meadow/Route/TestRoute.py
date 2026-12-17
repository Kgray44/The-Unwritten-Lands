"""B05 deterministic state and mocked editor callback tests. No real editor."""
import json
import os
from pathlib import Path
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import MagicMock, Mock, mock_open, patch

from Tools.Performance.Meadow.Route import MeadowRoute as route
from Tools.Performance.Meadow.Route.RouteCheck import check


ARGS = "-unattended -RenderOffscreen -WaymarkTest -MeadowRoute"
ROOT = Path("managed")
ENV = dict(UNWRITTEN_REVIEW_ROOT=str(ROOT),
           UNWRITTEN_REVIEW_YIELD=str(ROOT / "Evidence/window-optimization-42.yield"))
PROOF = dict(owner="optimization", outcome="running", child=os.getpid(), pid=os.getppid(),
             started=0, expires=9999999999)


def replay(hz):
    state = route.Route(1, 0, 0)
    lines = [route.PREFIX + "START " + json.dumps(dict(recipe=route.RECIPE, speed=760, x=0, y=0, time=1))]
    x = 0.
    for tick in range(1, 60*hz+1):
        yaw = (state.legs % 2)*180
        vx = -760 if yaw else 760
        x += vx/hz
        row = state.update(1+tick/hz, x, 0, 105, 100, vx, yaw, True, True)
        if row:
            lines.append(route.PREFIX+"LEG "+json.dumps(row))
    return [*lines, route.PREFIX+"PASS", "LogExit: Exiting.", "Log file closed, fixture"]


class RouteTests(unittest.TestCase):
    def test_proof_requires_exact_flags_parent_child_role_and_active_lease(self):
        def allowed(args=ARGS, env=ENV, **changes):
            return route.authorized(args, env, ROOT, PROOF | changes, os.getpid(), os.getppid(), 5)
        self.assertTrue(allowed())
        for flag in ARGS.split():
            self.assertFalse(allowed(args=ARGS.replace(flag, flag+"Extra")))
        for flag in ("-CoastShots", "-game", "-PairAudit", "-ExecCmds=CsvProfile"):
            self.assertFalse(allowed(args=ARGS+" "+flag))
        for key in ENV:
            self.assertFalse(allowed(env=ENV | {key: "other"}))
        for change in (dict(pid=-1), dict(child=-1), dict(owner="core"), dict(expires=5),
                       dict(outcome="released")):
            self.assertFalse(allowed(**change))

    def test_elapsed_route_is_not_an_update_counter(self):
        for hz in (10, 30, 60, 120, 165):
            result = check(replay(hz))
            self.assertEqual((result["legs"], result["seconds"], result["samples"]), (10, 60, 60*hz))
            self.assertAlmostEqual(result["end_x_cm"], 0)
            self.assertEqual(result["observed_work_markers"], 0)

    def test_drift_footing_turn_and_missed_deadlines(self):
        for args in ((1, 0, 101, 0, 0, 0, 0, True, False), (1, 0, 0, 50, 0, 0, 0, True, False),
                     (1, 0, 0, 0, 0, 0, 0, False, False), (1, 0, 0, 0, 0, 0, 80, True, False),
                     (6, 0, 0, 0, 0, 0, 0, True, False), (7, 4560, 0, 0, 0, 760, 0, True, True)):
            with self.assertRaises(ValueError):
                route.Route(0, 0, 0).update(*args)

    def test_no_success_for_partial_or_contaminated_logs(self):
        lines = replay(10)
        for bad in (lines[:-1], lines[1:], lines[:2]+lines[3:], lines[:-2]+["GENESIS_REVIEW YIELD"]+lines[-2:],
                    ["Tracing Screenshot"]+lines, lines + ["another session"]):
            with self.assertRaises(ValueError):
                check(bad)

    def test_mock_player_handoff_and_existing_editor_protection(self):
        u, level, editor, player = MagicMock(), Mock(), Mock(), Mock(ROOT=ROOT)
        gs = u.GameplayStatics
        u.SystemLibrary.get_command_line.return_value = ARGS
        u.get_editor_subsystem.side_effect = [level, editor, level, editor]
        level.is_in_play_in_editor.side_effect = [True, False, True, False]
        editor.get_game_world.side_effect = [None, Mock()]
        player.player_launched.side_effect = [False, False, True, True]
        gs.get_time_seconds.return_value = 1.
        gs.get_player_controller.return_value = None
        gs.get_current_level_name.return_value = "L_Windward"
        u.EditorLevelLibrary.get_pie_worlds.return_value = [Mock()]
        island = Mock()
        gs.get_all_actors_of_class.return_value = [island]
        island.get_editor_property.return_value.get_editor_property.side_effect = route.RECIPE
        pawn = gs.get_player_character.return_value
        pawn.get_actor_location.return_value.__sub__.return_value = SimpleNamespace(x=0, y=0)
        pc = pawn.get_controller.return_value
        pc.local_walk_state.return_value = SimpleNamespace(local=True, solo=True, ready=True, showcase=False)
        pc.get_editor_property.return_value = 760
        # Restoring os.environ in place can drop empty values from the native
        # Windows environment inherited by later Git subprocesses.
        local_os = SimpleNamespace(environ={**os.environ, **ENV}, getpid=os.getpid, getppid=os.getppid)
        with patch.dict(sys.modules, {"unreal": u, "GenesisPlayer": player}), patch.object(route, "os", local_os), \
             patch.object(Path, "open", mock_open(read_data=json.dumps(PROOF))):
            with self.assertRaises(ValueError):
                route.run()
            level.editor_request_begin_play.assert_not_called()
            u.SystemLibrary.quit_editor.assert_not_called()
            route.run()
            tick = u.register_slate_post_tick_callback.call_args.args[0]
            for _ in range(3):
                tick(.02)
        self.assertEqual(player.player_launched.call_count, 4)
        level.editor_request_end_play.assert_called_once()
        u.SystemLibrary.quit_editor.assert_called_once()
        keys = [call.args[1] for call in u.SystemLibrary.execute_console_command.call_args_list]
        self.assertEqual(keys, ["Input.+key LeftShift", "Input.+key W", "Input.-key W", "Input.-key LeftShift"])
        u.log.assert_any_call("GENESIS_REVIEW YIELD player")


if __name__ == "__main__":
    unittest.main()
