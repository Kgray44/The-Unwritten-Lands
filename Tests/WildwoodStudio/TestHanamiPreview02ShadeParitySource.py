import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class Preview02ShadeParity(unittest.TestCase):
    def test_typed_admission_matches_actual_v8_planner_without_weakening_physical_gates(self):
        world=(ROOT/'StudioWorld.cpp').read_text()
        self.assertIn('if(WildwoodStudio::HanamiPreview02Scope()||WildwoodStudio::HanamiSpringHabitatV8Scope()){',world)
        self.assertIn('Run.Crowns.HanamiSpringHabitatV8=true;',world)
        native=(ROOT/'ForestArtNative.cpp').read_text()
        block=native.split('if(P.Group==Assembly::ShadeUnderstory||P.Group==Assembly::ShadeCoverage)',1)[1].split('if(Group.Items[I].MossColony',1)[0]
        self.assertIn('P.Group==Assembly::ShadeCoverage?ShadeCoverageScope(FCommandLine::Get()):',block)
        self.assertIn('ShadeUnderstoryScope(FCommandLine::Get())||WildwoodStudio::HanamiPreview02Scope()||HanamiSpringHabitatV8Scope()',block)
        for gate in ('!ShadePopulationAdmitted','!P.Id','P.Interaction!=Contact::Rooted','P.GroundCanopyLight<0.','P.GroundCanopyLight>.78','P.Scale<.86','P.Scale>1.040001','P.Kind!=Role::Fern','P.Kind!=Role::ShrubMiddle','P.Kind!=Role::ShrubFringe','P.Kind!=Role::Nettle','Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision','!Batch->bEvaluateWorldPositionOffset','Batch->CanEverAffectNavigation()','TerrainSurface->LineTraceComponent','FVector::Dist(RootHit.ImpactPoint,Point)>.10'):
            self.assertIn(gate,block)
        self.assertIn('ActualShadeRoles[ShadeRoleIndex(P.Kind)]',block)
        self.assertIn('if(ShadeUnderstoryScope(FCommandLine::Get())||WildwoodStudio::HanamiPreview02Scope()||AreaCount)',native)
        self.assertIn('ActualShadeUnderstory!=Plan.ShadeUnderstoryAccepted',native)
        self.assertIn('ActualShadeRoles!=Plan.ShadeUnderstoryRoles',native)
if __name__=='__main__':unittest.main()
