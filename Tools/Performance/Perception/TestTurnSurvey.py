"""Offline fixtures only. No editor, lease or local evidence access."""
from io import BytesIO
import json
import os
from pathlib import Path
import sys
from types import SimpleNamespace as Obj
import unittest
from unittest.mock import MagicMock, patch

from . import TurnSurvey as T


ROOT = Path("Review")
ENV = dict(UNWRITTEN_REVIEW_ROOT=str(ROOT), O11_TURN_REVISION="b"*40,
           UNWRITTEN_REVIEW_YIELD=str(ROOT/"Evidence"/"window-optimization-101.yield"))
RECORD = dict(owner="optimization", job="o11-turn", revision="b"*40, pid=os.getppid(), child=os.getpid(),
              resource="Unreal heavy / GPU",
              outcome="running", started=10., heartbeat=20., expires=170.)
CMD = ('-unattended -RenderOffscreen -WaymarkTest -TurnSurvey -Deterministic -benchmark '
       f'-fps=60 -MeadowAudit -DiscoveryKeys -ExecutePythonScript="{T.__file__}"')


def point(x=0, y=0, z=0):
    return Obj(x=x, y=y, z=z)


def entry(name="base", x=-1, seed=101, count=153, reverse=False, dz=0., radius=15.):
    def transform(i, world):
        if world:
            raise AssertionError("local transforms only")
        j = count-1-i if reverse else i
        return Obj(translation=point(x, j, dz if j == 73 else 1.),
                   rotation=Obj(x=0, y=0, z=0, w=1), scale3d=point(1, 1, 1))

    b = Obj(get_instance_count=lambda: count, get_instance_transform=transform,
            get_editor_property=lambda k: seed)
    return name, b, (point(), point(10, 10, 10), radius)


