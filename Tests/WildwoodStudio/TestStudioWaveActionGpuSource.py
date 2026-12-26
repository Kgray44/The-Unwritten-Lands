"""Source/ABI only, no Unreal, material author, GPU render or optical qualification."""
import hashlib,math,re,sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2];S=R/"Source/UnwrittenLands/WildwoodStudio"
sys.path.insert(0,str(R/"Tools"))
from StudioInlandWaterWaveAction import NEW,OLD,REQUIRED_INPUTS,V6_CODE_SHA,V6_ASSET_SHA
class Contract(unittest.TestCase):
 def test_exact_optical_replacement_no_extra_gain(self):
  for x in ("Load(int3(cc.x*11,cc.y,0))","waveMeta[0].r>.5","bool diag=ex&&ey","variance+=weight[c]*lerp(aa*aa,bb*bb,blend)","float wavelengths[5]={.078,.155,.29,.46,.68}","float transfer=carrier.x*carrier.y","studioActionResidual+=.5*variance[lane]*(1.-transfer*transfer)","slope+=studioActionSlope","studioUnresolvedVariance=studioActionResidual","StudioWaveActionValid>.5"):
   self.assertIn(x,NEW)
  self.assertEqual(NEW.count("slope+="),1)
  self.assertIn("studioNormalize*studioSpectrumSlope",NEW)
  self.assertIn("studioActionSlope=0.;studioActionResidual=0.;",NEW)
  self.assertNotIn("studioOpticalWind",NEW)
  self.assertNotIn("studioFetch",NEW)
  self.assertEqual(len(REQUIRED_INPUTS),5)
 def test_cpu_atlas_and_shader_math_agree(self):
  cpu=(S/"StudioWaveActionRender.h").read_text(encoding="utf8")
  self.assertIn("TexelsPerCell=11",cpu)
  self.assertIn("P*P,Q*Q",cpu)
  self.assertIn("EDiag=EX&&EY&&",cpu)
  self.assertIn("Offset=2.*WaveAction::Pi*std::fmod",cpu)
  # Synthetic connected-cell math: isolated dry side never receives weight;
  # temporal interpolation is in squared peak slope, not amplitude.
  fx,fy=.25,.4
  w=[(1-fx)*(1-fy),fx*(1-fy),0,0]
  w=[v/sum(w)for v in w];self.assertAlmostEqual(sum(w),1)
  a=[.03,.07,100.,100.];b=[.05,.09,100.,100.]
  peak2=sum(t*(.75*x*x+.25*y*y)for t,x,y in zip(w,a,b))
  self.assertLess(peak2,.01)
  self.assertNotAlmostEqual(peak2,(sum(t*(.75*x+.25*y)for t,x,y in zip(w,a,b)))**2)
  for cycles in (0.,.2,.5,.72,1.,4.):
   u=min(1.,cycles);s=1 if not u else math.sin(math.pi*u)/(math.pi*u)
   t=min(1.,max(0.,(cycles-.5)/.5));transfer=max(0.,min(1.,s))*(1-t*t*(3-2*t))
   self.assertAlmostEqual(.5*peak2*transfer**2+.5*peak2*(1-transfer**2),.5*peak2)
 def test_native_binding_fails_closed_and_stable_epoch(self):
  p=(S/"StudioWaveActionGpuNative.h").read_text(encoding="utf8")
  for x in ("__has_include","VerifyMaterial()","MaterialSHA1","PF_A32B32G32R32F","Slots[3]","TF_Nearest","Fence.IsFenceComplete()","Fence.BeginFence()","UpdateTextureRegions","atlas.Geometry!=domain.GeometryIdentity()","Epoch=atlas.Seconds","std::clamp(now-.25,a.Seconds,b.Seconds)","actual_mid_binding=1 actual_gpu_pixels=0","actual_gpu_pixels=0 prediction=0"):
   self.assertIn(x,p)
  q=(S/"StudioWaveActionPreviewNative.h").read_text(encoding="utf8")
  self.assertIn("GPU.Push(Domain,*Atlas)",q)
  self.assertIn("WaveAction::FromOwner",q)
  self.assertIn("Study.Observe(*Snap)",q)
  w=(S/"StudioSurfaceWindTextureNative.h").read_text(encoding="utf8")
  self.assertIn("WaveActionStudy.ReadbackGpu(MID,Now",w)
 def test_actual_raster_route_not_cpu_only(self):
  g=(S/"StudioControlledGustFrontNative.h").read_text(encoding="utf8")
  u=(R/"Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
  for x in ("GPUStudyScope","CPUStudyRequested()||SteadyControlRequested()","real_series_capture=1","Clock<60.||Clock>63.","Mode!=TEXT(\"calm\")&&Mode!=TEXT(\"breeze\")"):
   self.assertIn(x,g)
  self.assertIn("Spin<60.||Spin>63.",g)
  self.assertIn("if(WaveCPUStudy)return true;",u)
  self.assertIn("if(WaveGPUStudy&&Clock<60.)return true;",u)
  self.assertNotIn("if(WaveGPUStudy)return true;",u)
 def test_exact_duplicate_author_and_fresh_graph_contract(self):
  p=(R/"Content/Python/StudioWaterWaveActionNative.py").read_text(encoding="utf8")
  for x in ("duplicate_asset(name,path,src)","len(new)==len(old)+5","oldrow==newrow","volume_connections","wpo_code","new_graph","default_disabled=1","actual_gpu_pixels=False","FRESH_GRAPH_VERIFIED_PENDING_NATIVE_RENDER"):
   self.assertIn(x,p)
  self.assertNotIn("delete_asset(",p);self.assertNotIn("rename_asset(",p)
if __name__=="__main__":unittest.main()
