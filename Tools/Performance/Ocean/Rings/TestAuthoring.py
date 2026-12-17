"""Execute only the generated snippet against fake modules and in-memory pins."""
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

from . import Rings, Trial


class Pin:
    def __init__(self, text):
        self.code = text
        self.edits = []

    def get_editor_property(self, name):
        return getattr(self, name)

    def set_editor_property(self, name, value):
        self.edits.append(name)
        setattr(self, name, value)


class AuthorTest(unittest.TestCase):
    def test_duplicate_only(self):
        self.exercise(False)
        self.exercise(True)
        self.exercise(True, True)
        self.exercise(True, True, True)

    def exercise(self, outlet, blend=False, runoff=False):
        source, rise = Rings.stock()
        base_name = "M_RiverOutlet" if outlet else "M_CreekFacets"
        if outlet:
            rise += "// synthetic outlet"
        directory = "/Game/UnwrittenLands/Environment"

        def material(name):
            pin = Pin(source)
            return SimpleNamespace(color=pin, specular=pin, offset=Pin(rise),
                                   get_path_name=lambda: directory+"/"+name+"."+name)

        cases = ("exists", "changed", "base-path", "edited", "missing", "alias", "wrong-path",
                 "shared", "unwired", "rise", "success")
        if blend:
            cases += ("stale-base", "stale-copy")
        for case in cases:
            with self.subTest(case=case, outlet=outlet, blend=blend, runoff=runoff):
                base = material("Other" if case == "base-path" else base_name)
                trial = material("Other" if case == "wrong-path" else Trial.NAMES["age"])
                if case == "shared":
                    trial.color = trial.specular = base.color
                if case == "unwired":
                    trial.specular = None
                if case == "edited":
                    base.color.code += " "
                if case == "rise":
                    trial.offset.code += " "
                api = Mock()
                api.does_asset_exist.side_effect = [case == "exists", outlet != (case == "changed")]
                api.load_asset.return_value = base
                api.duplicate_asset.return_value = {"alias": base, "missing": None}.get(case, trial)
                check = Mock()
                def scalar(mat, key):
                    if case == "stale-base" and mat is base and key == "OutletGradeBlend":
                        return float("nan")
                    if case == "stale-copy" and mat is trial and key == "OutletGlossBlend":
                        return 0.
                    return Rings.DEFAULTS[key]
                mel = SimpleNamespace(get_material_property_input_node=getattr,
                                      get_material_default_scalar_parameter_value=scalar)
                props = SimpleNamespace(MP_BASE_COLOR="color", MP_SPECULAR="specular", MP_WORLD_POSITION_OFFSET="offset")
                modules = {
                    "unreal": SimpleNamespace(MaterialProperty=props),
                    "CoastMaterials": SimpleNamespace(ROOT=directory, MEL=mel),
                    "Spindrift": SimpleNamespace(assets=api, tools=api, finish=api.finish),
                    "Performance.Ocean.Rings.Rings": SimpleNamespace(
                        ASSET=Rings.ASSET, OUTLET=Rings.OUTLET, ROOT=Rings.ROOT, DEFAULTS=Rings.DEFAULTS,
                        stock=Mock(return_value=(source, rise)), variant=Rings.variant, verify_binary=check),
                }
                with patch.dict("sys.modules", modules):
                    if case == "success":
                        exec(Trial.authoring("age", outlet=outlet, blend=blend, runoff=runoff), {})
                        api.finish.assert_called_once_with(trial)
                        self.assertEqual(trial.color.code, Rings.variant(source, "age"))
                        self.assertEqual(trial.color.edits, ["code"])
                    else:
                        with self.assertRaises(RuntimeError):
                            exec(Trial.authoring("age", outlet=outlet, blend=blend, runoff=runoff), {})
                        api.finish.assert_not_called()
                        self.assertFalse(trial.color.edits)
                check.assert_called_once_with(Rings.ROOT/(Rings.OUTLET if outlet else Rings.ASSET),
                                              outlet=outlet, blend=blend, runoff=runoff)
                modules["Performance.Ocean.Rings.Rings"].stock.assert_called_once_with(
                    outlet=outlet, blend=blend, runoff=runoff)
                if case in ("exists", "changed", "base-path", "edited", "stale-base"):
                    api.duplicate_asset.assert_not_called()
                self.assertFalse(base.color.edits or base.offset.edits or trial.offset.edits)
