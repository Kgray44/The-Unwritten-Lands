import unittest
from pathlib import Path
import importlib.util
from unittest.mock import patch
import BermudaMediumSwardNativePlan as P
class TestNativePlan(unittest.TestCase):
    def test_root_contract(self):
        self.assertEqual(P.DEN,4096)
        source=Path(__file__).resolve().parents[2]
        script=source/'Tools/Verdant/Studio/AuthorStudioMediumSward.py'
        spec=importlib.util.spec_from_file_location('MediumNative',script);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
        class Code:
            def read_text(self):return 'if(h<=0.0 || h>0.097751)return 0; int i=floor(762.0*ordinal); if(i>=762.0 || ordinal!=(i+.5)/762.0)return 0;'
        class Original:CODE=Code()
        h=m.code(Original);self.assertEqual(h.replace('4096.0','762.0'),Original.CODE.read_text())
        self.assertIn('h<=0.0',h);self.assertIn('h>0.097751',h)
    def test_source_only_scope(self):
        root=Path(__file__).resolve().parents[2]
        native=(root/'Tools/Verdant/Studio/AuthorStudioMediumSward.py').read_text();runner=(root/'Tools/Verdant/Studio/RunStudioMediumSwardAuthor.py').read_text();pilot=(root/'Source/UnwrittenLands/WildwoodStudio/BermudaMediumSwardPilot.h').read_text()
        self.assertIn('native.match_subset(old,spec,actual)',native);self.assertIn('actual bottom coordinates',native);self.assertIn('actual_runtime_cpu_render_buffer',native)
        self.assertIn('if not a.owner_native_medium_sward_reviewed:print',runner);self.assertIn("P.lock('worker')",runner);self.assertIn('before==result[\'retention_after\']',runner)
        for token in ['NearTriangles=120000','NearUnits=4','MaximumNewFitAttempts=12','M::FitAtChecked','CacheAuthorityVerified','BermudaSeat::RootResidualM']:
            self.assertIn(token,pilot)
    def test_reject_old_raw(self):
        class Rejected:
            def read_bytes(self):return b'{"status":"ACTUAL_RAW_MASKED_MEDIUM_CELL_NATIVE_NOT_RUN"}'
        with self.assertRaises(ValueError):P.plan(Rejected(),Path('unused'),Path('unused'),P.sha(Rejected()))
if __name__=='__main__':unittest.main()
