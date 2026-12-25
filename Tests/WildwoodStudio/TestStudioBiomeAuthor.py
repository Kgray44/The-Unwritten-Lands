import copy
import hashlib
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[2]
path=ROOT/"Tools/StudioBiomeAuthor.py"
spec=importlib.util.spec_from_file_location("StudioBiomeAuthor",path)
A=importlib.util.module_from_spec(spec);spec.loader.exec_module(A)
EXAMPLE=ROOT/"Tests/WildwoodStudio/shared-biome-example.txt"
HANAMI=ROOT/"Tests/WildwoodStudio/hanami-sheltered-shore-study.txt"

class Authoring(unittest.TestCase):
    def test_exact_native_catalogue(self):
        names,rows,c=A.catalogue()
        self.assertEqual(len(names),16)
        self.assertEqual(rows["old-growth"]["conifer"],89)
        self.assertEqual(rows["riparian"]["wetwood"],61)
        self.assertEqual(c["rainfall"],.65)
        for row in rows.values():A.family_values(row)

    def test_native_recipe_roundtrip(self):
        for p in (EXAMPLE,HANAMI):
            d=A.parse_native(p.read_bytes());raw=A.encode(d)
            self.assertEqual(A.encode(A.parse_native(raw)),raw)
            self.assertEqual(A.parse_native(raw),A.validate(copy.deepcopy(d)))
            self.assertEqual(A.overview(d)["canonical_manifest_sha256"],hashlib.sha256(raw).hexdigest())
            self.assertIsNone(A.overview(d)["native_fingerprint"])
            self.assertTrue(all(not x["signature_asset_bound"] for x in A.overview(d)["regions"]))

    def test_canonical_order_same_export(self):
        d=A.load(HANAMI);r=copy.deepcopy(d);r["regions"].reverse()
        self.assertEqual(A.encode(d),A.encode(r))
        r["regions"][0]["geometry"]["jitter_m"]+=1
        self.assertNotEqual(A.encode(d),A.encode(r))

    def test_background_and_boundaries(self):
        d=A.make_new("test","background",1)
        self.assertEqual(A.encode(d).splitlines()[0],b"biome-map 1 test")
        c=A.catalogue()[2];v=[c[k] for k in A.CLIMATE]
        d["regions"].append(A.new_region(A.MAX_ID,"outer","local",[3,4,0,20,10],v))
        A.validate(d)
        for field,val in [("jitter_m",10.01),("outer_m",0),("inner_m",-1),("x_m",float("nan"))]:
            x=copy.deepcopy(d);x["regions"][-1]["geometry"][field]=val
            with self.assertRaises(A.RecipeError):A.validate(x)
        x=copy.deepcopy(d);x["regions"][1]["id"]=1
        with self.assertRaises(A.RecipeError):A.validate(x)
        x=copy.deepcopy(d);x["regions"][1]["mode"]="background"
        with self.assertRaises(A.RecipeError):A.validate(x)
        x=copy.deepcopy(d);x["regions"][1]["climate"]["wind_x"]=0.
        with self.assertRaises(A.RecipeError):A.validate(x)

    def test_native_rejections(self):
        base=A.encode(A.make_new("a","b",1))
        rows=[b"region 1 a local 0 0 0 20 3 0 .65 -.8 .6 .4 80\n",
              b"region 2 b local 0 0 0 20 3 0 .65 -.8 .6 .4 80\n",
              b"family b mixed 1 1 1 1 60 70 60 50 30 40 40 10 40\n",
              b"family b fake 25 25 25 25 60 70 60 50 30 40 40 10 40\n",
              b"accent b 0 .8 4 21 .15\n",b"accent b 1001 .8 4 6 .15\n",
              b"accent b 1001 1.1 4 21 .15\n",b"accent b 1001 .8 4 21 .15\naccent b 1002 .8 4 21 .15\n"]
        for row in rows:
            with self.assertRaises(A.RecipeError):A.parse_native(base+row)
        for raw in [b"\xef\xbb\xbf"+base,base+b"\x00",base+b"#"+b"x"*768+b"\n",b"#\n"*161+base]:
            with self.assertRaises(A.RecipeError):A.parse_native(raw)

    def test_partial_edit_uses_real_catalogue(self):
        d=A.make_new("a","b",1)
        A.update_family(d,"b","old-growth",["moss=99"])
        v=d["regions"][0]["families"]["old-growth"]
        self.assertEqual(v["conifer"],89);self.assertEqual(v["moss"],99)
        with self.assertRaises(A.RecipeError):A.update_family(d,"b","old-growth",["conifer=100"])
        self.assertEqual(v["conifer"],89)
        with self.assertRaises(A.RecipeError):A.update_family(d,"b","old-growth",["moss=5","moss=8"])

    def test_exact_cli_create_edit_export_replay_and_no_overwrite(self):
        # No Unreal launch or compilation. Files created in this disposable source-test folder.
        with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
            t=Path(tmp)
            def run(*args, expected=0):
                p=subprocess.run([sys.executable,"-B",str(path),*map(str,args)],capture_output=True,text=True)
                self.assertEqual(p.returncode,expected,p.stderr);return p
            run("new",t/"1.json","study")
            run("region-add",t/"1.json",t/"2.json","sheltered",9,"--geometry",32,24,16,84,8)
            run("region-edit",t/"2.json",t/"3.json","sheltered","--climate",2.5,.68,-.8,.6,.22,88)
            run("family-set",t/"3.json",t/"4.json","sheltered","hardwood","moss=70")
            run("accent-set",t/"4.json",t/"5.json","sheltered",1001,.78,5,22,.25)
            run("export",t/"5.json",t/"recipe.txt")
            raw=(t/"recipe.txt").read_bytes()
            self.assertEqual(A.encode(A.parse_native(raw)),raw)
            run("export",t/"5.json",t/"recipe.txt",expected=2)
            self.assertEqual((t/"recipe.txt").read_bytes(),raw)
            run("import",t/"recipe.txt",t/"6.json")
            run("export",t/"6.json",t/"second.txt")
            self.assertEqual((t/"second.txt").read_bytes(),raw)
            run("region-add",t/"2.json",t/"bad.json","duplicate",9,"--geometry",32,24,16,84,8,expected=2)
            self.assertFalse((t/"bad.json").exists())

    def test_json_duplicate_keys_rejected(self):
        with self.assertRaises(A.RecipeError):
            json.loads('{"name":"first","name":"second"}',object_pairs_hook=A.unique_pairs)

if __name__=="__main__":unittest.main()
