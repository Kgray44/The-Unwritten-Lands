"""Use only the isolated stop function from the reviewed 071 script."""
import ast
import subprocess
import unittest
from types import SimpleNamespace
from unittest.mock import Mock

from . import TraceStop as trial
from ..Atmosphere import Opening


class Stop(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = subprocess.check_output(["git", "--no-lazy-fetch", "cat-file", "blob", trial.PIN]).decode("utf8")
        patched = trial.proposed(source)
        body, = [node for node in ast.parse(patched).body
                 if isinstance(node, ast.FunctionDef) and node.name == "stop_pair_trace"]
        cls.code = compile(ast.Module(body=[body], type_ignores=[]), trial.PATH, "exec")
        cls.source = source

    def invoke(self, hosts=1, playing=True, controller=True, active=True):
        api = Mock()
        level = Mock()
        gs = Mock()
        level.is_in_play_in_editor.return_value = playing
        api.EditorLevelLibrary.get_pie_worlds.return_value = ["peer"]+["server"]*hosts
        gs.get_game_mode.side_effect = lambda w: w == "server"
        gs.get_player_controller.return_value = "host controller" if controller else None
        api.SystemLibrary.is_valid.side_effect = lambda obj: obj is not None
        env = dict(u=api, level=level, gs=gs, trace_end=4 if active else None)
        exec(self.code, env)
        env["stop_pair_trace"]()
        # finish() may call the same cleanup after timeout or yield.
        env["stop_pair_trace"]()
        self.assertIsNone(env["trace_end"])
        api.get_editor_subsystem.assert_not_called()
        return SimpleNamespace(api=api, stop=api.SystemLibrary.execute_console_command)

    def test_073_preserves_the_new_recipe_lists(self):
        source = subprocess.check_output(["git", "--no-lazy-fetch", "cat-file", "blob", trial.PIN_073]).decode("utf8")
        output = trial.proposed(source)
        self.assertEqual(source.count("4,5,6)"), 3)
        self.assertEqual(output.count("4,5,6)"), 3)
        self.assertEqual(trial.patch(source).count("@@ "), 1)
        with self.assertRaises(ValueError):
            trial.proposed(source.replace("4,5,6)", "4,5,7)", 1))

    def test_host_context_once(self):
        r = self.invoke()
        r.stop.assert_called_once_with("server", "Trace.Stop", "host controller")
        r.api.log.assert_called_once_with("GENESIS_PAIR_TRACE stop")
        r.api.log_error.assert_not_called()

    def test_fail_closed_at_teardown(self):
        for kw in (dict(hosts=0), dict(hosts=2), dict(playing=False), dict(controller=False)):
            r = self.invoke(**kw)
            r.stop.assert_not_called()
            r.api.log.assert_not_called()
            r.api.log_error.assert_called_once()

    def test_disabled_and_trace_exclusion(self):
        r = self.invoke(active=False)
        r.api.EditorLevelLibrary.get_pie_worlds.assert_not_called()
        r.stop.assert_not_called()
        r.api.log_error.assert_not_called()
        flags = Opening.WREN_FLAGS.replace("PORT", "14444")+" -SettlePair"
        Opening.wren_control(flags, settled=True)
        with self.assertRaises(ValueError):
            Opening.wren_control(flags+" -PairTrace", settled=True)

    def test_one_focused_hunk_and_drift(self):
        self.assertEqual(trial.patch(self.source).count("@@ -"), 1)
        with self.assertRaises(ValueError):
            trial.proposed(self.source+"\n")
