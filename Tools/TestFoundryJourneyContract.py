"""Portable contract tests only: synthetic observations, never a native case."""
import copy
import unittest
import contextlib,hashlib,io,json
from pathlib import Path
from tempfile import TemporaryDirectory
from FoundryJourneyContract import CASE,STEPS,check_record,main

def fixture():
 pair="1"*32;profile="Foundry-WetTwig-"+pair;build="a"*40;dll="b"*64
 stock="c"*64;snapshot="d"*64;provenance="e"*64
 twig=[103,1003];fiber=[205,2005];output=[800,900];carried=[800,901];placed=[800,902]
 owner=9;write={"pid":1234,"start_unix_us":10000};read={"pid":1235,"start_unix_us":20000}
 ctx={"world":1,"seed":123,"combined":build,"dll":dll,"pair":pair,"profile":profile,"owner":owner}
 rows=[
 {"item":twig,"source_tree":4003,"source_species":"oak","source_state":"fallen","wet_patch":True,"material":70,"masses_mg":[1000,250],"condition_ppm":900000,
  "world_revision":2,"custodian":owner,"source_counts":[1,0],"custody_count":1,"tx":11,"process":write,"ordinary_action":True},
 {"stack_id":20,"before":[[100,1000],[104,1004]],"after":[[100,1000],twig,[104,1004]],
  "selected":twig,"metric_ref":twig,"imperial_ref":twig,"selected_masses_mg":[1000,250],"split_ref":twig,"remaining_after_split":[[100,1000],[104,1004]],"split_member_count":1,"ordinary_controls":True,"tx":12},
 {"recipe":50,"available_inputs_before":[twig,fiber],"inputs":[{"ref":twig,"masses_mg":[1000,250],"counts":[1,0]},
                        {"ref":fiber,"masses_mg":[500,50],"counts":[1,0]}],
  "output":output,"output_masses_mg":[1400,220],"residue_masses_mg":[100,30],
  "evaporated_water_mg":50,"parents":[twig,fiber],"stock_before":stock,"stock_after":stock,"tx":13,"ordinary_bench":True},
 {"previous":output,"item":carried,"from_support":30,"to_support":31,"owner":owner,"source_counts":[1,0],"destination_counts":[0,1],
  "manifest":"f"*64,"tx":14,"physical_carry":True},
 {"previous":carried,"item":placed,"structure":990,"slot":2,"position_mm":[100,200,300],"owner":owner,"from_support":31,
  "installed_count":1,"loose_count":0,"tx":15,"stale_install_rejected":True,"reply_withheld":True,"physical_place":True},
 {"world":1,"world_revision":8,"profile":profile,"item":placed,"owner":owner,"structure":990,"slot":2,
  "position_mm":[100,200,300],"snapshot":snapshot,"provenance":provenance,"journal_tx":15,"journal_count":1,
  "twig_count":0,"loose_count":0,"installed_count":1,"stock_digest":stock,"durable_commit":True},
 {"process":write,"terminal_observed":True,"terminal_unix_us":15000,"exit_code":75},
 {"process":read,"world":1,"world_revision":8,"profile":profile,"pair":pair,"combined":build,"dll":dll,"item":placed,
  "owner":owner,"structure":990,"slot":2,"position_mm":[100,200,300],"snapshot":snapshot,"provenance":provenance,
  "journal_tx":15,"journal_count":1,"twig_count":0,"loose_count":0,"installed_count":1,"stock_digest":stock,
  "replay_outcome":"Replay","recovered_before_replay":True}]
 return {"schema":1,"case":CASE,"observation_scope":"portable_fixture","context":ctx,
         "steps":[{"name":name,"outcome":"OBSERVED","observed":row}for name,row in zip(STEPS,rows)]}

