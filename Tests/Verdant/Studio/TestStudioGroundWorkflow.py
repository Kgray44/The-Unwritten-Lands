import sys,unittest,types
from pathlib import Path
TOOL=Path(__file__).resolve().parents[3]/"Tools/Verdant/Studio"
sys.path.insert(0,str(TOOL))
from StudioGroundNativeWorkflow import bind_prior,unchanged_content,hash_ok,NEW_PACKAGES,RETIRED
from StudioGroundGraph import verify_wires
from StudioGroundMaterial import PARAMS,LAYERS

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
    def test_exact_native_wiring_contract(self):
        class Node:
            def __init__(self,**props):self.props=props
            def get_editor_property(self,name):return self.props[name]
            def get_class(self):return types.SimpleNamespace(get_name=lambda:type(self).__name__)
        names=("MaterialExpressionTextureCoordinate","MaterialExpressionVertexColor",
               "MaterialExpressionScalarParameter","MaterialExpressionTextureObjectParameter")
        u=types.SimpleNamespace(**{name:type(name,(Node,),{}) for name in names})
        sources={layer+kind:object() for layer in LAYERS for kind in ("Base","Normal","ORH")}
        rows=[("UV0",u.MaterialExpressionTextureCoordinate(coordinate_index=0),"")]
        rows += [(name,u.MaterialExpressionVertexColor(),pin) for name,pin in zip(("Moisture","Canopy","Rock","Exposure"),"RGBA")]
        rows += [(name,u.MaterialExpressionScalarParameter(parameter_name=name,default_value=value),"") for name,value in PARAMS.items()]
        rows += [(name,u.MaterialExpressionTextureObjectParameter(parameter_name=name,texture=value),"") for name,value in sources.items()]
        def witness(data):
            lib=types.SimpleNamespace(get_material_expression_input_names=lambda *_:[r[0] for r in data],
                get_inputs_for_material_expression=lambda *_:[r[1] for r in data],
                get_input_node_output_names_for_material_expression=lambda *_:[r[2] for r in data])
            return verify_wires(u,lib,None,None,PARAMS,sources)
        self.assertEqual(len(witness(rows)),23)
        for broken in (rows+[("None",None,"")],rows[:-1],rows[:1]+[("Moisture",rows[1][1],"B")]+rows[2:],
                       rows[:-1]+[(rows[-1][0],rows[-2][1],"")]):
            with self.assertRaises(AssertionError):witness(broken)
        self.assertTrue(all(hash_ok(h) for h in RETIRED.values()))
    def test_workflow_source_contract(self):
        source=(TOOL/"StudioGroundNativeWorkflow.py").read_text()
        for token in ('P.lock("worker")','source_identity(commit,work)','-AllowCommandletRendering',
                      'verify_stage(work)!=inputs','FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER',
                      'release_eligible":False','-WildwoodStudioGroundTrial'):
            self.assertIn(token,source)
        self.assertNotIn('Build.bat',source)
        self.assertNotIn('RunUAT',source)

if __name__=="__main__":unittest.main()
