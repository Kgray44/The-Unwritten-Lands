from pathlib import Path
import sys,unittest
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'Tools'))
import LanternGBufferWitness as G

def log():
    rows=[]
    for site in G.SITES:
        rows.append(f'LANTERN_SITE name={site} twin=1 xyz=1,2,3 camera=-15,20 FOV=90')
        for mode in G.MODES:
            value=0 if mode=='Lit' else 1
            rows.append(f'LANTERN_BUFFER_READ requested={mode} actual={mode} visualize={value} viewmode={3 if value==0 else 18} complete=1 twin=1 digest=845b1ddb pawn=1,2,3 camera=10,20,30 rotation=-15,20,0 fov=90')
    rows.extend(f'LANTERN_ROUTE command={c} ok=1' for c in ('LanternOpen','LanternReturn','LanternLeave'))
    return '\n'.join(rows)
class GBuffer(unittest.TestCase):
    def test_exact_mode_order_and_lit_restore(self):
        result=G.inspect(log())
        self.assertEqual(tuple(result),G.SITES)
        self.assertTrue(all(tuple(x['mode'] for x in rows)==G.MODES for rows in result.values()))
        commands,_=G.route();self.assertEqual(commands.count(':Shot'),18)
        self.assertIn('r.BufferVisualizationTarget BaseColor',commands)
        self.assertTrue(commands.endswith('Genesis.BookRoute LanternLeave'))
    def test_reject_wrong_native_buffer_and_camera(self):
        for changed in (log().replace('actual=Roughness','actual=BaseColor',1),log().replace('complete=1','complete=0',1),
                        log().replace('camera=10,20,30','camera=11,20,30',1),log().replace('digest=845b1ddb','digest=11111111',1),
                        log().replace('LanternReturn ok=1','LanternReturn ok=0',1),log().replace('requested=Lit','requested=Roughness',1)):
            with self.assertRaises(ValueError):G.inspect(changed)
    def test_readonly_native_source_seam(self):
        s=(ROOT/'Source/UnwrittenLands/UI/WayfinderLanternProbe.cpp').read_text()
        probe=s.split('if (BufferProbe)',1)[1].split('if (GroundWeather)',1)[0]
        for name in ('LanternSurfaceBufferWitness','GetCurrentBufferVisualizationMode','EngineShowFlags.VisualizeBuffer','ViewModeIndex','VMI_VisualizeBuffer','VMI_Lit','LANTERN_BUFFER_READ'):
            self.assertIn(name,probe)
        for name in ('SetViewMode','SetCurrentBufferVisualizationMode','SetDynamicShadows','ConsoleCommand'):
            self.assertNotIn(name,probe)
if __name__=='__main__':unittest.main()
