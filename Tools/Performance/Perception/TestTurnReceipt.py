"""Synthetic end-to-end callback and released receipt. Never start an editor."""
from io import BytesIO
import json
import os
from pathlib import Path
import sys
from types import SimpleNamespace as Obj
import unittest
from unittest.mock import patch

from . import TurnReceipt as R, TurnSurvey as T
from .TestTurnSurvey import CMD, ENV, RECORD, ROOT, entry, point

REV = RECORD["revision"]
DONE = RECORD | dict(outcome="released", finished=52., heartbeat=52.1, expires=202.1,
                     contended=False, code=0, childCode=0)
PREFIX = "[2026.12.17-22.00.01:111][  1]"


class Position(Obj):
    def __sub__(self, other):
        return self


def run_mock(sticky=False, extra_world=False, wrong_recipe=False, wrong_root=False, lens_mode=False, track=False,
             work=False, proof=False, demand=None):
    """Run the actual Slate callback across all four legs using one fake PIE world."""
    records, pressed = [], set()
    f = Obj(i=0, pitch=0, yaw=0, playing=False, alive=False)
    state = Obj(local=True, solo=True, ready=True, showcase=False, first_person=False, sprinting=False)
    world = object()
    pos = Position(x=0., y=0., z=1.)
    pawn = Obj(get_actor_location=lambda: pos, get_controller=lambda: pc,
               get_control_rotation=lambda: f, get_velocity=lambda: point(f.speed),
               character_movement=Obj(is_moving_on_ground=lambda: True),
               capsule_component=Obj(get_scaled_capsule_half_height=lambda: 1.))
    pc = Obj(local_walk_state=lambda: state, get_view_target=lambda: pawn, get_editor_property=lambda k: 760,
             set_control_rotation=lambda r: setattr(f, "yaw", r.yaw), is_input_key_down=lambda k: k.name in pressed)
    lens = Obj(get_camera_location=lambda: point(-325.), get_camera_rotation=lambda: f, get_fov_angle=lambda: 90.)
    root, grass = object(), Obj(get_path_name=lambda: "mesh")
    recipe = dict(zip(("seed", "version", "radius", "relief"), T.RECIPE))
    if wrong_recipe:
        recipe["version"] = 5
    props = dict(new_world_version=7, world_id=Obj(export_text=lambda: "private"), meadow_range=48,
                 grass=grass, recipe=Obj(get_editor_property=recipe.get))
    terrain = Obj(get_owner=lambda: island, get_attach_parent=lambda: root, get_path_name=lambda: "ground")
    def component(name, x):
        _, batch, box = entry(name, x, count=1)
        batch.get_owner = lambda: island
        batch.get_attach_parent = lambda: terrain if wrong_root else root
        batch.get_editor_property = dict(static_mesh=grass, instancing_random_seed=13).get
        batch.is_visible = lambda: True
        batch.get_path_name = lambda: name
        batch.box = box
        return batch

    steady, tile = component("stay", 1), component("tile", -1)
    def components(kind):
        if kind == "terrain":
            return [terrain]
        if demand is not None:
            return [steady, tile] if demand(f.i) else [steady]
        return [steady] if 180 <= f.i % 720 < 540 else [steady, tile]

    island = Obj(root_component=root, get_editor_property=props.get, get_components_by_class=components,
                 get_actor_transform=lambda: Obj(export_text=lambda: "pose"), get_actor_location=point,
                 sample_environment=lambda _: Obj(valid=True, floor_z=0.))
    def key():
        k = Obj()
        k.set_editor_property = lambda _, name: setattr(k, "name", name)
        return k

    def send(_, command, controller):
        name = command.split()[-1]
        if "+" in command:
            pressed.add(name)
        elif not sticky:
            pressed.remove(name)

    editor = Obj(get_game_world=lambda: world if f.playing else None,
                 get_editor_world=lambda: Obj(get_path_name=lambda: T.MAP+".L_Windward"))
    level = Obj(is_in_play_in_editor=lambda: f.playing,
                get_play_settings=lambda: Obj(set_editor_property=lambda *args: None),
                editor_request_begin_play_with_settings=lambda _: setattr(f, "playing", True),
                editor_request_end_play=lambda: setattr(f, "playing", False))
    gs = Obj(get_current_level_name=lambda *args: "L_Windward", get_time_seconds=lambda w: 2+f.i/60,
             get_player_character=lambda *args: pawn, get_player_controller=lambda *args: None,
             get_all_actors_of_class=lambda *args: [island], get_player_camera_manager=lambda *args: lens)
    u = Obj(LevelEditorSubsystem=level, UnrealEditorSubsystem=editor, get_editor_subsystem=lambda s: s,
            GameplayStatics=gs, Rotator=Obj, Key=key, Island="island", GenesisTerrain="terrain",
            HierarchicalInstancedStaticMeshComponent="batch", PlayNetMode=Obj(PIE_STANDALONE=0),
            SystemLibrary=Obj(get_command_line=lambda: CMD, execute_console_command=send,
                              get_component_bounds=lambda b: b.box),
            EditorLevelLibrary=Obj(get_pie_worlds=lambda include: [world, object()] if include and extra_world
                                   else [world]),
            EditorPythonScripting=Obj(set_keep_python_script_alive=lambda yes: setattr(f, "alive", yes)),
            register_slate_post_tick_callback=lambda tick: setattr(f, "tick", tick),
            unregister_slate_post_tick_callback=lambda _: None, log=records.append)
    if lens_mode:
        def screen(_, p, relative):
            sign = 1 if f.yaw == 0 else -1
            depth = p.x-lens.get_camera_location().x
            return point(500+500*p.y/depth, 400-sign*500*p.z/depth)
        pc.get_viewport_size = lambda: (1000,800)
        u.Vector = point
        gs.project_world_to_screen = screen
        flags = " -TurnLens"+(" -TurnTrack" if track else "")+(" -TurnWork" if work else "")
        if proof:
            flags += " -TurnProof"
        if demand is not None:
            flags += " -TurnDemand"
        u.SystemLibrary.get_command_line = lambda: CMD+flags
        if track:
            lens.get_camera_location = lambda: point(pos.x+(-325. if f.yaw == 0 else 325.))
            island.get_actor_transform = lambda: Obj(export_text=lambda: "pose", translation=point(),
                                                     rotation=Obj(x=0., y=0., z=0., w=1.), scale3d=point(1,1,1))
        root_path = "/Game/UnwrittenLands/Environment/"
        grass.get_path_name = lambda: root_path+"SM_Marram.SM_Marram"
        props.update(grass_wind_clearance=43., grass_override=Obj(
            get_path_name=lambda: root_path+"M_StoneGrass.M_StoneGrass"))
    source = T.source_token(T.__file__)
    player = Obj(ROOT=ROOT, player_launched=lambda: False)
    with patch.dict(sys.modules, unreal=u, GenesisPlayer=player), \
            patch.object(T, "os", Obj(environ=ENV, path=os.path, getpid=os.getpid, getppid=os.getppid)), \
            patch.object(T, "source_token", return_value=source), patch.object(T.time, "time", return_value=22.), \
            patch.object(Path, "is_file", return_value=False), \
            patch.object(Path, "open", side_effect=lambda *_: BytesIO(json.dumps(RECORD).encode())):
        T.run()
        for i in range(T.TOTAL+12):
            f.i = i
            f.speed = 760 if f.yaw == 0 else -760
            if i:
                pos.x += f.speed/60
            state.sprinting = "LeftShift" in pressed
            f.tick(1/60)
            if not f.alive:
                break
    if f.alive or f.playing:
        raise AssertionError("mock PIE did not shut down")
    return records


