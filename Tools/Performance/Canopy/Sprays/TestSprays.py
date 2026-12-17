"""Source-only regression fixtures. No editor, saved assets, compiler or GPU needed."""
import ast
from hashlib import sha256
import math
from struct import pack, unpack
from types import SimpleNamespace
import unittest

from . import CheckSurface, Dxil, Source, Sprays as s, Trial

COMMAND = ' '.join(Trial.REQUIRED)+' -ExecCmds="py Companion.py" -SpraysArm='


class SpraysTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base = Source.stock()

    def test_pins(self):
        a, b = self.base
        self.assertEqual(Source.diff("control"), "")
        self.assertEqual(s.candidate(a.replace("\n", "\r\n"), b, "control"), self.base)
        for args in [(a+" ", b, "wind"), (a, b[:-1], "spray"), (a, b, "unknown")]:
            with self.assertRaises(ValueError):
                s.candidate(*args)
        for expr in ("", "xx"):
            with self.assertRaises(ValueError):
                s.once(expr, "x", "")
        with self.assertRaises(ValueError):
            s.canonical("pointer", s.WIND_HASH)

    def test_full_paths(self):
        orig, motion = self.base
        for arm in s.ARMS:
            surface, wind = s.candidate(*self.base, arm)
            self.assertEqual(surface.count("fwidth("), 1)
            self.assertLess(surface.index("fwidth("), surface.index("[branch]"))
            if arm in ("spray", "both", "surface"):
                surface = s.once(surface, s.WEIGHTS+s.NEEDLE, "")
                key = "    float envelope ="
                surface = s.once(surface, key, s.WEIGHTS+key)
            if arm in ("bark", "both", "surface"):
                surface = s.once(surface, s.SHARP+s.BARK, "")
                key = "    float cut ="
                surface = s.once(surface, key, s.SHARP+key)
            self.assertEqual(surface, orig)
            if arm in ("wind", "both"):
                test = "[branch] if (windFade==0.) return float3(0.,0.,0.);\n"
                wind = s.once(wind, s.CENTRE+s.FADE+test, s.CENTRE)
                wind = s.once(wind, "return windFade*", s.FADE+"return windFade*")
            self.assertEqual(wind, motion)

    def test_needle_dye_and_independent_fades(self):
        self.assertIn("max(fine,group)==0.", s.NEEDLE)
        self.assertIn("float3(.77,.90,.86)", s.NEEDLE)
        self.assertIn(".23*x,0.,1.", s.NEEDLE)
        self.assertIn("min(silhouette,.19)", s.NEEDLE)
        positive = CheckSurface.generate()
        negative = CheckSurface.generate(True)
        self.assertNotEqual(positive, negative)
        self.assertNotIn("fwidth(", positive)
        self.assertEqual(positive.count("float3(.77f,.90f,.86f)"), negative.count("float3(.77f,.90f,.86f)")+1)

    def test_motion_limit(self):
        # Finite displacement arithmetic only. Reassociation, fused ops and
        # previous transforms in an actual material still require a GPU test.
        def single(v):
            return unpack("f", pack("f", v))[0]

        def fade(radius):
            t = max(0., min(1., single(single(radius-8500.)/5000.)))
            return single(1.-single(single(t*t)*single(3.-single(2.*t))))

        self.assertEqual(fade(8500.), 1.)
        self.assertEqual(fade(11000.), .5)
        self.assertEqual(fade(13500.), 0.)
        self.assertGreater(fade(13499.), 0.)
        for radius in [0., 8500., 9500., 13500., 14500., 99999.] + [13500.-i/1024 for i in range(2048)]:
            weight = fade(radius)
            for vec in ((0., 0., 0.), (-235., 41., 9.), (30., -32., 3.), (180., 260., -10.)):
                limit = min(1., single(235./max(.001, single(math.hypot(*vec)))))
                expected = [single(single(x*weight)*limit) for x in vec]
                if weight == 0.:
                    self.assertEqual(expected, [0., 0., 0.])
                elif any(vec):
                    self.assertTrue(any(expected))

    def test_compiler_shape(self):
        code = """define void @main() {
  %4 = fcmp fast oeq float %3, 0.000000e+00
  br i1 %4, label %6, label %5, !dx.controlflow.hints !10
; <label>:5
  %7 = lshr i32 %2, 8
  br label %6
; <label>:6
  ret void
}
"""
        def inspect(text):
            return Dxil.paths(Dxil.blocks(text), "wind", "wind")
        self.assertEqual(inspect(code), {"motion_full": dict(lines=5, shifts=1),
                                        "motion_faded": dict(lines=3, shifts=0)})
        for a, b in [("oeq", "olt"), ("0.000", "1.000"), ("br label %6", "br label %5"),
                     ("label %5,", "label %9,"), ("label %5,", "label %6,"),
                     ("ret void", "switch i32"), ("<label>:5", "<label>:6")]:
            with self.assertRaises(ValueError):
                inspect(code.replace(a, b))
        with self.assertRaises(ValueError):
            Dxil.paths(Dxil.blocks(code), "wind", "control")

    def test_trial_patch(self):
        original = (Source.ROOT/Trial.HOOK).read_text(encoding="utf8")
        result = Trial.patched(original)
        if "GENESIS_FOAM_LENS" in original:
            self.assertIn('get_vector_parameter_value("RiverMouth").b', result)
            self.assertIn('get_scalar_parameter_value("OutletFoamJoin")', result)
            self.assertLess(result.index("GENESIS_FOAM_LENS"), result.index("GENESIS_JET_LENS"))
        if "GENESIS_JET_LENS" in original:
            def lens(text):
                node, = (n for n in ast.walk(ast.parse(text)) if isinstance(n, ast.FunctionDef)
                         and n.name == "check_creek_lenses")
                return ast.get_source_segment(text, node)
            self.assertIn("GENESIS_JET_LENS", lens(original))
            self.assertEqual(lens(original), lens(result))
        version = 5 if "-OutletSaved" in original else 4
        self.assertIn(f"player_launched, version={version})", result)
        self.assertLess(result.index('fir_test.verify(u, sprays, host, peer, "join")'), result.index("GENESIS_PAIR joined"))
        stop = 'u.SystemLibrary.execute_console_command(host,"CsvProfile STOP",local.get_controller())'
        check = 'fir_test.verify(u, sprays, host, peer, "finish")'
        self.assertEqual(result.count(check), 1)
        self.assertIn(stop+'\n                if sprays:\n                    '+check, result)
        if "steady_grass =" in original:
            self.assertLess(result.index("Isolate the fir experiment"), result.index("steady_grass ="))
            self.assertEqual(result.count("CsvProfile STOP"), 2)
            self.assertIn('GENESIS_MEADOW_STEADY PASS wind=17.709 restored', result)
        self.assertLess(result.index("fir_test.prepare"), result.index("level.editor_request_begin_play"))
        if "-SettlePair" in original:
            start = '            if pair_audit and not steady_grass and "-SettlePair"'
            stop = "            pc.toggle_view()"
            callback = original[original.index(start):original.index(stop, original.index(start))]
            self.assertIn("GENESIS_PAIR settled callbacks=2", callback)
            self.assertIn(callback, result)
            self.assertLess(result.index('"-settlepair"'), result.index("steady_grass ="))
        for control in ('if "-FieldGrassControl"', 'if "-GlintControl"', 'grass_pulse = "-MeadowPulse"'):
            if control in original:
                self.assertLess(result.index("Isolate the fir experiment"), result.index(control))
        self.assertEqual(original.count("if player_launched():"), result.count("if player_launched():"))
        with self.assertRaises(ValueError):
            Trial.patched(original+"\n")

    def test_072_073_companion_v5(self):
        # Reconstruct the other reviewed text in memory. Neither the hook
        # nor its pin check rewrites or normalizes version lists at runtime.
        original = (Source.ROOT/Trial.HOOK).read_text(encoding="utf8")
        old = original.replace("in (2,3,4,5,6):", "in (2,3,4,5):").replace("in (3,4,5,6):", "in (3,4,5):")

        def extend(text):
            return text.replace("in (2,3,4,5):", "in (2,3,4,5,6):").replace("in (3,4,5):", "in (3,4,5,6):")

        new = extend(old)
        self.assertIn(original, (old, new))
        self.assertEqual(sha256(old.encode()).hexdigest(),
                         "12494f39f899d9aca3aa0b9d81a8b7eab253b7a256a7a2756b6b3546c00d2241")
        self.assertEqual(sha256(new.encode()).hexdigest(),
                         "f57a1b1ffcbf29c53afda9a7357ed4e64daba17fcca1df4469fb7a9383cff5c4")
        before, after = Trial.patched(old), Trial.patched(new)
        self.assertEqual(after, extend(before))
        self.assertEqual(after.count("fir_test.prepare(u, options, player_launched, version=5)"), 1)
        for altered in (new.replace("in (2,3,4,5,6):", "in (2,3,4,5):", 1),
                        new.replace("in (3,4,5,6):", "in (3,4,5,6,7):"), old+"\n"):
            with self.assertRaises(ValueError):
                Trial.patched(altered)

    def test_selectors(self):
        for arm in s.ARMS:
            self.assertEqual(Trial.selection(COMMAND+arm), arm)
        bad = COMMAND+"both"
        for val in (bad+" -OutletSaved", bad+" -ClassicCoast", bad+" -StoneAudit", bad+" -RingAgeTrial",
                    bad+" -RootAudit", bad+" -LegAudit", bad+" -RockSprayAudit", bad+" -SteeringAudit",
                    bad+" -FieldGrassControl", bad+" -Other=-fieldgrasscontrol", bad+" -MeadowChance",
                    bad+" -MeadowNativeLOD", bad+" -MeadowWork", bad+" -MeadowPace",
                    bad+" -MeadowPulse", bad+" -SteadyMeadow", bad+" -ReverseMeadow",
                    bad+" -SettlePair", bad+" -Other=-settlepair", bad+" -PairTrace", bad+" -ClassicWalker",
                    bad+" -FacetSaved", bad+" -CloudMips", bad+" -spraysArm=wind", bad.replace("-unattended", "-game"),
                    bad+" -CreekLensPair", bad+" -ReachAudit", bad+" -OpaqueTrial",
                    bad+" -csvCategories=GPUMem,VSM", bad+" -ExecCmds=quit", bad.replace("py ", "run "),
                    bad.replace("SpraysArm", "spraysArm"), bad+"x"):
            with self.assertRaises(ValueError):
                Trial.selection(val)
        with self.assertRaises(ValueError):
            Trial.prepare(None, bad, lambda: True)
        with self.assertRaises(ValueError):
            Trial.derive(None, "both", lambda: True)

    def test_mixed_worlds(self):
        class Properties(SimpleNamespace):
            def get_editor_property(self, name):
                return getattr(self, name)

        class Dynamic(Properties):
            pass

        mesh, instance = object(), object()
        live = Dynamic(parent=instance)
        batch = Properties(static_mesh=mesh, get_instance_count=lambda: 7342, get_material=lambda i: live)
        island = Properties(recipe=Properties(version=4), spruce=mesh, spruce_override=instance,
                            canopy_motion_distance=145., get_components_by_class=lambda _: [batch])
        receipts = []
        u = SimpleNamespace(GameplayStatics=SimpleNamespace(get_all_actors_of_class=lambda w, _: [w]),
                            Island=object, HierarchicalInstancedStaticMeshComponent=object,
                            MaterialInstanceDynamic=Dynamic, log=receipts.append)
        host = Properties(**vars(island))
        host.tag = "host"
        trial = ("spray", mesh, instance, 4)
        Trial.verify(u, trial, host, island, "join")
        for key, wrong in (("spruce_override", object()), ("canopy_motion_distance", 0.), ("spruce", object()),
                           ("recipe", Properties(version=3)), ("get_components_by_class", lambda _: [batch, batch])):
            value = getattr(island, key)
            setattr(island, key, wrong)
            with self.assertRaises(ValueError):
                Trial.verify(u, trial, host, island, "finish")
            setattr(island, key, value)
        live.parent = object()
        with self.assertRaises(ValueError):
            Trial.verify(u, trial, host, island, "finish")
        self.assertEqual(receipts, ["GENESIS_SPRAYS join arm=spray worlds=2 firs_each=7342 authored_m=145"])
        live.parent = instance
        outlet = ("spray", mesh, instance, 5)
        island.recipe.version = 5
        with self.assertRaises(ValueError):
            Trial.verify(u, outlet, host, island, "join")
        batch.get_instance_count = lambda: 7357
        Trial.verify(u, outlet, host, island, "finish")
        self.assertEqual(receipts[-1], "GENESIS_SPRAYS finish arm=spray worlds=2 firs_each=7357 authored_m=145")
        host.recipe = Properties(version=6)
        with self.assertRaises(ValueError):
            Trial.verify(u, outlet, host, island, "join")
        with self.assertRaises(ValueError):
            Trial.island(u, host, mesh, instance, 6)
        host.recipe = Properties(version=4)
        with self.assertRaises(ValueError):
            Trial.verify(u, outlet, host, island, "finish")
