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
        source, rise = Rings.stock()
        directory = "/Game/UnwrittenLands/Environment"

        def material(name):
            pin = Pin(source)
            return SimpleNamespace(color=pin, specular=pin, offset=Pin(rise),
                                   get_path_name=lambda: directory+"/"+name+"."+name)

        for case in ("exists", "base-path", "edited", "missing", "alias", "wrong-path",
                     "shared", "unwired", "rise", "success"):
            with self.subTest(case=case):
                base = material("Other" if case == "base-path" else "M_CreekFacets")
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
                api.does_asset_exist.return_value = case == "exists"
                api.load_asset.return_value = base
                api.duplicate_asset.return_value = {"alias": base, "missing": None}.get(case, trial)
                check = Mock()
                props = SimpleNamespace(MP_BASE_COLOR="color", MP_SPECULAR="specular", MP_WORLD_POSITION_OFFSET="offset")
                modules = {
                    "unreal": SimpleNamespace(MaterialProperty=props),
                    "CoastMaterials": SimpleNamespace(ROOT=directory, MEL=SimpleNamespace(get_material_property_input_node=getattr)),
                    "Spindrift": SimpleNamespace(assets=api, tools=api, finish=api.finish),
                    "Performance.Ocean.Rings.Rings": SimpleNamespace(ASSET=Rings.ASSET, ROOT=Rings.ROOT, stock=lambda: (source, rise),
                                                                   variant=Rings.variant, verify_binary=check),
                }
                with patch.dict("sys.modules", modules):
                    if case == "success":
                        exec(Trial.authoring("age"), {})
                        api.finish.assert_called_once_with(trial)
                        self.assertEqual(trial.color.code, Rings.variant(source, "age"))
                        self.assertEqual(trial.color.edits, ["code"])
                    else:
                        with self.assertRaises(RuntimeError):
                            exec(Trial.authoring("age"), {})
                        api.finish.assert_not_called()
                        self.assertFalse(trial.color.edits)
                check.assert_called_once_with(Rings.ROOT/Rings.ASSET)
                if case in ("exists", "base-path", "edited"):
                    api.duplicate_asset.assert_not_called()
                self.assertFalse(base.color.edits or base.offset.edits or trial.offset.edits)
