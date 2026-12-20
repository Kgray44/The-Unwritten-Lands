"""Run the isolated cape author against the same in-memory editor as the lead."""
import os
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
from TestAuthorLead import editor, Material, Node
import AuthorCape as cape

ARGS = "-unattended -NoSourceControl -RenderOffscreen -RadianceCapeOutput=" + cape.OUTPUT
PINS = ("MP_BASE_COLOR","MP_ROUGHNESS","MP_METALLIC","MP_SPECULAR")


def cloak():
    u = editor()
    u.SystemLibrary.get_command_line.return_value = ARGS
    for pin in PINS:
        setattr(u.MaterialProperty,pin,pin)
    source = u.EditorAssetLibrary.load_asset.return_value = Material(cape.WOOL+".M_SaltWool")
    duplicate = u.AssetToolsHelpers.get_asset_tools.return_value.duplicate_asset
    trial = duplicate.return_value = Material(cape.OBJECT)
    for mat in (source, trial):
        mat.props["two_sided"] = True
        mat.surface = {pin:Node(pin) for pin in PINS}
    u.MaterialEditingLibrary.get_material_property_input_node.side_effect = (
        lambda mat,pin: mat.offset if pin=="WPO" else mat.surface[pin])
    return u, source, trial, duplicate


class CapeCase(unittest.TestCase):
    def setUp(self):
        for mock in (patch.dict(os.environ, {"UNWRITTEN_REVIEW_YIELD":""}),
                     patch.object(Path,"read_bytes",return_value=b"test"),
                     patch.object(Path,"exists",return_value=False),
                     patch.object(cape,"sha256")):
            self.addCleanup(mock.stop)
            mock.start()
        cape.sha256.return_value.hexdigest.return_value = cape.ORIGINAL

    def test_preserve_wool(self):
        u, source, trial, duplicate = cloak()
        old = source.surface.copy()
        copied = trial.surface.copy()
        cape.author(u)
        self.assertEqual(source.surface, old)
        self.assertEqual(trial.surface, copied)
        self.assertEqual(source.props, {"blend_mode":"opaque","two_sided":True})
        self.assertEqual(source.nodes, [])
        self.assertIsNone(source.offset)
        u.EditorAssetLibrary.load_asset.assert_called_once_with(cape.WOOL)
        duplicate.assert_called_once_with("M_CapeMotion","/Game/UnwrittenLands/Radiance",source)
        self.assertEqual(trial.offset.kind,"PreviousFrameSwitch")
        self.assertEqual(trial.offset.pins["Current Frame"].props["constant"][:3],(0.,0.,0.))
        append = trial.offset.pins["Previous Frame"]
        self.assertEqual(append.pins["A"].props["coordinate_index"],1)
        self.assertEqual(append.pins["B"].pins["Input"].props["coordinate_index"],2)
        self.assertEqual(append.pins["B"].props,dict(r=True,g=False,b=False,a=False))
        u.EditorAssetLibrary.save_loaded_asset.assert_called_once_with(trial,False)
        u.log.assert_called_once_with("RADIANCE_CAPE_AUTHORED object="+cape.OBJECT)

    def test_editor_only(self):
        cape.check_args(ARGS+" -run=pythonscript -AllowCommandletRendering")
        for bad in ("-game","-server","-nullrhi","-run=pythonscript","-RadianceCapeVelocity",
                    "-RadianceLeadOutput=x", "-radiancecapeoutput=x", ARGS):
            with self.assertRaises(ValueError):
                cape.check_args(ARGS+" "+bad)
        for word in ARGS.split():
            with self.assertRaises(ValueError):
                cape.check_args(ARGS.replace(word,""))
        for bad in (cape.WOOL,cape.OBJECT,cape.OUTPUT+"_1",cape.OUTPUT.lower()):
            with self.assertRaises(ValueError):
                cape.check_args(ARGS.replace(cape.OUTPUT,bad))

    def test_reject_before_edit(self):
        for issue in ("exists","enabled","original","existing_wpo","one_face","lost_nap",
                      "shared","wrong_path","hash","disk","yield"):
            with self.subTest(issue=issue):
                u, src, trial, duplicate = cloak()
                u.EditorAssetLibrary.does_asset_exist.return_value = issue=="exists"
                u.SourceControl.is_enabled.return_value = issue=="enabled"
                cape.sha256.return_value.hexdigest.return_value = "edited" if issue=="hash" else cape.ORIGINAL
                Path.exists.return_value = issue in ("disk","yield")
                os.environ["UNWRITTEN_REVIEW_YIELD"] = "stop" if issue=="yield" else ""
                if issue=="original":
                    duplicate.return_value = src
                if issue=="existing_wpo":
                    src.offset = Node("Other")
                if issue=="one_face":
                    src.props["two_sided"] = False
                if issue=="lost_nap":
                    trial.surface["MP_SPECULAR"] = None
                if issue=="shared":
                    trial.surface["MP_BASE_COLOR"] = src.surface["MP_BASE_COLOR"]
                if issue=="wrong_path":
                    trial.path += "_2"
                with self.assertRaises((ValueError,RuntimeError,FileExistsError,InterruptedError)):
                    cape.author(u)
                u.MaterialEditingLibrary.create_material_expression.assert_not_called()
                u.EditorAssetLibrary.save_loaded_asset.assert_not_called()

    def test_stop_before_save(self):
        for issue in ("swap","compile","pin","changed_hash","late_file"):
            with self.subTest(issue=issue):
                u, src, trial, duplicate = cloak()
                def compile_graph(mat):
                    if issue=="swap":
                        mat.surface["MP_METALLIC"] = Node("Other")
                    if issue=="late_file":
                        Path.exists.return_value = True
                    if issue=="changed_hash":
                        cape.sha256.return_value.hexdigest.return_value = "edited"
                    return ["invalid"] if issue=="compile" else []
                Path.exists.return_value = False
                cape.sha256.return_value.hexdigest.return_value = cape.ORIGINAL
                u.MaterialEditingLibrary.recompile_material.side_effect = compile_graph
                if issue=="pin":
                    u.MaterialEditingLibrary.connect_material_expressions.side_effect = lambda *args: False
                with self.assertRaises((ValueError,RuntimeError,FileExistsError)):
                    cape.author(u)
                u.EditorAssetLibrary.save_loaded_asset.assert_not_called()
                u.log.assert_not_called()


if __name__ == "__main__":
    unittest.main()