class TestTurnSurvey(unittest.TestCase):
    def test_lease_and_command(self):
        def ok(command=CMD, env=ENV, **kw):
            return T.authorized(command, env, ROOT, RECORD | kw, os.getpid(), os.getppid(), 22.)
        self.assertTrue(ok())
        core = dict(owner="core", job="o11-integration")
        signal = ENV | {"UNWRITTEN_REVIEW_YIELD": str(ROOT/"Evidence"/"window-core-101.yield")}
        self.assertTrue(ok(env=signal, **core))
        self.assertFalse(ok(**core))
        self.assertFalse(ok(env=signal))
        self.assertFalse(ok(env=signal, owner="core", job="other"))
        self.assertEqual(T.profile(CMD), 7)
        self.assertEqual(T.profile(CMD+" -TurnLegacy5"), 5)
        self.assertTrue(ok(CMD.replace(T.__file__, "Test Folder/TurnSurvey.py")))
        self.assertTrue(ok(CMD+" -NoAutoRecompile -ModelContextProtocolPort=5123"))
        inherited = CMD.replace(" -DiscoveryKeys", "")
        self.assertFalse(ok(inherited))
        self.assertTrue(ok(inherited+" -TurnLegacy5"))
        self.assertFalse(ok(CMD.replace("TurnSurvey.py", "Other.py")))
        self.assertFalse(ok(CMD.replace("-fps=60", "-fps")))
        with self.assertRaises(T.SurveyError):
            T.profile(CMD, "wrong/TurnSurvey.py")
        for change in (dict(resource="other"), dict(code=0), dict(pid=True), dict(expires=900.)):
            self.assertFalse(ok(**change))
        for key in ENV:
            self.assertFalse(ok(env=ENV | {key: "other"}))
        for change in (dict(pid=-1), dict(child=-1), dict(expires=22.), dict(heartbeat=23.),
                       dict(expires=float("inf")), dict(outcome="released"), dict(owner="core"),
                       dict(job="other"), dict(revision="a"*40)):
            self.assertFalse(ok(**change))
        for flag in T.FLAGS:
            self.assertFalse(ok(command=CMD.lower().replace(flag, flag+"x")))
        for flag in ("-game", "-nullrhi", "-ExecCmds=Shot", "-CoastShots", "-fps=30", "-FrameAudit",
                     "-BankVersion=7", "-MeadowNativeLOD", "-FieldCamera", "-DiscoveryKeys -DiscoveryKeys"):
            self.assertFalse(ok(command=CMD+" "+flag))

    def test_four_legs_and_return(self):
        walk, survey = T.Walk(2., 0., 0.), T.Census()
        x, legs = 0., []
        still, tile = entry("steady", 1), entry()
        survey.sample([still, tile])
        for i in range(1440):
            back = i//360 % 2
            vx = -760 if back else 760
            x += vx/60
            tile = entry(str(i), radius=0.) if i % 720 == 540 else tile
            survey.sample([still] if 180 <= i % 720 < 540 else [tile, still])
            leg = walk.advance(2+(i+1)/60, x, 0., vx, 2., -180*back, 180*back, 90., True, True)
            if leg:
                legs.append(leg["tick"])
        self.assertEqual(legs, [360, 720, 1080, 1440])
        survey.validate()
        self.assertEqual((survey.exact, survey.returned, survey.returned_plants), (2, 2, 306))
        self.assertEqual(survey.report()["max_plants"], 153)
        self.assertGreater(survey.pending_bounds, 0)

    def test_replacement_and_changed_returns(self):
        still = entry("still", 1)
        for change in (dict(seed=2), dict(count=152), dict(reverse=True), dict(dz=1.e-12)):
            survey = T.Census()
            survey.sample([still, entry()])
            survey.sample([still, entry("replacement")])
            self.assertEqual((survey.returned, survey.replaced), (0, 1))
            survey.sample([still])
            survey.sample([still, entry("back", **change)])
            self.assertEqual((survey.exact, survey.returned, survey.changed), (0, 1, 1))

    def test_invalid_snapshots_and_drift(self):
        for entries in ([], [entry(), entry("duplicate")], [entry(count=0)], [entry(count=257)],
                        [entry(dz=float("nan"))], [entry(radius=float("inf"))]):
            with self.assertRaises(T.SurveyError):
                T.Census().sample(entries)
        survey = T.Census()
        survey.sample([entry()])
        with self.assertRaises(T.SurveyError):
            survey.sample([entry(seed=2)])

    def test_clock_grounding_heading_and_speed(self):
        for bad in (dict(now=1/30), dict(now=0), dict(y=101.), dict(error=-31.), dict(control=180.),
                    dict(fov=float("nan")), dict(grounded=False), dict(camera=25.), dict(sprint=False)):
            walk = T.Walk(0., 0., 0.)
            with self.assertRaises(T.SurveyError):
                for i in range(1, 361):
                    walk.advance(**(dict(now=i/60, x=i*760/60, y=0., vx=760., error=1., control=0.,
                                         camera=0., fov=90., grounded=True, sprint=True) | bad))

    def test_player_handoff_and_existing_pie(self):
        u, level, editor, player = MagicMock(), MagicMock(), MagicMock(), MagicMock(ROOT=ROOT)
        u.get_editor_subsystem.side_effect = [level, editor, level, editor]
        u.SystemLibrary.get_command_line.return_value = CMD
        level.is_in_play_in_editor.side_effect = [True, False, True, False]
        editor.get_game_world.return_value = None
        editor.get_editor_world.return_value.get_path_name.return_value = T.MAP+".L_Windward"
        island = MagicMock()
        island.get_editor_property.return_value = 7
        u.GameplayStatics.get_all_actors_of_class.return_value = [island]
        player.player_launched.side_effect = [False, True, False]
        with patch.dict(sys.modules, unreal=u, GenesisPlayer=player), \
                patch.object(T, 'os', Obj(environ=ENV, path=os.path, getpid=os.getpid, getppid=os.getppid)), \
                patch.object(T, "source_token", return_value="d"*64), \
                patch.object(T.time, "time", return_value=22.), patch.object(Path, "is_file", return_value=False), \
                patch.object(Path, "open", side_effect=lambda *_: BytesIO(json.dumps(RECORD).encode())):
            with self.assertRaisesRegex(T.SurveyError, "existing-session"):
                T.run()
            level.editor_request_begin_play_with_settings.assert_not_called()
            T.run()
            settings = level.get_play_settings.return_value
            level.editor_request_begin_play_with_settings.assert_called_once_with(settings)
            self.assertEqual(dict(c.args for c in settings.set_editor_property.call_args_list),
                             dict(play_net_mode=u.PlayNetMode.PIE_STANDALONE, run_under_one_process=True,
                                  play_number_of_clients=1, launch_separate_server=False))
            tick = u.register_slate_post_tick_callback.call_args.args[0]
            tick(0.)
            tick(0.)
            level.editor_request_end_play.assert_called_once()
            u.SystemLibrary.execute_console_command.assert_not_called()
            alive = u.EditorPythonScripting.set_keep_python_script_alive
            self.assertEqual([c.args for c in alive.call_args_list], [(True,), (False,)])
            u.log.assert_called_with(T.PREFIX+"DEFER player")

    def test_lost_lease_releases_only_synthetic_keys(self):
        u, level, editor, player = MagicMock(), MagicMock(), MagicMock(), MagicMock(ROOT=ROOT)
        u.get_editor_subsystem.side_effect = [level, editor]
        u.SystemLibrary.get_command_line.return_value = CMD
        player.player_launched.return_value = False
        level.is_in_play_in_editor.side_effect = [False, True, False]
        world = object()
        editor.get_game_world.side_effect = [None, world]
        editor.get_editor_world.return_value.get_path_name.return_value = T.MAP+".L_Windward"
        u.EditorLevelLibrary.get_pie_worlds.return_value = [world]
        gs = u.GameplayStatics
        gs.get_time_seconds.return_value = 2.
        gs.get_current_level_name.return_value = "L_Windward"
        gs.get_player_controller.return_value = None
        pawn = gs.get_player_character.return_value
        pc = pawn.get_controller.return_value
        pc.get_view_target.return_value = pawn
        pc.get_editor_property.return_value = 760
        pc.is_input_key_down.return_value = False
        pc.local_walk_state.return_value = Obj(local=True, solo=True, ready=True, showcase=False, first_person=False, sprinting=False)
        pawn.get_actor_location.return_value.__sub__.return_value = point()
        island, terrain = MagicMock(), MagicMock()
        gs.get_all_actors_of_class.return_value = [island]
        recipe = dict(zip(("seed", "version", "radius", "relief"), T.RECIPE))
        props = dict(recipe=Obj(get_editor_property=recipe.get), grass=MagicMock(), world_id=MagicMock(),
                     meadow_range=48, new_world_version=7)
        terrain.get_owner.return_value = island
        terrain.get_attach_parent.return_value = island.root_component
        island.get_editor_property.side_effect = props.get
        _, b, box = entry()
        b.get_owner = lambda: island
        b.get_attach_parent = terrain.get_attach_parent
        b.get_path_name = lambda: "batch"
        b.is_visible = lambda: True
        b.get_editor_property = {"static_mesh": props["grass"], "instancing_random_seed": 12}.get
        u.SystemLibrary.get_component_bounds.return_value = box
        island.get_components_by_class.side_effect = [[terrain], [b]]
        stamps = iter((RECORD, RECORD, RECORD | dict(outcome="released")))
        with patch.dict(sys.modules, unreal=u, GenesisPlayer=player), \
                patch.object(T, 'os', Obj(environ=ENV, path=os.path, getpid=os.getpid, getppid=os.getppid)), \
                patch.object(T, "source_token", return_value="d"*64), \
                patch.object(T.time, "time", return_value=22.), patch.object(Path, "is_file", return_value=False), \
                patch.object(T.time, "monotonic", side_effect=[1., 2., 4., 5., 6.]), \
                patch.object(Path, "open", side_effect=lambda *_: BytesIO(json.dumps(next(stamps)).encode())):
            T.run()
            tick = u.register_slate_post_tick_callback.call_args.args[0]
            for _ in range(3):
                tick(0.)
            commands = [call.args[1] for call in u.SystemLibrary.execute_console_command.call_args_list]
            self.assertEqual(commands, ["Input.+key LeftShift", "Input.+key W", "Input.-key W", "Input.-key LeftShift"])
            u.log.assert_called_with(T.PREFIX+"FAIL lease")
            level.editor_request_end_play.assert_called_once()


if __name__ == "__main__":
    unittest.main()