class Journey(unittest.TestCase):
 def mutate(self,index,field,value):
  f=copy.deepcopy(fixture());f["steps"][index]["observed"][field]=value
  with self.assertRaises(ValueError):check_record(f)
 def test_complete_is_portable_only(self):
  r=check_record(fixture());self.assertEqual(r["portable_contract"],"COMPLETE")
  self.assertEqual(r["checked_steps"],list(STEPS));self.assertEqual(r["native_outcome"],"NOT_RUN")
  self.assertEqual(r["peer_race_outcome"],"NOT_RUN");self.assertFalse(r["publication_authority"])
 def test_native_label_cannot_be_fabricated(self):
  f=fixture();f["observation_scope"]="native"
  with self.assertRaises(ValueError):check_record(f)
 def test_missing_or_out_of_order(self):
  f=fixture();f["steps"].pop(2)
  with self.assertRaises(ValueError):check_record(f)
  f=fixture();f["steps"][1],f["steps"][2]=f["steps"][2],f["steps"][1]
  with self.assertRaises(ValueError):check_record(f)
 def test_blocked_dependency_explicit(self):
  f=fixture();f["steps"][0]={"name":"gather","outcome":"NOT_RUN","reason":"native source owner not connected"}
  for i,n in enumerate(STEPS[1:],1):f["steps"][i]={"name":n,"outcome":"NOT_RUN","reason":"gather unavailable"}
  r=check_record(f);self.assertEqual(r["portable_contract"],"BLOCKED")
  self.assertEqual(r["first_gap"]["step"],"gather");self.assertEqual(r["native_outcome"],"NOT_RUN")
  f["steps"][1]=fixture()["steps"][1]
  with self.assertRaises(ValueError):check_record(f)
 def test_exact_selection_and_source(self):
  self.mutate(0,"source_counts",[1,1]);self.mutate(0,"masses_mg",[1000,0])
  self.mutate(0,"custodian",10);self.mutate(0,"source_species","spruce");self.mutate(0,"wet_patch",False);self.mutate(1,"selected",[104,1004])
  self.mutate(1,"imperial_ref",[103,1004]);self.mutate(1,"selected_masses_mg",[1000,251])
  self.mutate(1,"after",[[100,1000],[103,1003],[103,1003],[104,1004]])
  self.mutate(1,"remaining_after_split",[[100,1000],[103,1003]])
 def test_recipe_conservation_and_identity(self):
  self.mutate(2,"parents",[[104,1004],[205,2005]])
  self.mutate(2,"output",[103,900]);self.mutate(2,"output_masses_mg",[1401,220])
  self.mutate(2,"evaporated_water_mg",49);self.mutate(2,"stock_after","f"*64)
  f=fixture();f["steps"][2]["observed"]["inputs"][1]["ref"]=[103,1003]
  with self.assertRaises(ValueError):check_record(f)
 def test_reassigned_history_and_changed_item_history(self):
  for replacement in ([205,1000],[100,2005],[100,1000]):
   with self.subTest(replacement=replacement):
    f=copy.deepcopy(fixture());o=f["steps"][2]["observed"]
    o["inputs"][1]["ref"]=replacement;o["parents"][1]=replacement
    with self.assertRaises(ValueError):check_record(f)
 def test_history_cannot_be_rebound_even_with_bench_stock_observation(self):
  for replacement in ([205,1000],[100,2005],[100,1000]):
   with self.subTest(replacement=replacement):
    f=copy.deepcopy(fixture());o=f["steps"][2]["observed"]
    o["inputs"][1]["ref"]=replacement;o["parents"][1]=replacement
    o["available_inputs_before"]=[o["inputs"][0]["ref"],replacement]
    with self.assertRaises(ValueError):check_record(f)
 def test_new_prior_input_requires_matching_bench_custody(self):
  f=copy.deepcopy(fixture());o=f["steps"][2]["observed"]
  o["inputs"][1]["ref"]=[206,2006];o["parents"][1]=[206,2006]
  with self.assertRaises(ValueError):check_record(f)
  o["available_inputs_before"]=[o["inputs"][0]["ref"],[206,2006]]
  self.assertEqual(check_record(f)["portable_contract"],"COMPLETE")
 def test_transport_and_install(self):
  self.mutate(3,"item",[801,901]);self.mutate(3,"to_support",30);self.mutate(3,"source_counts",[1,1])
  self.mutate(3,"item",[800,2005]);self.mutate(4,"item",[800,901])
  self.mutate(4,"loose_count",1);self.mutate(4,"stale_install_rejected",False)
  self.mutate(4,"tx",13);self.mutate(4,"reply_withheld",False)
 def test_durable_save_and_exit(self):
  self.mutate(5,"twig_count",1);self.mutate(5,"journal_count",2)
  self.mutate(5,"position_mm",[101,200,300]);self.mutate(5,"durable_commit",False)
  self.mutate(6,"process",{"pid":1235,"start_unix_us":20000})
  self.mutate(6,"terminal_observed",False);self.mutate(6,"terminal_unix_us",9999)
 def test_cold_exact_resume_and_replay(self):
  for key,value in (("process",{"pid":1234,"start_unix_us":10000}),("process",{"pid":1235,"start_unix_us":14000}),("pair","2"*32),
                    ("profile","Foundry-WetTwig-"+"2"*32),("combined","c"*40),
                    ("dll","a"*64),("item",[800,900]),("owner",10),("slot",3),
                    ("position_mm",[100,201,300]),("snapshot","f"*64),("provenance","f"*64),
                    ("twig_count",1),("loose_count",1),("journal_count",2),("journal_tx",16),
                    ("stock_digest","f"*64),("replay_outcome","Applied"),("recovered_before_replay",False)):
   with self.subTest(key=key):self.mutate(7,key,value)
 def test_bool_not_numeric_and_wrong_scope(self):
  self.mutate(5,"world",True);self.mutate(0,"source_tree",True)
  self.mutate(7,"journal_count",True)
 def test_cli_exact_bytes_and_no_duplicate_fields(self):
  with TemporaryDirectory()as d:
   p=Path(d)/"fixture.json";raw=json.dumps(fixture()).encode();p.write_bytes(raw)
   for pin,expected in ((hashlib.sha256(raw).hexdigest(),0),("0"*64,2)):
    output=io.StringIO()
    with contextlib.redirect_stdout(output):self.assertEqual(main([str(p),"--sha256",pin]),expected)
    self.assertEqual(json.loads(output.getvalue())["native_outcome"],"NOT_RUN")
   duplicate=raw.replace(b'"schema": 1',b'"schema": 1, "schema": 1',1);p.write_bytes(duplicate)
   output=io.StringIO()
   with contextlib.redirect_stdout(output):self.assertEqual(main([str(p),"--sha256",hashlib.sha256(duplicate).hexdigest()]),2)
   self.assertIn("Duplicate JSON field",output.getvalue())
if __name__=="__main__":unittest.main()
