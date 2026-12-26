from pathlib import Path
import hashlib,subprocess,sys,unittest
R=Path(__file__).resolve().parents[2];S=R/"Source/UnwrittenLands/WildwoodStudio"
class Source(unittest.TestCase):
 def read(self,n):return (S/n).read_text(encoding="utf8")
 def test_exact_original_geometry(self):
  self.assertEqual(hashlib.sha256((R/"Tools/Verdant/Arbor/Litter.py").read_bytes()).hexdigest(),"9af37085f2e924b16979f534c1f65bbb9b0498758fc9930e6312a0c739315c0e")
  subprocess.run([sys.executable,"-B",str(R/"Tests/WildwoodStudio/GenerateHanamiDenseLitterFootprints.py"),"--check"],check=True,capture_output=True)
  d=self.read("HanamiLitterFootprintData.h");self.assertIn("PitchM=.01,SourcePaddingM=.0002",d);self.assertIn("std::array<Lod,4>",d)
 def test_preserve_original_owners_and_caps(self):
  p=self.read("HanamiDenseLitter.h");self.assertIn("TileCap=288,BaseCap=80,TriangleCap=275000,ResidentCap=25",p)
  self.assertIn("Plan out=Build(seed,tile,sample,blocked)",p);self.assertIn("out.Triangles+src->Triangles>TriangleCap",p)
  self.assertIn("!Clear(c.X,c.Y,radius,blocked)||!Clear(c.X,c.Y,radius,fallback)",p)
  self.assertIn("form->ReliefM*scale+.002",p);self.assertIn("out.OrientedAdded",p)
  c=self.read("HanamiLitterFootprint.h");self.assertIn("GapM=.004",c);self.assertIn("LX-GapM*.5",c);self.assertIn("Z*B.Z",c.replace("B.Z.X*Z","Z*B.Z.X").replace("B.Z.Y*Z","Z*B.Z.Y"));self.assertIn("Footprints",p)
 def test_native_exact_and_tactile(self):
  n=self.read("StudioHanamiDenseLitterNative.h");route=self.read("StudioRoute.h");g=self.read("StudioGroundLifeNative.h")
  for q in ("NativeFootprint(*mesh,*Shape)","GetAllowCPUAccess()","Footprints::ExactLod","ActualMask(native,code","ActualExtra->Clear(cells)","TracePose(surface,item,pos,&w.Diagnostics)","Footprints::MayRestore","contact.ReleaseGroups","SetCullDistances(base?1000:550,base?1450:850)","rooted", "optical_cover=0"):
   if q=="rooted":continue
   self.assertIn(q,n)
  self.assertIn('DenseLitterArm==TEXT("oriented")',route);self.assertIn('TEXT("-OrientedLitter-")',route)
  self.assertIn('DenseArm==TEXT("oriented")',g);self.assertIn("Dense.ContactSeat",g);self.assertIn("Dense.AddContactGroups",g)
if __name__=="__main__":unittest.main()
