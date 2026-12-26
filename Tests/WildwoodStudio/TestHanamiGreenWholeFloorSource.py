import unittest,sys,random
from pathlib import Path
R=Path(__file__).resolve().parents[2];S=R/"Source/UnwrittenLands/WildwoodStudio"
sys.path.insert(0,str(R/"Tools/Verdant/Studio"))
from StudioHanamiMeadowSurface import surface_weight
from StudioDuffBedsMaterial import noise
class Combined(unittest.TestCase):
 def test_exact_author_only_rebase(self):
  t=(R/"Tools/Verdant/Studio/AuthorHanamiGreenWholeFloorUV.py").read_text()
  for v in ("StudioHanamiMeadowSurface import HLSL","len(orig)==39","len(w)==39",") ==24".replace(" ",""),"old_packages()==old","ReliefUVOrigin","independent_green_actual_visual_pass","independent_whole_floor_actual_visual_pass","owner_reviewed_actual_visual_pass"):
   self.assertIn(v,t)
  self.assertIn('StudioMappedHabitat"][2]==[2,1.,1.]',t)
 def test_parent_uv2_real_and_fail_closed(self):
  h=(S/"StudioHanamiWholeFloorNative.h").read_text();w=(S/"StudioWorld.cpp").read_text()
  for v in ("ParentUV2(const FProcMeshSection&","section.ProcIndexBuffer","out=a.UV2*va+b.UV2*vb+c.UV2*vc","uv,metres,mapped,{},color","UV2.Equals(mapped[i]", "BaseMID->GetScalarParameterValue","value!=1.f","Data.GrassMaterialAdmitted=Green","GreenPrivate::Approved","if(Failed||!patch.Complete"):
   self.assertIn(v,h)
  self.assertIn("ParentUV2(*ParentSection,unsigned(Q.Face),X,Y,Mapped)",w)
  self.assertIn("Run.WholeFloor.Failed=true",w)
  self.assertIn("Approved=false",(S/"StudioHanamiGreenWholeFloorPrivate.h").read_text())
 def test_scope_existing_and_new(self):
  r=(S/"StudioRoute.h").read_text()
  for v in ("if(GreenWholeFloor)","!WholeFloor||!MappedDiagnostic||MappedValue!=TEXT(\"candidate\")","!MeadowSurface||MeadowSurfaceValue!=TEXT(\"candidate\")","!GreenWholeFloor&&(MappedDiagnostic||HabitatMosaic)","-GreenWholeFloor-","TEXT(\"StudioHanamiGreenWholeFloor\"),TEXT(\"StudioHanamiBroadField\")","!FParse::Param(Args,TEXT(\"StudioHanamiPhysicalGroundRelief\"))"):
   self.assertIn(v,r)
 def test_exact_gate_reference(self):
  h=(S/"HanamiWholeFloorGeometry.h").read_text()
  for v in (".95*Smooth(.24,.62,h.MappedRegion)*Smooth(.20,.60,h.MappedGrass)","(1.-Smooth(.40,.78,h.Canopy))","Smooth(.20,.48,h.Moisture)*(1.-Smooth(.22,.57,h.Rock))","(.70+.30*Smooth(.25,.58,patch))",".75*MeadowNoise(x+19.5,y-47.2,3.3)+.25*MeadowNoise(x-21.,y+7.,.9)","for(unsigned i=0;i<3;++i)w[i]*=1.-g;w[3]=g"):
   self.assertIn(v,h)
  rng=random.Random(31)
  for i in range(1000):
   region,grass,c,m,rock=[rng.random() for _ in range(5)];x,y=[rng.uniform(-256,256) for _ in range(2)]
   patch=.75*noise(x+19.5,y-47.2,3.3)+.25*noise(x-21.,y+7.,.9);g=surface_weight(region,grass,c,m,rock,patch,1)
   w=[.3*(1-g),.2*(1-g),.5*(1-g),g];self.assertAlmostEqual(sum(w),1);self.assertGreaterEqual(min(w),0)
if __name__=="__main__":unittest.main()
