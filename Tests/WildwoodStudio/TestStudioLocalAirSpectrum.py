import math,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'Tools'))
import StudioInlandWaterV3 as held
import StudioInlandWaterLocalAirSpectrum as spec
from StudioInlandWaterV2 import extract_surface
from StudioInlandWaterLocalAir import patch as previous

def aggregate(samples):
    xx=sum(v[0]**2 for v in samples)/len(samples);yy=sum(v[1]**2 for v in samples)/len(samples)
    xy=sum(v[0]*v[1] for v in samples)/len(samples)
    return xx+yy,math.hypot(xx-yy,2*xy)/(xx+yy)
def correlation(a,b):return sum(sum(x*y for x,y in zip(u,v)) for u,v in zip(a,b))/math.sqrt(sum(sum(x*x for x in u) for u in a)*sum(sum(y*y for y in v) for v in b))
class Spectrum(unittest.TestCase):
    def test_exact_raw_source(self):
        actual=Path(r"D:\UnwrittenLands\WildwoodStudioRuntime\5289585ea13d\Project\Content\UnwrittenLands\Environment\M_RiverOutlet.uasset")
        original=extract_surface(actual);code=spec.patch(original)
        self.assertNotEqual(code,previous(original))
        for marker in ('lerp(studioA.rgb,studioB.rgb','studioFetchM=studioValue.b','studioRandAngle','studioRandLam','studioRandPhase','studioRandAmp','studioSpacing','studioDrift','studioFetchGain','studioSpectrumSlope','foam *= smoothstep(.025,.25,speed);'):
            self.assertIn(marker,code)
        self.assertNotIn('float studioLong=studioLam*(10.',code)
        self.assertIn('studioAmp*=studioFetchGain;',code)
        self.assertIn('studioEnergy+=studioAmp*studioAmp*studioW*studioW;',code)
    def test_actual_fetch_and_separate_opt_in(self):
        n=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindNative.h').read_text()
        f=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindField.h').read_text()
        w=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
        self.assertIn('Isle.WaterAt(FVector(FX*100.,FY*100.,P.Z),T)',n)
        self.assertIn('N.FetchM=UpwindFetch(X,Y,N.WindX,N.WindY',n)
        self.assertIn('K<=48',f);self.assertIn('constexpr double Step=.5',f)
        self.assertIn('float(N.FetchM),1.f',f)
        self.assertIn('WaterLocalAirV4Trial&&WaterLocalAirSpectrumTrial',w)
        self.assertIn('M_WildwoodStudioInlandWaterLocalAirSpectrum',w)
    def test_spatial_spectral_energy_and_decorrelation(self):
        points=[(x*.19,y*.17) for x in range(20) for y in range(16)]
        ratios=[];oldcorr=[];newcorr=[]
        for t in (2.7,12.,51.3):
            older=[held.witness((3.,1.),t,p)['slope'] for p in points]
            newer=[spec.witness((3.,1.),t,p,8.)['slope'] for p in points]
            oldoff=[held.witness((3.,1.),t,(p[0]+1.,p[1]))['slope'] for p in points]
            newoff=[spec.witness((3.,1.),t,(p[0]+1.,p[1]),8.)['slope'] for p in points]
            a,oldcoh=aggregate(older);b,newcoh=aggregate(newer)
            ratios.append(b/a);oldcorr.append(abs(correlation(older,oldoff)));newcorr.append(abs(correlation(newer,newoff)))
            self.assertGreater(b,.6*a);self.assertLess(b,1.4*a);self.assertLess(newcoh,.45)
        self.assertLess(sum(newcorr),.5*sum(oldcorr))
        print('SPECTRUM SOURCE relative_energy',ratios,'prior_abs_1m_corr',oldcorr,'candidate_abs_1m_corr',newcorr)
    def test_calm_fetch_and_finite(self):
        p=(1.23,-.44);t=12.
        calm=spec.witness((0.,0.),t,p,24.)
        self.assertEqual(calm['slope'],(0.,0.));self.assertEqual(calm['resolved_variance'],0.)
        a=spec.witness((3.,1.),t,p,.2);b=spec.witness((3.,1.),t,p,24.)
        self.assertGreater(b['resolved_variance'],a['resolved_variance'])
        self.assertLess(spec.witness((3.,1.),t,p,0.)['resolved_variance'],1e-12)
        far=spec.witness((3.,1.),t,p,24.,1.)
        self.assertEqual(far['slope'],(0.,0.));self.assertGreater(far['unresolved_variance'],0.)
        for k in (a,b,far):
            self.assertTrue(all(math.isfinite(x) for x in k['slope']))
            self.assertEqual(k['transport'],0.);self.assertEqual(k['foam'],0.);self.assertFalse(k['wave_solved'])
            self.assertLess(k['amplitude_bound_m'],.06)
    def test_packet_boundaries_are_continuous(self):
        eps=1e-6
        for i,(lam,theta) in enumerate(zip(spec.WAVELENGTHS,spec.BASE_ANGLES)):
            t=11.;k=2*math.pi/lam;om=math.sqrt(9.80665*k+.000072*k**3);group=(9.80665+3*.000072*k*k)/(2*om)
            spacing=lam*(3.4+.35*(i%3));x=group*math.cos(theta)*t+2*spacing;y=group*math.sin(theta)*t+.4*spacing
            a=spec.witness((3.,1.),t,(x-eps,y),8.)['slope'];b=spec.witness((3.,1.),t,(x+eps,y),8.)['slope']
            self.assertLess(math.dist(a,b),.00015)
if __name__=='__main__':unittest.main()

