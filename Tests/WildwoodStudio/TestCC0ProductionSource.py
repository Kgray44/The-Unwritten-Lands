from pathlib import Path
import re, unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class CC0ProductionSource(unittest.TestCase):
    def test_exact_native_catalog_and_live_root_data(self):
        s=(R/"CC0ProductionSources.h").read_text()
        paths=re.findall(r'TEXT\("(/Game/Foundry/StudioCC0/[^"]+/StaticMeshes/[^"]+)"\)',s)
        self.assertEqual(len(paths),28);self.assertEqual(len(set(paths)),28)
        self.assertFalse(any(re.search(r'_LOD[123]$',p) for p in paths))
        n=(R/"ForestArtNative.cpp").read_text()
        for t in ('CC0Enabled()', 'StudioCC0Production','Mesh->GetMaterial(0)->GetPathName()!=S->Material',
                  'STUDIO_CC0_SOURCE', 'STUDIO_CC0_ROOTED_BATCH', 'D[21]==float(Bounds.GetSize().Z)',
                  'SetCustomPrimitiveDataFloat(20,float(Heel.Z))','SetCustomPrimitiveDataFloat(21,float(Size.Z))',
                  'SetCustomPrimitiveDataFloat(22,float(Heel.X))','SetCustomPrimitiveDataFloat(23,float(Heel.Y))'):
            self.assertIn(t,n)
        self.assertIn('CC0(K)&&!CC0Enabled()',n)
    def test_stratified_and_fitted_role_source(self):
        s=(R/"ForestArt.h").read_text()
        roles=re.search(r'enum class Role:unsigned char \{\s*([^}]+)\}',s).group(1).strip().split(',')
        self.assertEqual(roles[:20],['Spruce','Aspen','SpruceYoung','AspenYoung','Fern','Grass','Flower','Moss','Stone','Root','Deadwood','Stump','Cliff','AlderYoung','ShrubMiddle','ShrubFringe','Nettle','LivingMoss','ScanDeadfall','ScanRoot'])
        self.assertEqual(roles[20:],['GroundBranch','GroundTuft','GroundCelandine','Count'])
        for t in (
                  'metrics&&metrics->CC0Production','RootStep=10.5','Ecology::FitsAxis(sample,h,x,y,axis,.5*length,.5*width,.22)',
                  'std::max(available/5','AdmitGroundMass(seed^0xcc027ull','TileBudget-plan.Items.size()',
                  'q.HalfLengthM=.5*length','q.HalfWidthM=.5*width','Contact::Rooted,t.Id'):
            self.assertIn(t,s)
        self.assertIn('STUDIO_CC0_TILE',(R/"StudioWorld.cpp").read_text())
if __name__=="__main__":unittest.main()
