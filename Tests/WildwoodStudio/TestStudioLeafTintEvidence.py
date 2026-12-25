import sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'Tools/Verdant/Studio'))
from StudioLeafTintEvidence import inspect_alpha
spruce='STUDIO_SURFACE_LEAF_TINT scene=Forest shot=Wide source=/Game/TreeA slot=1 species=1 neutral=1 authored=.350521,.436014,.5,1 actual=.350521,.436014,.5,0 shared_mid=42 parent_exact=1'
aspen='STUDIO_SURFACE_LEAF_TINT scene=Forest shot=Wide source=/Game/TreeB slot=1 species=2 neutral=0 authored=.515625,.44875,.315058,1 actual=.515625,.44875,.315058,1 shared_mid=0 parent_exact=1'
class LeafTintEndpoint(unittest.TestCase):
 def test_exact_alpha_only_and_preserved_species(self):
  r=inspect_alpha(spruce+'\n'+aspen+'\n'+spruce.replace('shot=Wide','shot=Ground'),'SpruceNeutral');self.assertEqual(r['shared_mid_ids'],{'1':[42],'2':[0]});self.assertFalse(r['rendered_color_qualified'])
 def test_reject_rgb_and_unshared_and_absent(self):
  for raw in (spruce.replace('actual=.350521','actual=.45'),spruce+'\n'+spruce.replace('shot=Wide','shot=Ground').replace('mid=42','mid=93'),aspen,spruce.replace('parent_exact=1','parent_exact=0')):
   with self.assertRaises(ValueError):inspect_alpha(raw,'SpruceNeutral')
 def test_source_safe_and_shared(self):
  w=ROOT/'Source/UnwrittenLands/WildwoodStudio';h=(w/'StudioLeafTintEndpoint.h').read_text(encoding='utf8');c=(w/'ForestArtNative.cpp').read_text(encoding='utf8');r=(w/'StudioRoute.h').read_text(encoding='utf8');section=c.split('bool FStudioWindModeLease::ApplyLeafTint')[1].split('void FStudioWindModeLease::End')[0]
  self.assertIn('FLinearColor Tint(ForceInit),Controls(ForceInit);',section);self.assertIn('FLinearColor Actual(ForceInit),ActualControls(ForceInit);',section)
  self.assertEqual(section.count('SetVectorParameterValue'),1);self.assertIn('TEXT("BaseColor Tint"),EndpointTint(Tint,true)',section);self.assertIn('LeafTintMaterials.Find(SpeciesId)',section);self.assertIn('GetNaniteOverride()!=nullptr',section);self.assertIn('LeafTintMaterials.Empty()',c);self.assertIn('if(bNeutral)Source.A=0.f',h);self.assertIn('StudioLeafTintWitness',r);self.assertIn('StudioLeafTintEndpoint=',r)
if __name__=='__main__':unittest.main()
