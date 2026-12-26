"""Measured static scan pinning is exact, world-owned and never a live fallback."""
from pathlib import Path
import unittest
class ValidatedScanLeaseSource(unittest.TestCase):
    def test_scope_roster_and_lifetime(self):
        root=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
        s=(root/"ForestArtNative.cpp").read_text()
        h=(root/"ForestArtNative.h").read_text()
        predicate=s.split("static bool RetainMeasuredScanForRichFixture",1)[1].split("bool MeasureNativeCrowns",1)[0]
        for q in ("HanamiPreview02RichMapComposite()","FApp::IsUnattended()","Role::AlderYoung:return VariantIndex==2","Role::ShrubFringe:return VariantIndex==1||VariantIndex==2","Role::Nettle:return VariantIndex<=3","Role::LivingMoss:return VariantIndex==0||VariantIndex==3||VariantIndex==4||VariantIndex==6||VariantIndex==7","Role::ScanRoot:return VariantIndex==0","MeasuredScanLeaseCap=13"):
            self.assertIn(q,predicate)
        self.assertIn("TMap<uint32,TStrongObjectPtr<UObject>> ValidatedStaticScans;",h)
        self.assertIn("Measured.Scans[R][V]=Size;\n            if(RetainMeasuredScanForRichFixture(K,V)&&!Wind.RetainValidatedStaticScan",s)
        self.assertIn("RetainedScan?Wind.FindValidatedStaticScan(*Owner.GetWorld(),Group.Kind,Group.Variant):Resolve<UStaticMesh>(Package)",s)
        self.assertIn("if(RetainedScan&&(!Art||Art->IsCompiling()))return Fail",s)
        pair=s.split("bool FStudioWindModeLease::RetainValidatedStaticScan",1)[1].split("void FStudioWindModeLease::End()",1)[0]
        for q in ("IsInGameThread()","OwnerWorld.Get()!=&World","ValidatedStaticScans.Num()>=MeasuredScanLeaseCap","ValidatedStaticScans.Contains(ScanKey)","Mesh.GetPathName()!=ExactObjectPath","ValidatedStaticScans.Add(ScanKey,TStrongObjectPtr<UObject>(&Mesh))","!Mesh->IsCompiling()","Mesh->HasValidRenderData(true)"):
            self.assertIn(q,pair)
        for forbidden in ("LoadObject<","FinishCompilation(","NewObject<","AddToRoot","Async(","SetMaterial("):
            self.assertNotIn(forbidden,pair)
        end=s.split("void FStudioWindModeLease::End()",1)[1].split("void SetStudioWind",1)[0]
        self.assertLess(end.index("ValidatedStaticScans.Empty();"),end.index("OwnerWorld.Reset()"))
if __name__=="__main__":unittest.main()
