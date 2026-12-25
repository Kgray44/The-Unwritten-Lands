"""Equation extraction from actual C++ source; native/portable C++ still separate."""
import math,re,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
SOURCE=(ROOT/"GroundCanopyResponse.h").read_text()
def unit(v):return max(0.,min(1.,v))
def curve(a,b,v):
    t=unit((v-a)/(b-a));return t*t*(3.-2.*t)
def extract(name):
    m=re.search(r"(?:const double |r\.)"+name+r"=([^;]+);",SOURCE)
    if not m:raise ValueError(name)
    value=m[1].split(",shade=")[0] if name=="open" else m[1]
    return compile(value.replace("GroundUnit","unit").replace("GroundCurve","curve"),name,"eval")
def response(light,patch=.74,local=.7,moisture=.62,rock=.1,slope=.08,exposure=.45,fern=.75):
    from types import SimpleNamespace
    h=SimpleNamespace(Moisture=moisture,RockPotential=rock,Slope=slope,Exposure=exposure,FernPotential=fern)
    namespace=dict(light=light,patch=patch,local=local,h=h,unit=unit,curve=curve)
    # Actual source expression execution (arithmetic-only), never parsing native inputs.
    for name in ("open","shade","soil","moisture","meadowMoisture","bed","margin","Grass","Fern","Flower","Shrub","Nettle","Moss"):
        # shade is declared with open on same line
        if name=="shade":namespace[name]=1.-namespace["open"]
        else:
            expr=extract(name)
            namespace[name]=eval(expr,{"__builtins__":{}},namespace)
    return namespace
class CanopyResponse(unittest.TestCase):
 def test_real_equations_monotone_and_category_specific(self):
    values=[response(i/100.) for i in range(101)]
    self.assertTrue(all(a["Grass"]<=b["Grass"]+1e-10 for a,b in zip(values,values[1:])))
    self.assertGreater(values[-1]["Grass"],12*values[0]["Grass"])
    self.assertGreater(values[0]["Fern"],10*values[-1]["Fern"])
    self.assertGreater(values[50]["Shrub"],values[0]["Shrub"]*3)
    self.assertGreater(values[50]["Shrub"],values[-1]["Shrub"]*3)
    self.assertGreater(values[0]["Nettle"],values[-1]["Nettle"])
    self.assertGreater(values[0]["Moss"],values[-1]["Moss"]*4)
    self.assertGreater(values[-1]["Flower"],values[0]["Flower"])
    self.assertTrue(all(0<=v["Grass"]+v["Fern"]+v["Flower"]<.90 for v in values))
 def test_moisture_rock_steep_and_patch_limits(self):
    rich=response(.9)
    for poor in (response(.9,rock=.95),response(.9,slope=.57),response(.9,moisture=.02),response(.9,patch=.12)):
        self.assertLess(poor["Grass"],rich["Grass"]*.70)
    self.assertGreater(response(.25,moisture=.8)["Fern"],response(.25,moisture=.1)["Fern"]*3)
    self.assertIn("h.Wet||h.Channel||h.WaterDepthM>.001||h.Slope>.57",SOURCE)
    self.assertIn("r.OpenLitter=1.-r.RootedAdmission()",SOURCE)
 def test_continuity_and_crown_geometry_contract(self):
    for light in (.12,.28,.48,.65,.86):
        a,b=response(light-1e-5),response(light+1e-5)
        for role in ("Grass","Fern","Flower","Shrub","Nettle","Moss"):
            self.assertLess(abs(a[role]-b[role]),.001)
    self.assertIn("radial=std::sqrt(u*u+v*v)",SOURCE);self.assertIn("GroundCurve(.42,1.35,radial)",SOURCE)
    self.assertIn("Transmission*=1.-shadow",SOURCE)
 def test_native_flag_and_identity_scope(self):
    h=(ROOT/"ForestArt.h").read_text();n=(ROOT/"ForestArtNative.cpp").read_text();w=(ROOT/"StudioWorld.cpp").read_text()
    self.assertIn("bool CanopyGroundResponse=false",h)
    self.assertIn("for(const auto& p:mature)Accumulate(p)",h);self.assertIn("for(const auto& p:midstory)Accumulate(p)",h)
    self.assertIn("dims->WidthM*p.Scale,dims->DepthM*p.Scale,p.Yaw",h)
    self.assertIn("p=MassPlant(k,parent,x,y,h,local,metrics,selected,light)",h);self.assertIn("Mix(key^0x629eull),parent,Assembly::GroundMass",h)
    self.assertIn("response.Moss:role==Role::Nettle?response.Nettle:response.Shrub",h)
    self.assertIn('FParse::Param(FCommandLine::Get(),TEXT("StudioCanopyGroundResponse"))',n)
    self.assertIn("STUDIO_CANOPY_GROUND_RESPONSE",w);self.assertIn("optical_cover=0",w)
    self.assertIn('TEXT("StudioCanopyGroundResponse")',(ROOT/"StudioRoute.h").read_text())
if __name__=="__main__":unittest.main()
