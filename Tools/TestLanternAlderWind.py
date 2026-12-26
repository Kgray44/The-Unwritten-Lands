import unittest,copy
import LanternPrivate as L
class AlderWindGate(unittest.TestCase):
    def fixture(self):
        files={};assets=[]
        for i,src in enumerate(sorted(L.ALDER_WIND_SOURCES)):
            source_sha=L.ALDER_WIND_GRAPH_SHA if src==L.ALDER_WIND_SOURCE_FUNCTION else L.ALDER_WIND_MASTER_SHA if src==L.ALDER_WIND_SOURCE_MASTER else f"{i+1:064x}"
            runtime="/Game/BlackAlder/RuntimeWind/"+src.rsplit("/",1)[1];h=f"{i+101:064x}"
            file=lambda p:"Content/"+p.removeprefix("/Game/")+".uasset"
            files[file(src)]={"sha256":source_sha,"bytes":5}
            files[file(runtime)]={"source_sha256":source_sha,"source_bytes":5,"sha256":h,"source_package":src,"derived":True}
            assets.append({"source":src,"runtime":runtime,"source_sha256":source_sha,"sha256":h,"dependency_count":3})
        raw={"runtime_alder_wind":{"source_graph_sha256":L.ALDER_WIND_GRAPH_SHA,"shader_sha256":L.ALDER_WIND_SHADER_SHA,
                "direction_units":"turns","source_unchanged":True,"author_parameter_overrides_preserved":True,"native_compile_errors":[],
                "actual_source_materials":sorted(L.ALDER_WIND_MIS),"preserved_distant_impostors":["/Game/BlackAlder/Materials/Impostor/MI_Impostor_Forest_0"+str(i) for i in range(1,7)],"assets":assets}}
        return raw,files
    def test_exact_complete_and_old_preview(self):
        raw,files=self.fixture();L.verify_alder_wind(raw,files);L.verify_alder_wind({}, {})
    def test_reject_partial_and_invalid_provenance(self):
        raw,files=self.fixture()
        for key,value in (("native_compile_errors",["bad"]),("direction_units","guessed"),("source_unchanged",False)):
            bad=copy.deepcopy(raw);bad["runtime_alder_wind"][key]=value
            with self.assertRaises(ValueError):L.verify_alder_wind(bad,files)
        with self.assertRaises(ValueError):L.verify_alder_wind({},files)
        k=next(p for p in files if p.startswith(L.ALDER_WIND_ROOT));bad=copy.deepcopy(files);bad.pop(k)
        with self.assertRaises(ValueError):L.verify_alder_wind(raw,bad)
        bad=copy.deepcopy(files);bad[k]["source_sha256"]="wrong"
        with self.assertRaises(ValueError):L.verify_alder_wind(raw,bad)
if __name__=="__main__":unittest.main()
