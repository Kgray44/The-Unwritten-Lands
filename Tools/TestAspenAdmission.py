import unittest,json,copy
from AspenAdmission import *
def fixture():
    source={r["package"]:r for r in json.loads(SOURCE.read_text())["source_files"]}
    rows=[]
    for path in REQUIRED:
        rows.append({"package":path,"source_sha256":source[path]["source_sha256"],"source_bytes":source[path]["source_bytes"],"sha256":"f"*64,"bytes":100,"derived":True})
    by={r["package"]:r for r in rows}
    audits=[]
    for p in MESHES|SKELETONS:
        audits.append({"package":p,"metadata_removed":1,"source_sha256":by[p]["source_sha256"],"runtime_sha256":by[p]["sha256"],"preserved":{"asset_user_data":["DynamicWindSkeletalData"] if p in MESHES else []},"signature":{"class":"SkeletalMesh" if p in MESHES else "Skeleton","bounds":[0,0,10,2,2,10],"height_cm":20,"skeleton":"source","materials":["source"],"dynamic_wind_groups":[{"influence":"0.5"}],"dynamic_wind_enabled":True,"dynamic_wind_object":"source:DynamicWind","protected_native_fields_deferred":["SimulationGroupBones","BoneChains","AuthoredBoneStructure"]}})
    raw={"aspen_derivation":{"post_exit_parking_verified":True,"author_log_sha256":"2"*64,"source_master":MASTER,"runtime_master":RUNTIME_MASTER,"native_meshes":4,"retained_dynamic_wind":4,"reparented_instances":3,"source_unchanged":True,"editor_dependencies":[],"shader_errors":0,"runtime_packages":list(by),"excluded_author_packages":[source[p] for p in set(source)-set(by)],"mesh_audit":audits,"material_audit":[{"package":p,"source_sha256":by[p]["source_sha256"],"runtime_sha256":by[p]["sha256"],"overrides_preserved":True} for p in MATERIALS],"external_dependencies":[]}}
    return raw,rows
class AspenPrivateAdmission(unittest.TestCase):
    def test_old_private_stage_unchanged(self):self.assertFalse(validate({},[]))
    def test_complete_actual_source_contract_fixture(self):
        raw,rows=fixture();self.assertTrue(validate(raw,rows))
    def test_missing_assets_editor_metadata_or_changed_original_rejected(self):
        raw,rows=fixture()
        bads=[]
        for key,value in (("retained_dynamic_wind",3),("shader_errors",1),("editor_dependencies",["editor"]),("post_exit_parking_verified",False),("author_log_sha256","")):
            x=copy.deepcopy(raw);x["aspen_derivation"][key]=value;bads.append((x,rows))
        bads.append((raw,rows[:-1]));x=copy.deepcopy(rows);x[0]["source_sha256"]="0"*64;bads.append((raw,x))
        for a,b in bads:
            with self.assertRaises(ValueError):validate(a,b)
    def test_trial_requires_explicit_receipt_and_ticket(self):
        from LanternPrivate import requested,verify_aspen_ticket
        with self.assertRaises(RuntimeError):requested(Path("."),{"UNWRITTEN_LANTERN_ASPEN_TRIAL":"1"})
        raw,rows=fixture();verify_aspen_ticket({"aspen_derived":True,"aspen_trial":True},rows)
        verify_aspen_ticket({"aspen_derived":True},rows)
        for ticket,packages in (({},rows),({"aspen_trial":True},[]),({"aspen_derived":True},[])):
            with self.assertRaises(RuntimeError):verify_aspen_ticket(ticket,packages)
if __name__=="__main__":unittest.main()
