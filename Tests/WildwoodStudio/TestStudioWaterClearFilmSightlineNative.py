"""Synthetic parser/source fixtures only; no actual UE or C++ compiler."""
import math,unittest
from pathlib import Path
from StudioWaterClearFilmSightlineEvidence import geometry
ROOT=Path(__file__).resolve().parents[2]
def row(cosine,depth,sd):
    sin=math.sqrt(1-cosine*cosine);w=math.sqrt(1-(sin/1.333)**2);travel=depth/w
    f=lambda *a:",".join(str(x)for x in a)
    return dict(triangle="3",dry_capsule="1",actual_ground="1",actual_water="1",air_collision_clear="1",water_collision_clear="1",raster_visibility_pending="1",
        surface_depth_m=str(sd),bed_depth_m=str(depth),path_m=str(travel),air_cos=str(cosine),water_cos=str(w),water_error_cm="0",bed_error_cm="0",capsule_floor_gap_cm="1",
        eye=f(-sin*100,0,cosine*100),surface=f(0,0,0),bed=f(sin/1.333*travel*100,0,-depth*100))
class ActualSightline(unittest.TestCase):
    def test_snell_and_deep_hold(self):
        for i,args in enumerate(((.8,.15,.15),(.3,.2,.2),(.3,3.,3.))):geometry(row(*args),i)
        with self.assertRaises(ValueError):geometry(row(.3,.915,.915),2)
        q=row(.3,3.,3.);q["water_cos"]=".4"
        with self.assertRaises(ValueError):geometry(q,2)
        q=row(.3,3.,3.);q["water_collision_clear"]="0"
        with self.assertRaises(ValueError):geometry(q,2)
    def test_native_scope_preserves_existing_owner(self):
        world=(ROOT/"Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp").read_text()
        ui=(ROOT/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text()
        native=world.split("namespace WildwoodStudio::ClearFilmNativeSightline",1)[1]
        for marker in ("GetRosewaterLayout","ClearFilmSightline::Find","GetProcMeshSection(0)","A.UV2.X","LineTraceComponent","OverlapBlockingTestByChannel","LineTraceSingleByChannel","ActualBedDepth<2.","Set.Complete()","FloorGap"):
            self.assertIn(marker,native)
        self.assertNotIn("SetMaterial(",native)
        self.assertNotIn("SetScalarParameterValue",native)
        route=ui.split('if(FParse::Param(Args,TEXT("StudioWaterClearFilmSightline")))',1)[1].split('if(FParse::Param(Args,TEXT("StudioMixedForestWalk"))',1)[0]
        for marker in ("StudioCoverageResident","StudioGroundTextureReadback","CaptureReady.Poll","FScreenshotRequest","SightView()","SightDeadline","Validate(*Site,*Walker"):
            self.assertIn(marker,route)
        self.assertNotIn("SetMaterial(",route)
    def test_prefix_is_explicit_separate(self):
        base=ROOT/"Source/UnwrittenLands/WildwoodStudio"
        for f in ("StudioWaterWeatherWitness.h","StudioWaterClearFilmWitness.h"):
            t=(base/f).read_text();self.assertIn("StudioWaterClearFilmSightline",t);self.assertIn("WayfinderTest-Studio-Coverage-Biome-HanamiNative-WaterClearFilm-",t);self.assertIn("WayfinderTest-Studio-Coverage-WaterAB-",t)
if __name__=="__main__":unittest.main()
