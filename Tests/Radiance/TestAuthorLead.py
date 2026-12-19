"""Exercise the actual authoring script with an in-memory editor. Never launch UE."""
from pathlib import Path
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Radiance"))
import AuthorLead as lead


ARGS = "-unattended -NoSourceControl -RadianceLeadOutput=" + lead.OUTPUT


class Material:
    def __init__(self, path):
        self.path = path
        self.props = {"blend_mode": "opaque"}
        self.nodes = []
        self.offset = None

    def get_path_name(self):
        return self.path

    def get_editor_property(self, name):
        return self.props[name]

    def set_editor_property(self, name, value):
        self.props[name] = value


class Node:
    def __init__(self, kind):
        self.kind = kind
        self.pins = {}
        self.props = {}

    def set_editor_property(self, name, value):
        self.props[name] = value


def editor():
    u = Mock()
    u.SystemLibrary.get_command_line.return_value = ARGS
    u.SourceControl.is_enabled.return_value = False
    u.Paths.convert_relative_path_to_full.return_value = "test-content"
    u.Material = Material
    u.MaterialProperty = SimpleNamespace(MP_WORLD_POSITION_OFFSET="WPO")
    u.BlendMode = SimpleNamespace(BLEND_OPAQUE="opaque")
    u.LinearColor = lambda *rgba: rgba
    for kind in ("TextureCoordinate", "ComponentMask", "AppendVector", "Constant3Vector", "PreviousFrameSwitch"):
        setattr(u, "MaterialExpression" + kind, kind)
    assets = u.EditorAssetLibrary
    assets.does_asset_exist.return_value = False
    assets.load_asset.return_value = Material(lead.FINISH + ".M_FieldFinish")
    assets.save_loaded_asset.return_value = True
    tools = u.AssetToolsHelpers.get_asset_tools.return_value
    tools.duplicate_asset.return_value = Material(lead.OBJECT)
    edit = u.MaterialEditingLibrary

    def node(mat, kind, x, y):
        item = Node(kind)
        mat.nodes.append(item)
        return item

    def connect(src, output, dest, pin):
        dest.pins[pin] = src
        return output == ""

    def bind(src, output, prop):
        tools.duplicate_asset.return_value.offset = src
        return output == "" and prop == "WPO"

    def inputs(mat, expr):
        names = {"ComponentMask": ["Input"], "AppendVector": ["A", "B"],
                 "PreviousFrameSwitch": ["Current Frame", "Previous Frame"]}
        return [expr.pins[p] for p in names[expr.kind]]

    edit.create_material_expression.side_effect = node
    edit.connect_material_expressions.side_effect = connect
    edit.connect_material_property.side_effect = bind
    edit.get_inputs_for_material_expression.side_effect = inputs
    edit.get_material_property_input_node.side_effect = lambda mat, prop: mat.offset
    edit.recompile_material.return_value = []
    return u


@patch.object(Path, "exists", return_value=False)
class AuthorCase(unittest.TestCase):
    def test_previous_only_signed_delta_and_isolated_save(self, exists):
        u = editor()
        lead.author(u)
        assets = u.EditorAssetLibrary
        orig = assets.load_asset.return_value
        duplicate = u.AssetToolsHelpers.get_asset_tools.return_value.duplicate_asset
        duplicate.assert_called_once_with("M_LeadMotion", "/Game/UnwrittenLands/Radiance", orig)
        self.assertEqual((orig.nodes, orig.offset, orig.props), ([], None, {"blend_mode": "opaque"}))
        mat = duplicate.return_value
        assets.save_loaded_asset.assert_called_once_with(mat, False)
        self.assertEqual(mat.props["max_world_position_offset_displacement"], 0.)
        self.assertEqual(mat.offset.kind, "PreviousFrameSwitch")
        self.assertEqual(mat.offset.pins["Current Frame"].props["constant"][:3], (0., 0., 0.))
        previous = mat.offset.pins["Previous Frame"]
        self.assertEqual(previous.kind, "AppendVector")
        self.assertEqual(previous.pins["A"].props["coordinate_index"], 1)
        self.assertEqual(previous.pins["B"].props, dict(r=True, g=False, b=False, a=False))
        self.assertEqual(previous.pins["B"].pins["Input"].props["coordinate_index"], 2)
        u.log.assert_called_once_with("RADIANCE_LEAD_AUTHORED object=" + lead.OBJECT)

    def test_wrong_route_or_output_never_duplicates(self, exists):
        for cmd in ("-unattended", ARGS.replace("-unattended", ""), ARGS+" -nullrhi",
                    ARGS+" -game", ARGS+" -run=pythonscript", ARGS+" "+ARGS,
                    ARGS.replace(lead.OUTPUT, lead.FINISH), ARGS+"Extra", ARGS+".M_LeadMotion",
                    ARGS+" -radianceleadoutput=/Game/Other"):
            with self.subTest(cmd=cmd):
                u = editor()
                u.SystemLibrary.get_command_line.return_value = cmd
                with self.assertRaises(ValueError):
                    lead.author(u)
                u.AssetToolsHelpers.get_asset_tools.assert_not_called()
                u.EditorAssetLibrary.save_loaded_asset.assert_not_called()

    def test_protect_source_and_preexisting_destination(self, exists):
        for cause in ("package", "disk", "offset", "translucent", "auto-save", "same", "renamed"):
            with self.subTest(cause=cause):
                u = editor()
                exists.return_value = cause == "disk"
                assets = u.EditorAssetLibrary
                orig = assets.load_asset.return_value
                duplicate = u.AssetToolsHelpers.get_asset_tools.return_value.duplicate_asset
                assets.does_asset_exist.return_value = cause == "package"
                u.SourceControl.is_enabled.return_value = cause == "auto-save"
                if cause == "offset":
                    orig.offset = Node("Existing")
                if cause == "translucent":
                    orig.props["blend_mode"] = "translucent"
                if cause == "same":
                    duplicate.return_value = orig
                if cause == "renamed":
                    duplicate.return_value = Material(lead.OBJECT+"_1")
                with self.assertRaises((RuntimeError, FileExistsError)):
                    lead.author(u)
                u.MaterialEditingLibrary.create_material_expression.assert_not_called()
                assets.save_loaded_asset.assert_not_called()

    def test_bad_wiring_compilation_or_late_collision_prevents_save(self, exists):
        for cause in ("pin", "order", "compile", "collision"):
            with self.subTest(cause=cause):
                u = editor()
                edit = u.MaterialEditingLibrary
                if cause == "pin":
                    edit.connect_material_expressions.side_effect = lambda *args: False
                if cause == "order":
                    original = edit.get_inputs_for_material_expression.side_effect
                    edit.get_inputs_for_material_expression.side_effect = lambda *args: original(*args)[::-1]
                if cause == "compile":
                    edit.recompile_material.return_value = ["translator error"]
                if cause == "collision":
                    exists.side_effect = [False, False, True]
                with self.assertRaises(RuntimeError):
                    lead.author(u)
                u.EditorAssetLibrary.save_loaded_asset.assert_not_called()
                u.log.assert_not_called()


if __name__ == "__main__":
    unittest.main()
