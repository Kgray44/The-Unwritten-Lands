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
    def test_layout_cells_guaranteed_bounds_and_order(self):
        d=A.make_new("layout","background",1)
        c=[A.catalogue()[2][k] for k in A.CLIMATE]
        d["regions"].append(A.new_region(4,"east","local",[36,0,12,52,4],c))
        d["regions"].append(A.new_region(9,"west","local",[-36,0,12,52,4],c))
        audit,cells=A.layout_cells(d,96,96)
        counts={state:sum(v[0]==state for row in cells for v in row) for state in ("background","possible","core","multiple")}
        self.assertTrue(all(counts[k]>0 for k in counts))
        for y,row in enumerate(cells):
            for x,(kind,ident) in enumerate(row):
                px,py=-96+2*x,96-2*y
                corners=[(px+dx,py-dy) for dx in (0,2) for dy in (0,2)]
                if kind=="core":
                    r=next(z for z in d["regions"] if z["id"]==ident)["geometry"]
                    self.assertTrue(all(((a-r["x_m"])**2+(b-r["y_m"])**2)**.5<=8 for a,b in corners))
        rev=copy.deepcopy(d);rev["regions"].reverse()
        self.assertEqual(A.render_layout(d,96,96),A.render_layout(rev,96,96))
        self.assertFalse(audit["native_population_sampled"])

    def test_layout_cli_identity_and_no_overwrite(self):
        import xml.etree.ElementTree as ET
        d=A.load(HANAMI);expected=hashlib.sha256(A.encode(d)).hexdigest()
        with tempfile.TemporaryDirectory(dir=ROOT) as tmp:
            out=Path(tmp)/"author-map.svg"
            cmd=[sys.executable,"-B",str(path),"layout-svg",str(HANAMI),str(out),"--half-extent-m","256"]
            q=subprocess.run(cmd,capture_output=True,text=True);self.assertEqual(q.returncode,0,q.stderr)
            receipt=json.loads(q.stdout);self.assertEqual(receipt["canonical_manifest_sha256"],expected);self.assertFalse(receipt["native_population_sampled"])
            data=out.read_bytes();ET.fromstring(data)
            self.assertIn(expected.encode(),data);self.assertIn(b"not guaranteed native overlap",data)
            self.assertEqual(subprocess.run(cmd,capture_output=True).returncode,2);self.assertEqual(out.read_bytes(),data)
            self.assertEqual(hashlib.sha256(A.encode(A.load(HANAMI))).hexdigest(),expected)
        with self.assertRaises(A.RecipeError):A.render_layout(d,256,129)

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
            run("region-clone",t/"5.json",t/"clone.json","sheltered","another",10,"--geometry",-32,24,16,84,8)
            clone=A.load(t/"clone.json")
            self.assertEqual(A.find(clone,"another")["accent"],A.find(clone,"sheltered")["accent"])
            self.assertEqual(A.find(clone,"another")["id"],10)
            q=run("inspect",t/"clone.json","--half-extent-m",256)
            self.assertEqual(json.loads(q.stdout)["geometry_preflight"]["qualification"],"AUTHOR_GEOMETRY_BOUNDS_ONLY")
            run("region-remove",t/"clone.json",t/"removed.json","another")
            self.assertEqual(A.encode(A.load(t/"removed.json")),raw)
            run("region-remove",t/"clone.json",t/"badbackground.json","temperate",expected=2)
            self.assertFalse((t/"badbackground.json").exists())
            run("region-clone",t/"clone.json",t/"duplicate.json","sheltered","duplicate",10,"--geometry",-32,24,16,84,8,expected=2)
            self.assertFalse((t/"duplicate.json").exists())


    def test_conservative_geometry_preflight_does_not_claim_ecology(self):
        d=A.make_new("test","background",1)
        c=[A.catalogue()[2][k] for k in A.CLIMATE]
        d["regions"].extend([
            A.new_region(2,"outside","local",[400,0,10,100,10],c),
            A.new_region(3,"edge","local",[250,0,12,40,5],c),
            A.new_region(4,"inside","local",[0,0,20,90,10],c),
            A.new_region(5,"edge-overlap","local",[225,10,0,45,8],c)])
        raw=A.encode(d)
        audit=A.geometry_preflight(d,256)
        self.assertEqual(audit["qualification"],"AUTHOR_GEOMETRY_BOUNDS_ONLY")
        self.assertFalse(audit["native_population_sampled"])
        items={r["name"]:r for r in audit["local_regions"]}
        self.assertEqual(items["outside"]["domain_relation"],"NO_POSSIBLE_INFLUENCE")
        self.assertEqual(items["edge"]["domain_relation"],"MAY_CROSS_DOMAIN_EDGE")
        self.assertEqual(items["inside"]["domain_relation"],"POSSIBLE_SUPPORT_INSIDE")
        self.assertEqual(items["inside"]["guaranteed_full_core_radius_m"],10)
        self.assertIsNone(items["edge-overlap"]["guaranteed_full_core_radius_m"])
        self.assertIn([3,5],audit["possible_overlap_pairs"])
        self.assertNotIn([2,4],audit["possible_overlap_pairs"])
        self.assertEqual(A.encode(d),raw)
        d["regions"][-1]=A.new_region(5,"large","local",[0,0,410,490,20],c)
        self.assertTrue(A.geometry_preflight(d,256)["background_may_be_globally_suppressed"])
        with self.assertRaises(A.RecipeError):A.geometry_preflight(d,95)

    def test_clone_remove_preserves_stable_ids_and_native_export(self):
        d=A.load(HANAMI);before=A.encode(d)
        original=A.find(d,"sheltered-blossom")
        clone=A.clone_region(d,"sheltered-blossom","second-hollow",99,[-40,50,12,55,4])
        r=A.find(clone,"second-hollow")
        self.assertEqual(r["id"],99)
        self.assertEqual(r["families"],original["families"])
        self.assertEqual(r["accent"],original["accent"])
        self.assertEqual(r["climate"],original["climate"])
        self.assertEqual(A.encode(d),before)
        self.assertEqual(A.encode(A.remove_region(clone,"second-hollow")),before)
        with self.assertRaises(A.RecipeError):A.clone_region(d,"sheltered-blossom","duplicate",original["id"],[0,0,12,55,4])
        with self.assertRaises(A.RecipeError):A.remove_region(d,next(x["name"] for x in d["regions"] if x["mode"]=="background"))
        self.assertEqual(A.encode(A.parse_native(A.encode(clone))),A.encode(clone))

    def test_cross_recipe_palette_composition(self):
        donor=A.load(HANAMI);base=A.load(EXAMPLE)
        donor_raw=A.encode(donor);base_raw=A.encode(base)
        source=A.find(donor,"sheltered-blossom")
        # Cross-recipe palette copying must deliberately resolve botanical identity.
        with self.assertRaises(A.RecipeError):
            A.import_region(base,donor,"sheltered-blossom","new-hollow",999,[30,-50,18,70,5])
        mapped=A.import_region(base,donor,"sheltered-blossom","new-hollow",999,[30,-50,18,70,5],signature="keep")
        r=A.find(mapped,"new-hollow")
        self.assertEqual(r["id"],999)
        self.assertEqual(r["geometry"],dict(zip(A.GEOMETRY,[30,-50,18,70,5])))
        self.assertEqual(r["climate"],source["climate"])
        self.assertEqual(r["families"],source["families"])
        self.assertEqual(r["accent"],source["accent"])
        self.assertEqual(A.encode(base),base_raw);self.assertEqual(A.encode(donor),donor_raw)
        self.assertEqual(A.encode(A.parse_native(A.encode(mapped))),A.encode(mapped))
        r["climate"]["rainfall"]=.1
        self.assertEqual(A.encode(donor),donor_raw)
        clear=A.import_region(base,donor,"sheltered-blossom","new-hollow",999,[30,-50,18,70,5],signature="clear")
        self.assertIsNone(A.find(clear,"new-hollow")["accent"])
        remap=A.import_region(base,donor,"sheltered-blossom","new-hollow",999,[30,-50,18,70,5],signature="remap",lineage_id=A.MAX_ID)
        self.assertEqual(A.find(remap,"new-hollow")["accent"]["lineage_id"],A.MAX_ID)
        with self.assertRaises(A.RecipeError):
            A.import_region(base,donor,"sheltered-blossom","duplicate",base["regions"][0]["id"],[0,0,0,20,1],signature="clear")
        with self.assertRaises(A.RecipeError):
            A.import_region(base,donor,"sheltered-blossom","new-hollow",999,[0,0,0,20,1],signature="remap",lineage_id=0)

    def test_palette_application_preserves_map_and_background_identity(self):
        donor=A.load(HANAMI);base=A.load(EXAMPLE)
        target=next(x for x in base["regions"] if x["mode"]=="background")
        neutral=A.apply_palette(base,donor,"sheltered-blossom",target["name"],signature="clear")
        r=A.find(neutral,target["name"])
        for key in ("id","name","mode","geometry"):
            self.assertEqual(r[key],target[key])
        self.assertIsNone(r["accent"])
        self.assertEqual(r["families"],A.find(donor,"sheltered-blossom")["families"])
        self.assertEqual(A.encode(A.parse_native(A.encode(neutral))),A.encode(neutral))
        self.assertEqual([x for x in base["regions"] if x["id"]!=target["id"]],[x for x in neutral["regions"] if x["id"]!=target["id"]])
        self.assertFalse(any(x["signature_asset_bound"] for x in A.overview(neutral)["regions"]))

    def test_cross_recipe_cli_provenance_and_no_overwrite(self):
        with tempfile.TemporaryDirectory() as tmp:
            t=Path(tmp);out=t/"new-zone.json";text=t/"new-zone.txt"
            run=lambda *args: subprocess.run([sys.executable,"-B",str(path),*map(str,args)],capture_output=True,text=True)
            args=("region-import",EXAMPLE,out,HANAMI,"sheltered-blossom","new-hollow",999,"--geometry",30,-50,18,70,5)
            bad=run(*args)
            self.assertEqual(bad.returncode,2);self.assertFalse(out.exists())
            good=run(*args,"--signature","keep")
            self.assertEqual(good.returncode,0,good.stderr)
            m=json.loads(good.stdout)["palette_composition"]
            self.assertEqual(m["donor_manifest_sha256"],hashlib.sha256(A.encode(A.load(HANAMI))).hexdigest())
            self.assertEqual(m["base_manifest_sha256"],hashlib.sha256(A.encode(A.load(EXAMPLE))).hexdigest())
            self.assertFalse(m["native_placement_qualified"])
            before=out.read_bytes()
            self.assertEqual(run(*args,"--signature","clear").returncode,2)
            self.assertEqual(out.read_bytes(),before)
            self.assertEqual(run("export",out,text).returncode,0)
            self.assertEqual(A.encode(A.load(text)),A.encode(A.load(out)))
            self.assertEqual(A.find(A.load(text),"new-hollow")["accent"]["lineage_id"],1001)

    def test_json_duplicate_keys_rejected(self):
        with self.assertRaises(A.RecipeError):
            json.loads('{"name":"first","name":"second"}',object_pairs_hook=A.unique_pairs)

if __name__=="__main__":unittest.main()
