from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
S=R/"WildwoodStudio"
class HydraulicWaterSource(unittest.TestCase):
    def test_terrain_intents_and_stage_authority_separate(self):
        a=(S/"StudioAdaptiveField.h").read_text()
        self.assertIn("Q.HeightM-Q.WaterSurfaceM<.25",a)
        self.assertIn("V.HeightM=float(Q.HeightM);V.WaterM=float(Q.MeshWaterSurfaceM)",a)
        t=(S/"StudioTerrain.h").read_text()
        self.assertLess(t.index("out.Micro+=out.Fine;out.Height+=out.Micro"),t.index("out.MeshWater=R.SeaLevelM"))
        self.assertIn("stageDistance<stageWidth+1.3&&stage>out.Height",t)
        self.assertIn("out.MeshWaterSpill=wet&&stageDistance>=stageWidth",t)
        self.assertIn("surface=HydraulicTerrainReady?hydraulicSurface:originalSurface",t)
        self.assertIn("v.A!=nearestA&&v.A!=nearestB&&v.B!=nearestA&&v.B!=nearestB",t)
        self.assertIn("offset=width+1.3+.001",t)
        self.assertIn("out.Water>out.Height&&out.Pond",t)
        self.assertIn("std::min(stage,out.Height-.025)",t)
        self.assertIn("edge=next.SurfaceAt(px,py,false)",t)
        self.assertIn("design-bankTerrain+.035",t)
        self.assertIn("b.MeshWaterStageM=std::min(b.MeshWaterStageM,a.MeshWaterStageM)",t)
        self.assertIn("lowerBasin(n.PondBasin,stage)",t)
        self.assertIn("for(const auto id:outletBasins[u])lowerBasin(id,stage)",t)
        self.assertIn("next.G[v].MeshPondStageM=basins[id].Stage",t)
        self.assertIn("raw-drop*Smooth(.06,.45,pond)",t)
    def test_actual_mesh_clipping_and_material(self):
        m=(S/"StudioWaterMesh.h").read_text()
        for x in ("double(v.WaterM)-double(v.HeightM)", "a.P.Depth/(a.P.Depth-b.P.Depth)", "key(indices[i+n],indices[i+(n+1)%3])", "v.NX+=nx;v.NY+=ny;v.NZ+=nz"):
            self.assertIn(x,m)
        w=(S/"StudioWorld.cpp").read_text()
        for x in ("BuildWaterMesh(Run.Mesh,true)", "P.W>P.H+.025", "BindHydraulicSections(*Sea", "STUDIO_HYDRAULIC_MESH", "STUDIO_HYDRAULIC_RAPIDS", "Sea->SetMaterial(HydraulicRoleIndex,StreamWater)"):
            self.assertIn(x,w)
        native=(S/"StudioWaterNative.h").read_text()
        for x in ("UV.Emplace(-2.,0.)","Coast::WetAreaGain(P.Depth)","DepthRole.Emplace(P.Depth,0.)", "Tints.Emplace(.5f,.5f,float(FMath::Clamp(P.Depth/.11,0.,1.)),0.f)", "Geometry.UnsupportedFaceCount!=0", "VerifyHydraulicSectionSource", "Actual->ProcIndexBuffer[I]!=uint32(Expected.LocalIndices[I])"):
            self.assertIn(x,native)
        witness=(S/"StudioHydraulicWitness.h").read_text()
        for x in ("Sea.GetNumSections()!=HydraulicSectionCount", "VerifyHydraulicSectionSource(Sea,Role", "FMath::Abs(Actual.UV2.Y)>1.e-6", "RoleWitnesses[Role]", "Terrain.LineTraceComponent", "CheckContact(ActorFrame.TransformPosition(P.Local)"):
            self.assertIn(x,witness)
        i=(R/"Island.cpp").read_text(encoding="utf8")
        self.assertIn('if (StreamWater&&!StudioRun) StreamWater->SetScalarParameterValue(TEXT("Runoff"),LastWetness)',i)
        self.assertIn('if (StreamWater) StreamWater->SetScalarParameterValue(TEXT("RainIntensity"),Rain)',i)
if __name__=="__main__":unittest.main()
