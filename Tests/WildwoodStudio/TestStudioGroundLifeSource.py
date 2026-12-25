"""Static integration and scope checks; actual rendered witness remains separate."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
class GroundLifeSource(unittest.TestCase):
    def test_actual_soles_and_physical_floor_only(self):
        s=(ROOT/'WildwoodStudio/StudioGroundLifeNative.h').read_text()
        for term in ('Motion->Contacts>LastSerial','Motion->LastSupport','Surface.LineTraceComponent(Hit,Sole','Movement->CurrentFloor.HitResult.GetComponent()!=&Surface','Walker.IsLocallyControlled()','Island.GetNetMode()!=NM_Standalone','Contact.Plant(Island,Hit.ImpactPoint','Groups,Audit,LooseDamp','Contact.Tick(Delta','Site.Channel','Contact.ReleaseGroups(Groups)','Island.RainAt(Hit.ImpactPoint','StudioDust(Hit.ImpactPoint','GroundLife::LitterDamp','RootDamp,Rain','soil_moisture='):
            self.assertIn(term,s)
        self.assertNotIn('Motion->Contacts=',s)
    def test_own_real_assets_not_replace_scanned_forest(self):
        s=(ROOT/'WildwoodStudio/StudioGroundLifeNative.h').read_text()
        for term in ('/Game/UnwrittenLands/Verdant/Arbor/','FStaticMeshCompilingManager::Get().FinishCompilation(Pending)','HasValidRenderData(true)','Mesh->GetPathName()!=Path','GroundContactLitter','GetInstanceTransform(I,Actual,false)','Palette.Add','STUDIO_LIFE_TILE'):
            self.assertIn(term,s)
        self.assertNotIn('CreateMeshSection',s)
        n=(ROOT/'WildwoodStudio/StudioWorld.cpp').read_text()
        self.assertIn('if(!Canopy){',n);self.assertIn('Run.GroundLife.BuildTile',n)
        self.assertIn('Run.GroundLife.Tick',n);self.assertIn('Run.GroundLife.RetireTile',n)
        self.assertLess(n.index('StudioRun->GroundLife.End()'),n.index('for(auto* Tiles:{&StudioRun'))
    def test_dust_only_local_existing_owner_and_no_coast(self):
        n=(ROOT/'Spindrift.cpp').read_text()
        for item in ('if(!StudioFootOnly)Coast->UpdateWakes','if(!StudioFootOnly)BreakOnRock','if(!StudioFootOnly)CarryFoam','!StudioFootOnly&&Strength','Drops.Num()>=48','Coast->SampleGround(D.P,Floor,Now,nullptr)'):
            self.assertIn(item,n)
        life=(ROOT/'WildwoodStudio/StudioGroundLife.h').read_text()
        for item in ('depth>0.','wet>=.16','rain>=.025','TileCap=96','form->ReliefM','scale','std::sort'):
            self.assertIn(item,life)
if __name__=='__main__':unittest.main()
