import unittest,math
from pathlib import Path
class SkyVisibility(unittest.TestCase):
    def test_cube_projected_hemisphere_quadrature(self):
        n=128;step=2/n;total=0.
        for face in range(5):
            for y in range(n):
                for x in range(n):
                    a=-1+(x+.5)*step;b=1-(y+.5)*step;l=math.sqrt(1+a*a+b*b)
                    z=(1 if face==0 else b)/l
                    if z>0:total+=z*step*step/(l*l*l)
        self.assertLess(abs(total-math.pi),.01)
    def test_tilted_surface_normal_six_face_projection(self):
        n=64;step=2/n;normal=(.4,.1,math.sqrt(.83));total=0.
        faces=lambda a,b:((a,b,1),(1,a,b),(-1,a,b),(a,1,b),(a,-1,b),(a,b,-1))
        for y in range(n):
            for x in range(n):
                a=-1+(x+.5)*step;b=1-(y+.5)*step;l=math.sqrt(1+a*a+b*b)
                for ray in faces(a,b):
                    dot=sum(a*b for a,b in zip(ray,normal))/l
                    total+=max(0,dot)*step*step/(l*l*l)
        self.assertLess(abs(total-math.pi),.01)
    def test_actual_depth_and_private_scope(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/StudioSkyVisibility.h").read_text()
        for token in ("WITH_EDITOR && UE_BUILD_DEVELOPMENT","StudioSkyVisibility","SCS_SceneDepth","PF_A32B32G32R32F","RCM_MinMax","ReadLinearColorPixels","STUDIO_SKY_CALIBRATION","STUDIO_SKY_VISIBILITY","Capture->DestroyComponent()"):
            self.assertIn(token,s)
        self.assertNotIn("SetIntensity",s)
        for token in ("Terrain.LineTraceComponent","Hit.GetComponent()!=&Terrain","Hit.ImpactNormal","Hit.ImpactPoint+Normal*10.","DotProduct(Ray,ReceiverNormal)","STUDIO_GROUND_SKY_RECEIVER"):
            self.assertIn(token,s)
    def test_bounded_actual_capture_gate(self):
        root=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
        ready=(root/"WildwoodStudio/StudioCaptureReadiness.h").read_text()
        route=(root/"UI/WayfinderStudioCoverageReview.cpp").read_text()
        for token in ("GetNumRemainingJobs","GetNumRemainingAssets","IsCompiling","Consecutive<8","STUDIO_CAPTURE_READY"):
            self.assertIn(token,ready)
        self.assertIn("WidePostDiagnostic",route)
        self.assertIn("StageDeadline",route)
        self.assertNotIn("FinishAllCompilation",ready)
        self.assertIn("StudioCoverageResident(FVector2D(ActualLocal.X,ActualLocal.Y)",route)
        self.assertIn("ResidentReseated=true",route)
        self.assertIn("required_near_radius=4 required_canopy_radius=8",route)
        self.assertNotIn("StudioCoverageResident(Anchor.LocalM",route)
        hyd=route[route.index("const auto HydraulicResidentSeat="):route.index("const auto ReadLighting=")]
        for token in ("StudioCoverageResident(FVector2D(ActualLocal.X,ActualLocal.Y)", "ResidentReseated=true", "HydraulicResidentSeat(-4.)", "HydraulicResidentSeat(-35.)", "STUDIO_HYDRAULIC_SEAT_RESIDENCY", 'IsCaptureReady(TEXT("Wide"))', 'IsCaptureReady(TEXT("Walked"))', 'IsCaptureReady(TEXT("Low"))', 'IsCaptureReady(TEXT("Shifted"))'):
            self.assertIn(token,hyd)
        world=(root/"WildwoodStudio/StudioWorld.cpp").read_text()
        self.assertIn("STUDIO_COVERAGE_MISSING_TILE",world)
        self.assertIn("required_canopy_radius=8",route)
        self.assertIn("STUDIO_COVERAGE_TIMEOUT",route)
if __name__=="__main__":unittest.main()
