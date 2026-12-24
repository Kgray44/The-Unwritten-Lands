import ast,pathlib,re,unittest
R=pathlib.Path(__file__).resolve().parents[2]
# Load only pure parser, not process/worker dependencies.
module=ast.parse((R/'Tools/StudioNative.py').read_text())
fn=next(n for n in module.body if isinstance(n,ast.FunctionDef) and n.name=='inspect_adaptive')
ns={'re':re};exec(compile(ast.Module(body=[fn],type_ignores=[]),'<parser>','exec'),ns)
inspect=ns['inspect_adaptive']
RLOG='''STUDIO_ADAPTIVE_TERRAIN coarse=137152 half=117730 quarter=7262 vertices=754097 triangles=1500000 budget=1500000 fine_relief_m=0.055
STUDIO_ADAPTIVE_COLLISION samples=52 seams=16 max_delta_cm=0.112 min_normal_dot=0.999
STUDIO_WORLD ready=1 version=2 seed=57494c44574f4f44 digest=0123abcd mesh_vertices=754097 triangles=1500000 water_triangles=402 arrival_m=1.0,2.0 exact_scan=1
'''
class AdaptiveReceipt(unittest.TestCase):
    def test_parser_fixture(self):
        self.assertEqual(len(inspect(RLOG+RLOG,2)[0]),2)
        for bad in ('seams=0','max_delta_cm=4.112','min_normal_dot=0.850','triangles=1500001','version=1'):
            key=bad.split('=')[0]
            changed=re.sub(r'\b'+key+r'=[.\d]+',bad,RLOG,count=1)
            with self.assertRaises(RuntimeError):inspect(changed,1)
    def test_reentry_mismatch(self):
        with self.assertRaises(RuntimeError):inspect(RLOG+RLOG.replace('0123abcd','ffffffff'),2)
if __name__=='__main__':unittest.main()
