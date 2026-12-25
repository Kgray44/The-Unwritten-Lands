"""Source-only alpha-edge A/B/C scope and actual geometry/render gates."""
from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
def src(rel):return (R/rel).read_text(encoding='utf8')
class Binding(unittest.TestCase):
 def test_opt_in_only_and_exact_assets(self):
  s=src('WildwoodStudio/StudioBermudaAlphaEdge.h');n=src('WildwoodStudio/StudioBermudaTrialNative.cpp')
  for token in ('Arm::Ordinary','Arm::Reference','Arm::Invalid','Arm::PadOnly','Arm::PadRepair','WayfinderTest-Studio-Coverage-Bermuda-AlphaEdge-','!FParse::Param(Args,TEXT("StudioBermudaMicroPacking"))','!FParse::Param(Args,TEXT("StudioBermudaMeasuredPacking"))','!FParse::Param(Args,TEXT("StudioBermudaOrganicBeds"))','!FParse::Param(Args,TEXT("StudioCanopyTransect"))'):
   self.assertIn(token,s)
  self.assertIn('if(!BermudaAlphaEdge::Scoped(AlphaArm,TrialArgs,FPaths::GetCleanFilename(Dir)))return false;',n)
  self.assertIn('for(const auto& Seal:BermudaAlphaEdge::Seals)if(!Match(FPaths::ProjectDir()/Seal.File,Seal.SHA1))return false;',n)
  self.assertIn('Art->GetMaterial(0)->GetPathName()!=MaterialPath',n)
  self.assertIn('Selected->GetMaterial(0)->GetPathName()!=ExpectedAlphaMaterial',n)
  self.assertIn('!Mat||Mat->GetPathName()!=AlphaMaterial||Mat->GetBlendMode()!=BLEND_Masked||!Mat->IsTwoSided()',n)
  self.assertIn('ReadRootBuffer(*Art,RootData)',n)
  self.assertIn('Transforms.Num()*int32(ExactTriangles),MeshPath,*Batch->GetMaterial(0)->GetPathName()',n)
 def test_independent_scope_union(self):
  a=src('WildwoodStudio/StudioBermudaAlphaEdge.h')
  self.assertIn('!FParse::Param(Args,TEXT("StudioBermudaFeatheredBeds"))',a)
  for path in ('StudioGroundNative.cpp','StudioShrubOpticalNative.cpp','StudioSSSTrial.h'):
   text=src('WildwoodStudio/'+path)
   for flag in ('StudioBermudaAlphaArm','StudioBermudaAlphaBuffer'):
    self.assertIn('TEXT("'+flag+'=")',text)
    self.assertIn('TEXT("'+flag+'")',text)
  self.assertIn('AlphaArm==BermudaAlphaEdge::Arm::Ordinary&&!BermudaAlphaEdge::Scoped',src('WildwoodStudio/StudioBermudaTrialNative.cpp'))
 def test_actual_buffer_restore_and_full_texture_residency(self):
  u=src('UI/WayfinderStudioCoverageReview.cpp');r=src('Radiance/Raster.cpp')
  for token in ('BermudaAlphaBuffer!=TEXT("BaseColor")','!BBufferHeld()||BStage!=4','STUDIO_BERMUDA_ALPHA_BUFFER_COMMIT','BBufferPrepared=false','BPreviousBuffer','SetViewMode(VMI_Lit)','GetNumResidentMips()!=T->GetNumMips()','BermudaAlphaEdge::Diffuse(AlphaArm)','STUDIO_BERMUDA_ALPHA_EDGE_TEXTURE'):
   self.assertIn(token,u)
  self.assertIn('StudioBermudaAlphaArm=',r);self.assertIn('STUDIO_MATERIAL_RENDER_FAMILY',r)
  self.assertIn('MatchesTransport(Family)',r)
  self.assertIn('StudioBermudaAlphaArm=',src('WildwoodStudio/StudioRoute.h'))
if __name__=='__main__':unittest.main()