def log(rows, lens_mode=False, track=False):
    return "\n".join([
        "LogInit: Command Line: "+CMD+(" -TurnLens" if lens_mode else "")+(" -TurnTrack" if track else ""),
        "LogPlayLevel: Creating play world package: "+R.PIE,
        "LogWorld: Bringing World "+R.PIE,
        PREFIX+"LogTemp: Display: GENESIS_ISLAND digest=84a44bd3 vertices=66049 sample_ms=10",
        "PIE: Play in editor total start time 1.0",
        *(PREFIX+"LogPython: "+r for r in rows[:-1]),
        "LogWorld: BeginTearingDown for "+R.PIE,
        PREFIX+"LogPython: "+rows[-1],
        "LogExit: Exiting.", "Log file closed, 123", ""])


class TestReceipt(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows = run_mock()
        cls.text = log(cls.rows)

    def test_complete(self):
        out = R.parse(self.text, DONE, REV)
        self.assertEqual(out["release_ticks"], 1)
        self.assertEqual(out["populated_batches"]["samples"], 1441)
        self.assertEqual(out["populated_batches"]["exact"], 2)
        for private in ("private", "lease", "source", "TurnSurvey.py", REV):
            self.assertNotIn(private+'"', json.dumps(out))

    def test_sticky_release_and_hidden_server(self):
        self.assertEqual(run_mock(sticky=True)[-1], T.PREFIX+"FAIL release-timeout")
        self.assertEqual(run_mock(extra_world=True)[-1], T.PREFIX+"FAIL multiple-players")

    def test_mixed_island_and_batch_parent(self):
        self.assertEqual(run_mock(wrong_recipe=True)[-1], T.PREFIX+"FAIL world-or-speed")
        self.assertEqual(run_mock(wrong_root=True)[-1], T.PREFIX+"FAIL owner")

    def test_legacy_explicit_only(self):
        older = self.text.replace('"version": 7', '"version": 5').replace("84a44bd3", "84252641")
        older = older.replace("-TurnSurvey", "-TurnSurvey -TurnLegacy5")
        self.assertEqual(R.parse(older, DONE, REV, True)["version"], 5)
        for text, arm in ((older, False), (self.text, True), (older.replace(" -TurnLegacy5", ""), True)):
            with self.assertRaises(ValueError):
                R.parse(text, DONE, REV, arm)

    def test_lease_binding(self):
        for bad in (dict(code=75), dict(childCode=1), dict(contended=True), dict(code=False), dict(pid=0),
                    dict(outcome="running"), dict(revision="e"*40), dict(finished=100), dict(started=11.)):
            with self.assertRaises(ValueError):
                R.parse(self.text, DONE | bad, REV)

    def test_scenario_integrity(self):
        for old, new in (("84a44bd3", "84252641"), (R.PIE, "other"), ("LogPython:", "LogTemp:"),
                         ("-MeadowAudit", "-MeadowAudit -CoastShots"), ("LogExit: Exiting.", "GENESIS_REVIEW YIELD"),
                         (" -DiscoveryKeys", ""),
                         ("Log file closed,", "open"), ("GENESIS_TURN PASS", "GENESIS_TURN FAIL"),
                         ('"version": 7', '"version": 6'), ('"leg": 2', '"leg": 3'), ('"shift": false', '"shift": true'),
                         ('"fov": 90.0', '"fov": NaN'), ('"unknown_bounds": 0', '"unknown_bounds": 77777777'),
                         ('"returns": 2', '"returns": 4'), ('"w": false', '"w": true, "w": false'),
                         ('"lease": "', '"lease": "other'), ('"source": "', '"source": "other')):
            self.assertIn(old, self.text)
            with self.subTest(old=old), self.assertRaises(ValueError):
                R.parse(self.text.replace(old, new, 1), DONE, REV)
        for text in (self.text+"late", log(self.rows[:-2]+["GENESIS_TURN PASS"]),
                     log(self.rows[:2]+self.rows[1:]), log(self.rows[:-3]+self.rows[-3:][::-1])):
            with self.assertRaises(ValueError):
                R.parse(text, DONE, REV)

    def test_bounded_inputs(self):
        def data(raw):
            return Obj(open=lambda _: BytesIO(raw))
        good = data(json.dumps(DONE).encode())
        self.assertEqual(R.read(data(self.text.encode()), good, REV)["version"], 7)
        with self.assertRaises(ValueError):
            R.read(data(b"x"*(R.LIMIT+1)), good, REV)
        with self.assertRaises(ValueError):
            R.read(data(self.text.encode()), data(b"x"*4097), REV)
        with self.assertRaises(ValueError):
            R.read(data(self.text.encode()), data(b'{"childCode": 75,'+json.dumps(DONE).encode()[1:]), REV)


if __name__ == "__main__":
    unittest.main()
