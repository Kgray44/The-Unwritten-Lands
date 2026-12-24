import sys,unittest
from pathlib import Path
TOOL=Path(__file__).resolve().parents[3]/"Tools/Verdant/Studio"
sys.path.insert(0,str(TOOL))
from StudioGroundNativeWorkflow import bind_prior,unchanged_content,hash_ok,NEW_PACKAGES

class StudioGroundWorkflowTest(unittest.TestCase):
    def setUp(self):
        self.copy=Path(r"D:\UnwrittenLands\WildwoodStudioRuntime\0123456789ab")
        self.source="1"*40; self.receipt="2"*64; self.dll="3"*64
        self.row={"status":"LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW","source":self.source,
                  "project":str(self.copy/"Project"),"editor_exit":0,"game_exit":0,
                  "copy_receipt_sha256":self.receipt,"editor_dll_sha256":self.dll,
                  "publication_authority":False,"package_built":False,"images":{"actual":{"sha256":"4"*64}}}
    def test_real_prior_only(self):
        bind_prior(self.row,self.copy,self.source,self.receipt,self.dll)
        for key,value in (("status","FAIL"),("source","5"*40),("project","C:/other"),
                          ("editor_exit",1),("game_exit",2),("copy_receipt_sha256","0"*64),
                          ("editor_dll_sha256","0"*64),("publication_authority",True),
                          ("package_built",True),("images",{})):
            with self.subTest(key=key),self.assertRaises(ValueError):
                bind_prior(dict(self.row,**{key:value}),self.copy,self.source,self.receipt,self.dll)
    def test_additions_only(self):
        before={"original":(123,456)}
        after=dict(before,**{name:(100,200) for name in NEW_PACKAGES})
        unchanged_content(before,after,NEW_PACKAGES)
        for changed in ({},dict(after,original=(124,456)),dict(after,unexpected=(1,2))):
            with self.assertRaises(ValueError):unchanged_content(before,changed,NEW_PACKAGES)
    def test_digest_width_and_no_mistake(self):
        self.assertTrue(hash_ok("ab"*32))
        self.assertFalse(hash_ok("ab"*32+"0"))
        self.assertFalse(hash_ok("g"*64))
        self.assertFalse(hash_ok(None))
    def test_workflow_source_contract(self):
        source=(TOOL/"StudioGroundNativeWorkflow.py").read_text()
        for token in ('P.lock("worker")','source_identity(commit,work)','-AllowCommandletRendering',
                      'verify_stage(work)!=inputs','FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER',
                      'release_eligible":False','-WildwoodStudioGroundTrial'):
            self.assertIn(token,source)
        self.assertNotIn('Build.bat',source)
        self.assertNotIn('RunUAT',source)

if __name__=="__main__":unittest.main()
