"""Offline source and fake-object checks for the uninstalled trial hook."""
import ast
from types import SimpleNamespace
import unittest

if __package__:
    from . import TrialHook as hook
else:
    import TrialHook as hook


OPTIONS = ("-unattended -CompanionTest -PairAudit -CreekPair -ExpectBalanced -PairedFace "
           "-WindDial -GustDisplay -RainAudit -FaceControls -SwellTest -MeadowAudit "
           "-WaymarkTest -csvGpuStats -csvCategories=GPUMem")
ROOT = "/Game/UnwrittenLands/Environment/"


class Object(SimpleNamespace):
    def get_editor_property(self, key):
        return getattr(self, key)

    def get_path_name(self):
        return ROOT + self.name + "." + self.name


class Master(Object):
    pass


class Instance(Object):
    pass


class Dynamic(Object):
    def get_scalar_parameter_value(self, key):
        return self.values.get(key, 0.)


class Fixture:
    def __init__(self, arm):
        self.arm = arm
        self.options = OPTIONS + " -SoilArm=" + arm
        self.log, self.assets = [], {}
        self.settings = {"sg.TextureQuality": 3, "sg.ResolutionQuality": 100, "r.Streaming.PoolSize": -1,
                         "r.DynamicRes.OperationMode": 0, "r.ScreenPercentage": 100, "r.AntiAliasingMethod": 4,
                         "r.VSync": 0, "t.MaxFPS": 0}
        base = arm.removesuffix("Faded")
        for name in (base, base+"Faded"):
            master = Master(name="M_"+name)
            self.assets[ROOT+master.name] = master
            self.assets[ROOT+"MI_"+name] = Instance(name="MI_"+name, parent=master)
        instance = self.assets[ROOT+"MI_"+arm]
        self.mid = Dynamic(parent=instance, values={"LoamRelief": 1., "SlateContrast": .53,
                                                    "GravelCover": .78, "SedimentVariety": 1.})
        self.surface = SimpleNamespace(get_material=lambda i: self.mid if i == 0 else None)
        self.island = Object(bank_material=self.assets[ROOT+"MI_"+base],
                             recipe=Object(seed=1166, radius=512., relief=84., version=3))
        system = SimpleNamespace(get_console_variable_int_value=self.settings.__getitem__,
                                 get_console_variable_float_value=self.settings.__getitem__)
        unreal = SimpleNamespace(Material=Master, MaterialInstanceConstant=Instance,
                                 MaterialInstanceDynamic=Dynamic, load_asset=self.assets.get,
                                 SystemLibrary=system, log=self.log.append)
        self.env = dict(u=unreal, scene_quality=lambda: [2]*5, player_launched=lambda: False)
        # Execute only the local helper string against stand-ins. Never import unreal.
        exec(hook.HELPERS, self.env)

    def start(self):
        self.env["prepare_soil"](self.options)

    def check(self, role="host", phase="join"):
        self.env["verify_soil"](self.island, self.surface, role, phase)


class HookChecks(unittest.TestCase):
    def test_exact_source_and_single_application(self):
        diff = hook.generate()
        self.assertEqual([line for line in diff.splitlines() if line.startswith("+++ ")],
                         ["+++ b/" + p for p in (hook.ISLAND, hook.PAIR)])
        for path in hook.BLOBS:
            text = (hook.ROOT / path).read_text(encoding="utf-8")
            changed = hook.transform(path, text)
            for other in (text+" ", changed):
                with self.assertRaises(ValueError):
                    hook.transform(path, other)
            if path == hook.PAIR:
                tree = ast.parse(changed)
                calls = [ast.unparse(node) for node in ast.walk(tree) if isinstance(node, ast.Call)
                         and isinstance(node.func, ast.Name) and node.func.id == "island_state"]
                self.assertCountEqual(calls, [f"island_state({r}, '{r}', '{p}')"
                                              for r in ("host", "peer") for p in ("join", "finish")])
                self.assertLess(changed.index("    prepare_soil(options)"), changed.index("level.editor_request_begin"))
                self.assertEqual(changed.count("set_editor_property("), text.count("set_editor_property("))
            else:
                self.assertLess(changed.index("auto* SoilMaterial="), changed.index("GENESIS_SOIL_BOUND"))
                self.assertLess(changed.index("GENESIS_SOIL_BOUND"), changed.index("GroundMesh->SetMaterial(0,"))
                self.assertLess(changed.index("GENESIS_SOIL_BOUND"), changed.index("GroundMesh->CreateDynamic"))
                for guard in ("WITH_EDITOR && UE_BUILD_DEVELOPMENT", "EWorldType::PIE", "NM_ListenServer",
                              "NM_Client", "L_Windward", "Recipe.Seed==1166", "!Bed.IsEmpty()"):
                    self.assertIn(guard, hook.NATIVE)
                self.assertNotIn("BankMaterial=", hook.NATIVE)

    def test_opt_in_and_symmetric_receipts(self):
        for arm in ("Loam", "LoamFaded", "StreamDeposits", "StreamDepositsFaded"):
            f = Fixture(arm)
            f.env["prepare_soil"](OPTIONS)
            self.assertFalse(f.env["soil_assets"])
            f.start()
            self.assertEqual(len(f.env["soil_assets"]), 2)
            expected = []
            for phase in ("join", "finish"):
                for role in ("host", "peer"):
                    f.check(role, phase)
                    expected.append(f"GENESIS_SOIL_ARM phase={phase} role={role} arm={arm} "
                                    f"mi=MI_{arm} master=M_{arm} verified=1")
                expected.append(f"GENESIS_SOIL_SETTINGS phase={phase} texture=3 resolution=100.000 pool=-1 "
                                "dyn=0 screen=100.000 aa=4 vsync=0 cap=0.000")
            self.assertEqual(f.log, expected)

    def test_flags_player_and_missing_assets(self):
        for extra in (" -SoilArm=Loam", " -CoastShots", " -NoCloudShadow", " -PairBalanced"):
            f = Fixture("Loam")
            f.options += extra
            with self.assertRaises(RuntimeError):
                f.start()
        for arm in ("Unknown", "Loam"):
            f = Fixture(arm)
            if arm == "Loam":
                del f.assets[ROOT+"MI_LoamFaded"]
            with self.assertRaises(RuntimeError):
                f.start()
        f = Fixture("Loam")
        f.env["player_launched"] = lambda: True
        with self.assertRaises(RuntimeError):
            f.start()

    def test_actual_component_parent_and_controls(self):
        f = Fixture("LoamFaded")
        f.start()
        f.check()
        f.mid.parent = f.island.bank_material
        with self.assertRaises(RuntimeError):
            f.check("peer")
        for field in ("LoamRelief", "SlateContrast", "GravelCover", "SedimentVariety"):
            f = Fixture("StreamDeposits")
            f.start()
            f.mid.values[field] = 0.
            with self.assertRaises(RuntimeError):
                f.check()

    def test_drift_fails_closed(self):
        f = Fixture("Loam")
        f.start()
        f.check("peer")
        f.settings["r.ScreenPercentage"] = 70
        with self.assertRaises(RuntimeError):
            f.check("peer", "finish")
        f.settings["r.DynamicRes.OperationMode"] = 2
        with self.assertRaises(RuntimeError):
            f.check("peer")
        f.island.recipe.version = 2
        with self.assertRaises(RuntimeError):
            f.check("host")


if __name__ == "__main__":
    unittest.main()
