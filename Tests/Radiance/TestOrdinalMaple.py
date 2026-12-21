"""Reader checks only. Deliberately altered receipts are never saved as captures."""
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import patch
import sys
import unittest
import zlib

import ForestLight as route

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"Tools/Verdant"))
import OrdinalMaple


class OrdinalTest(unittest.TestCase):
    def test_streams(self):
        expected = {11202:0x67d2ecb0,11203:0x9e72b481,808:0x9750008a,809:0xf7986ea0,
                    810:0xf5adf040,812:0x58e11d2b,813:0x5d6a22d5}
        for key,crc in expected.items():
            seed,phases = route.original_phases(key)
            self.assertEqual(zlib.crc32(phases), crc)
            self.assertEqual(len(phases),4*route.MAPLES[key][0])
            self.assertEqual(seed % 2, 1)
            # Moving even the first row to another draw must not renumber the other rows.
            self.assertNotEqual(phases[:-4],phases[4:])

    def test_graph(self):
        links = []
        class Node:
            def set_editor_property(self, k, v):
                setattr(self,k,v)
            def get_editor_property(self,k):
                return k
        class Material(dict):
            def get_path_name(self):
                return OrdinalMaple.FOLDER+"/"+OrdinalMaple.NAME+"."+OrdinalMaple.NAME
        def material():
            return Material({k:Node() for k in ("wind","mask","colour")})
        base,copy = material(),material()
        edit = SimpleNamespace(get_material_property_input_node=lambda mat,k:mat[k],
                               create_material_expression=lambda mat,cls,x,y:cls(),
                               connect_material_expressions=lambda a,_,b,p:links.append((a,b,p)) or True,
                               recompile_material=lambda m:[])
        u = SimpleNamespace(Material=Material,MaterialEditingLibrary=edit,
            SystemLibrary=SimpleNamespace(get_command_line=lambda:"-OrdinalMapleAuthor -RenderOffscreen -unattended"),
            EditorAssetLibrary=SimpleNamespace(does_asset_exist=lambda _:False,load_asset=lambda _:base,
                                               save_loaded_asset=lambda mat,_:mat is copy),
            Paths=SimpleNamespace(project_content_dir=lambda:"Content",convert_relative_path_to_full=Path.resolve),
            MaterialProperty=SimpleNamespace(MP_WORLD_POSITION_OFFSET="wind",MP_OPACITY_MASK="mask",MP_BASE_COLOR="colour"),
            AssetToolsHelpers=SimpleNamespace(get_asset_tools=lambda:SimpleNamespace(duplicate_asset=lambda *args:copy)),
            MaterialExpressionPerInstanceCustomData=Node,MaterialExpressionVertexInterpolator=Node,log=lambda _:None)
        u.Paths.project_content_dir = lambda: Path(__file__).resolve().parents[2]/"Content"
        with patch.dict("os.environ",UNWRITTEN_REVIEW_YIELD=__file__+".no-write"):
            OrdinalMaple.author(u)
        phase,interp,_ = links[1]
        self.assertEqual(phase.data_index,0)
        self.assertEqual(links, [(phase,copy["wind"],"Randomness"),(phase,interp,"VS"),
                                 (interp,copy["mask"],"Randomness"),(interp,copy["colour"],"Randomness")])

    def test_crossing(self):
        if not EVIDENCE:
            self.skipTest("pass a closed Palmate log")
        data = Path(EVIDENCE).read_text(errors="replace")
        route.check_meshes(data,4)
        lines = [" -OrdinalMaple"]
        for key,(count,_,_) in route.MAPLES.items():
            seed,phases = route.original_phases(key)
            lines.append(f"WOODLAND_ORDINAL key={key} seed={seed} n={count} crc={zlib.crc32(phases):08x}")
        altered = data.replace("parent=M_SunleafMaple ", "parent=M_OrdinalMaple ")+"\n"+"\n".join(lines)+"\n"
        route.check_meshes(altered,4,True)
        for custom,source in enumerate((data,altered)):
            rows = []
            for key,(n,_,_) in route.MAPLES.items():
                seed,stream = route.original_phases(key)
                rows.append(f"WOODLAND_PHASE_GPU key={key} custom={custom} n={n} seed={seed} "
                            f"crc={zlib.crc32(stream):08x} changed=0 pivot_cm=0.010000 axis=0.00005000")
            done = f"WOODLAND_PHASE_DONE custom={custom} groups=7"
            payload = "\n".join([*rows,done,""])
            route.packed_phases(source+"\n"+payload,bool(custom))
            for bad in [payload.replace("changed=0","changed=1",1),payload.replace("crc=","crc=0",1),
                        payload.replace(rows[0],rows[-1]),payload.replace(done,""),
                        payload.replace("pivot_cm=0.01","pivot_cm=0.21",1),
                        payload.replace("axis=0.00005","axis=0.00205",1),
                        payload.replace(f"custom={custom}",f"custom={1-custom}",1),
                        "\n".join([done,*rows]),payload+"WOODLAND_PHASE_INVALID"]:
                with self.assertRaises(RuntimeError):
                    route.packed_phases(source+"\n"+bad,bool(custom))
        self.assertEqual(route.maple_rows(data,False),route.maple_rows(altered,True))
        for a,b in [("crc=67d2ecb0","crc=9e72b481"), ("key=11203 seed=","key=11202 seed="),
                    ("a419bd53","a419bd54"), ("read=955 ","read=954 "), (" -OrdinalMaple\n",""),
                    ("SM_Folia_Bower parent=M_OrdinalMaple","SM_Folia_Bower parent=M_SunleafMaple"),
                    (lines[1],lines[1]+"\n"+lines[1]), (lines[2],"")]:
            self.assertIn(a,altered)
            with self.assertRaises(RuntimeError):
                route.check_meshes(altered.replace(a,b),4,True)
        with self.assertRaises(RuntimeError):
            route.check_meshes(altered,4)
        with self.assertRaises(RuntimeError):
            route.check_meshes(data,4,True)


EVIDENCE = None
if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1].endswith(".log"):
        EVIDENCE = sys.argv.pop(1)
    unittest.main()
