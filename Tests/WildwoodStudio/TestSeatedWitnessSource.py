from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class SeatedWitnessSource(unittest.TestCase):
    def test_real_instance_and_collider_readback(self):
        s=(ROOT/'ForestArtNative.cpp').read_text(encoding='utf8')
        for token in ('TEXT("StudioSeatWitness")','if(SeatWitness&&!Mature(P.Kind))','Item.SkinId=Ids[I]','Item.StaticIndex=I','Item.PhysicalCollider=Colliders[I]','PhysicalCollider=Trunk','Item.SourceHeel=FVector','Actual.TransformPosition(Item.SourceHeel)'):
            self.assertIn(token,s)
        q=s.split('bool ReadNearestSeat',1)[1].split('void SetStudioWind',1)[0]
        for token in ('GetInstanceTransform(Item.SkinId,Actual,true)','GetInstanceTransform(Item.StaticIndex,Actual,true)','ExactObjectPath(SourcePackage','Surface.LineTraceComponent','Candidate.SurfaceReadback','Candidate.SeatErrorCm=FMath::Abs','Candidate.Seated=Candidate.SeatErrorCm<=1.','Proxy->IsQueryCollisionEnabled()','RootedContact=RootedTag','WPOEnabled=WPO'):
            self.assertIn(token,q)
        for token in ('SetInstanceTransform','SetCollisionEnabled','SetStaticMesh','SetEvaluateWorldPositionOffset'):
            self.assertNotIn(token,q)
        self.assertIn('return Out.NativeInstance;',q)
if __name__=='__main__':unittest.main()
