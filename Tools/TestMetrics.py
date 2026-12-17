"""Run with python -B Tools/TestMetrics.py. No Unreal session required."""

import json
from pathlib import Path
from runpy import run_path
from types import SimpleNamespace as NS
import unittest
from unittest.mock import Mock, patch

SCRIPTS = Path(__file__).resolve().parents[1] / "Content/Python"
PieMetrics = run_path(str(SCRIPTS / "GenesisMetrics.py"))["PieMetrics"]


def collect(*durations_ns):
    now = 0
    metrics = PieMetrics(lambda: now)
    metrics.tick()
    for duration in durations_ns:
        now += duration
        metrics.tick()
    return json.loads(metrics.report().removeprefix("GENESIS_METRICS "))


class TestMetrics(unittest.TestCase):
    def test_first_callback_is_origin(self):
        self.assertEqual(collect()["route"], {"intervals": 0})
        route = collect(10_000_000, 30_000_000)["route"]
        self.assertEqual(route["intervals"], 2)
        self.assertEqual(route["median_ms"], 20)
        self.assertEqual(route["mean_hz"], 50)
        self.assertAlmostEqual(route["low_1pct_hz"], 1000 / 30)
        self.assertEqual(route["max_start_s_in_window"], 0.01)

    def test_nearest_rank_and_rounded_up_tail(self):
        route = collect(*(i * 1_000_000 for i in range(101, 0, -1)))["route"]
        self.assertEqual(route["p95_ms"], 96)
        self.assertEqual(route["p99_ms"], 100)
        self.assertAlmostEqual(route["low_1pct_hz"], 1000 / 100.5)

    def test_strict_hitch_thresholds(self):
        route = collect(33_300_000, 33_300_001, 50_000_000, 50_000_001)["route"]
        self.assertEqual(route["over_33_3_ms"], 3)
        self.assertEqual(route["over_50_ms"], 1)

    def test_startup_stays_in_full_route(self):
        data = collect(950_000_000, 80_000_000, 15_000_000)
        self.assertEqual(data["route"]["intervals"], 3)
        self.assertEqual(data["after_1s"]["intervals"], 1)
        self.assertEqual(data["after_1s"]["median_ms"], 15)
        self.assertEqual(collect(1_000_000_000, 1)["after_1s"]["intervals"], 1)

    def test_bad_clock_and_capacity_cannot_publish_partial_rates(self):
        for data in [collect(1, 0), collect(-1), collect(*([1] * 65537))]:
            self.assertIn("error", data)
            self.assertNotIn("route", data)

    def test_isolated_instances(self):
        first = PieMetrics(iter([10, 20]).__next__)
        second = PieMetrics()
        first.tick()
        second.tick()
        first.tick()
        self.assertIn('"intervals": 1', first.report())
        self.assertNotIn('"intervals": 1', second.report())


class TestRoute(unittest.TestCase):
    """Synthetic callback playback only. Unreal still owns collision and input tests."""

    def boot(self, flags="-ShoreWalk"):
        self.ue = Mock()
        self.ue.SystemLibrary.get_command_line.return_value = flags
        self.ue.Vector2D.side_effect = lambda x, y: NS(x=x, y=y)
        self.game = self.ue.GameplayStatics
        self.pawn = self.game.get_player_character.return_value
        self.pawn.capsule_component.get_scaled_capsule_half_height.return_value = 90
        island = self.game.get_actor_of_class.return_value
        island.get_actor_location.return_value = NS(x=0, y=0, z=0)
        island.get_editor_property.return_value.get_editor_property.return_value = 512
        island.elevation_metres.side_effect = lambda point: 53 - point.x
        self.playing = False
        with patch.dict("sys.modules", unreal=self.ue, GenesisMetrics=NS(PieMetrics=PieMetrics),
                        GenesisPlayer=NS(player_launched=lambda: self.playing)):
            run_path(str(SCRIPTS / "PIE.py"))
        self.tick = self.ue.register_slate_post_tick_callback.call_args.args[0]

    def sample(self, t, x=0, z=None, vx=0, gap=325, yaw=0):
        if z is None:
            z = 5390-x
        self.game.get_time_seconds.return_value = t
        self.pawn.get_actor_location.return_value = NS(x=x, y=0, z=z)
        self.pawn.get_control_rotation.return_value = NS(yaw=yaw)
        self.pawn.get_velocity.return_value = NS(x=vx)
        camera = self.game.get_player_camera_manager.return_value
        camera.get_camera_location.return_value = NS(x=x-gap, y=0, z=z)
        self.tick(.016)

    def result(self):
        return self.ue.log.call_args.args[0]

    def test_shore_stop_and_delayed_captures(self):
        for shots in [False, True]:
            self.boot("-ShoreWalk -CoastShots" if shots else "-ShoreWalk")
            self.sample(0)
            self.sample(1)
            self.sample(2)
            for t in range(3,9):
                self.sample(t, (t-2)*710, vx=760)
            self.sample(9, 5010, vx=760)
            for t in (10, 11, 11.02, 12, 13):
                self.sample(t, 5140, gap=72 if t > 11 else 325)
            self.assertIn("GENESIS_PIE PASS shore", self.result())
            commands = [c.args[1] for c in self.ue.SystemLibrary.execute_console_command.call_args_list]
            capture = ["Shot"] if shots else []
            self.assertEqual(commands, capture + ["Input.+key LeftShift", "Input.+key W"] + capture + [
                                        "Input.-key W", "Input.-key LeftShift"] +
                             capture + ["Input.+key V", "Input.-key V"] + capture)

    def test_reset_fall_and_inland_timeout(self):
        for pos in [(4, 0, 100), (4, 900, 20), (32, 1000, 100)]:
            self.boot()
            self.sample(0)
            self.sample(2)
            self.sample(3, 750, vx=760)
            self.sample(*pos)
            if pos[0] == 32:
                self.sample(33, 1000)
            self.assertIn("GENESIS_PIE FAIL", self.result())

    def test_yield_to_packaged_player(self):
        self.boot()
        self.sample(0)
        self.playing=True
        self.sample(1)
        self.assertIn("GENESIS_PIE DEFER player launched",self.result())
        self.assertNotIn("GENESIS_PIE PASS",self.result())

    def test_missing_possession_times_out(self):
        self.boot()
        self.game.get_player_character.return_value = None
        with patch("time.monotonic", return_value=1e15):
            self.tick(.016)
        self.assertIn("FAIL timeout=possession", self.result())

    def test_wrong_collision_even_when_grounded(self):
        self.boot()
        self.sample(0)
        self.sample(2, 0, 7000)
        self.assertIn("GENESIS_PIE FAIL", self.result())

    def test_short_smoke_keeps_jump_turn_and_camera_checks(self):
        for flags in ["", "-HorizonTest"]:
            self.boot(flags)
            for i in range(41):
                self.sample(i / 10, x=i*10, z=180 if i == 19 else 100,
                            gap=72 if 17 <= i <= 25 else 325, yaw=i)
            self.assertIn("GENESIS_PIE PASS distance_cm=", self.result())


if __name__ == "__main__":
    unittest.main()
