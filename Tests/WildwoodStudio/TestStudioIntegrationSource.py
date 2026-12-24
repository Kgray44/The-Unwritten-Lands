"""Source-only native integration guard. Not evidence of an actual Unreal playtest."""
import ast
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"Source/UnwrittenLands"
def read(path):return (SRC/path).read_text(encoding="utf8")
class StudioIntegration(unittest.TestCase):
    def test_route_isolated_from_ordinary_and_saved_world(self):
        route=read("WildwoodStudio/StudioRoute.h")
        for x in ("WildwoodStudioProject","SaveToUserDir","StudioPlayerProfile","WayfinderTest-Studio-","IsUnderDirectory","NM_Standalone","URL.HasOption"):
            self.assertIn(x,route)
        menu=read("UI/WayfinderMenu.cpp")
        self.assertIn('Add(TEXT("Wildwood"),',menu)
        self.assertIn('TEXT("Wildwood \\u2014 Lantern Hollow")',menu)
        self.assertIn('Add(TEXT("Wildwood Studio")',menu)
        self.assertIn('OpenLevel(PC,WildwoodStudio::Level,true,WildwoodStudio::Option)',menu)
        self.assertIn('Return to Windward',menu)
        self.assertIn('!It->StudioWorld',read("Waymark.cpp"))
        self.assertIn('!Island->StudioWorld',read("Waymark.cpp"))
        self.assertIn('if(StudioWorld)return StudioLanding',read("Island.cpp"))
    def test_collision_water_and_mesh_are_same_surface(self):
        build=read("WildwoodStudio/StudioWorld.cpp")
        for x in ('Run.Field.Build(Spec)','StudioN=512','StudioCell=1.',
                  'BuildStudioAdaptive(Run.Field,Run.Mesh,Plan)','Run.Mesh.Query(X,Y)','Run.Mesh.Vertices()',
                  'Run.Mesh.Indices()','ValidateAdaptiveCollision(Run,Plan,*Surface)',
                  'CreateMeshSection_LinearColor(0,Pos,Triangles,Normals',
                  'Surface->SetCollisionProfileName(TEXT("BlockAll"))',
                  'Contact->MeanDepth=(P.W-P.H)*100.',
                  'BuildWaterMesh(Run.Mesh,true)','BindHydraulicSections(*Sea,HydraulicMesh,HydraulicRoles','Query(*StudioRun',
                  'SetStudioWind','std::erase_if(Plan.Items','FarLayer(P)!=Canopy',
                  'RetireTile(*this','WildwoodStudio::GroundMaterial()'):
            self.assertIn(x,build)
        water_native=read('WildwoodStudio/StudioWaterNative.h')
        for token in ('Component.CreateMeshSection_LinearColor(Role,Pos,Expected.LocalIndices','VerifyHydraulicSectionSource(Component,Role,Source,Expected)','Geometry.UnsupportedFaceCount!=0','SubmittedFaces==int32(Source.Faces)','Actual->ProcIndexBuffer[I]!=uint32(Expected.LocalIndices[I])','FMath::Abs(A.UV2.Y)>1.e-6'):
            self.assertIn(token,water_native)
        self.assertNotIn('PlantWildwood()',build)
        self.assertNotIn('ComparisonFloor(',build)
        self.assertIn('if(StudioWorld)return StudioGround',read("Water.cpp"))
    def test_copy_is_local_and_distinct(self):
        p=ROOT/"Tools/StudioProject.py"
        s=p.read_text(encoding="utf8");ast.parse(s)
        for x in ('WildwoodStudioRuntime','StudioPlayerProfile','30*1024**3',
                  'GIT_LFS_SKIP_SMUDGE="1"','GIT_INDEX_FILE','LP.requested(ROOT,env)',
                  '333-request.json','ticket!=expected','LP.verify_aspen_ticket',
                  'with Package.lock("studio-copy")','target.open("xb")',
                  'if target.exists():raise RuntimeError','LP.configure_renderer',
                  '"package_built":False'):
            self.assertIn(x,s)
    def test_native_route_proof_not_replaced_by_source(self):
        probe=read("UI/WayfinderStudioReview.cpp")
        for x in ("Slate.ProcessKeyDownEvent", "PC->InputKey", "GetCharacterMovement()->IsMovingOnGround()",
                  'Go(TEXT("Explore Verdant Valleys"))','Go(TEXT("Wildwood Studio"))',
                  'Go(TEXT("Enter Wildwood Studio"))','Go(TEXT("Leave Wildwood Studio"))',
                  "Site->Digest!=FirstDigest","Site->WorldId==FirstWorldId","!NoSaves()",
                  "FScreenshotRequest::RequestScreenshot"):
            self.assertIn(x,probe)
        self.assertNotIn("Menu->Choose",probe)
        native=(ROOT/"Tools/StudioNative.py").read_text(encoding="utf8")
        ast.parse(native)
        for x in ('with P.lock("worker")',"P.ACTIVE.exists() or P.PENDING.exists()",
                  "foreign_native(owner)",'STUDIO_REVIEW_LOCAL PASS','LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW',
                  'inspect_adaptive(data,2)','524288<faces<=budget','Duplicate native frames',"studio-copy.json"):
            self.assertIn(x,native)

if __name__=="__main__":unittest.main()
