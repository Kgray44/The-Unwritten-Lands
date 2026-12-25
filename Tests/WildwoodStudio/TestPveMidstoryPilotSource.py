"""Static contracts; no PVE package, native compile, placement or asset authority."""
import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class PvePilotSource(unittest.TestCase):
 def test_strict_one_existing_slot(self):
  s=(R/'PveMidstoryPilot.h').read_text()
  for k in ('p.Id!=a.SlotId','p.Kind!=ForestArt::Role::Aspen','p.Interaction!=ForestArt::Contact::Trunk','!s.EntireHaloActual','NativeHeightM=12.16997925','NativeRootOffsetM=-.01769531','g.WidthM>s.CanonicalCrownWidthM','s.CrownClearanceRadiusM<.5*std::hypot','b.ActualWoodReadback','b.MinBarkRadiusM-b.AxisErrorM-b.UncertaintyM<s.ColliderRadiusM','cost.Sources!=8','p.Yaw,1.'):
   self.assertIn(k,s)
 def test_editor_private_no_default(self):
  s=(R/'StudioPveMidstoryPilotNative.cpp').read_text()
  for k in ('WITH_EDITOR && __has_include("StudioPveMidstoryPilotPrivate.h")','ApprovedOnePhysicalSlot','PvePilotPrivate::SlotId)!=StableId','PackageSHA1)!=70','StudioPvePilotReceipt.json','LocalPreviewRequested()','WayfinderTest-Studio-Coverage-PvePilot-','HasCachedNaniteAssemblyReferences','Meta->MeshBoneData.Num()!=int32(RawBones)','Mesh->GetBounds().GetBox()','Actual PVE bounds/source trunk-group mismatch','No private PVE pilot admission'):
   self.assertIn(k,s)
  for k in ('SavePackage','RegenerateMeshBoneDataIfNeeded','SetStaticMesh','DuplicateObject','CreatePackage'):
   self.assertNotIn(k,s)
  route=(R/'StudioRoute.h').read_text()
  self.assertIn('FParse::Value(Args,TEXT("StudioPveMidstoryPilot="),PendingPvePilot))return false;',route)
 def test_shared_existing_provider_hook_not_called(self):
  s=(R/'ForestArtNative.cpp').read_text()
  self.assertEqual(s.count('AdmitPvePilot('),1)
  for k in ('Assets.Num()!=8||PvePilotAsset.IsValid()','ReviewOne(Approval,Geometry,Slot,Budget)','ResolveReviewedReadySource(World,Fit.StableId,Error)','!AdmitAsset(*Mesh,Error)','PvePilotAsset=Mesh','Assets.Num()!=(PvePilotAsset.IsValid()?9:8)','PvePilotAsset.Reset();Assets.Empty()'):
   self.assertIn(k,s)
  self.assertNotIn('StudioPvePilot', (R/'StudioReviewedPreviewNative.cpp').read_text())
  self.assertFalse((R/'StudioPveMidstoryPilotPrivate.h').exists())
if __name__=='__main__':unittest.main()
