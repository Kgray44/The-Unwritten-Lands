import ast,pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
class Scenic(unittest.TestCase):
    def test_actual_authority_and_reference_color(self):
        w=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        h=(R/'Source/UnwrittenLands/Horizon.cpp').read_text()
        p=(R/'Source/UnwrittenLands/WildwoodStudio/StudioArrivalPlan.h').read_text()
        self.assertIn('RankStudioArrival(Run.PopulationSeed,ArrivalSample,Run.Crowns,176,Run.Biome.Active())',w)
        self.assertIn('FLinearColor(V.Moisture,V.Canopy,V.Rock,V.Exposure):FLinearColor::White',w)
        self.assertIn('Island->StudioWorld?Island->StudioArrivalYaw():0.',h)
        self.assertIn('Player->SetControlRotation(LandingFacing)',h)
        self.assertIn('PlanTile(seed,tx+dx,ty+dy,sample,Clear,&crowns,false,true,false,mapped)',p)
        self.assertIn('scenic=near>=5&&ahead>=5&&rooted>=6&&species==2',p)
    def test_actual_settled_frames_and_color_mode(self):
        u=(R/'Source/UnwrittenLands/UI/WayfinderStudioReview.cpp').read_text()
        t=(R/'Tools/StudioNative.py').read_text();ast.parse(t)
        self.assertIn('GFrameCounter<StudioResidentFrame+180',u)
        self.assertIn('StudioArrivalResident(Near,Canopy)',u)
        self.assertIn('STUDIO_RENDER_COLD',u);self.assertIn('STUDIO_RENDER_SETTLED',u)
        self.assertIn('actual safe mixed-forest scenic arrival plan missing'.lower(),t.lower())
        self.assertIn('StudioArrivalCold',t);self.assertIn('StudioReenteredCold',t)
        self.assertIn('STUDIO_GROUND_VERTEX_COLOR',t)
if __name__=='__main__':unittest.main()
