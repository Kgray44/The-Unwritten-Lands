"""Integrated native source-only route/receipt assertions; no game launch."""
from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/'Source/UnwrittenLands'
class CombinedSource(unittest.TestCase):
    def test_same_owner_and_native_receipt(self):
        field=(SRC/'UI/FieldVideo.cpp').read_text(encoding='utf8')
        self.assertEqual(field.count('FTracingState TracingState()'),1)
        self.assertEqual(field.count('TraceState(TEXT("startup"))'),1)
        self.assertEqual(field.count('TraceState(TEXT("apply"))'),1)
        self.assertIn('RADIANCE_STATE phase=%s capable=%d saved_hw=%d active_hw=%d',field)
        self.assertIn('restart=%d master_blocked=%d',field)
        self.assertIn('MasterRestartPending(S.Capable,Live.Hardware,S.Master,S.MasterControlBlocked)',field)
        self.assertIn('EStatus::LumenInactive',field)
    def test_routes_and_native_review_are_distinct(self):
        menu=(SRC/'UI/WayfinderMenu.cpp').read_text(encoding='utf8')
        self.assertIn('EWayfinderVisit::WildwoodLantern',menu)
        self.assertIn('Verdant::Lantern::Available()',menu)
        self.assertIn('LanternHollow::Available()',menu)
        self.assertEqual(menu.count('OpenCompassManual();'),4)
        self.assertIn('"-RadianceSettings", "-LegacySettings"',(ROOT/'Tests/Radiance/VideoSettings.py').read_text(encoding='utf8'))
        review=(SRC/'UI/WayfinderCompassReview.cpp').read_text(encoding='utf8')
        self.assertIn('FParse::Param(Args,TEXT("LegacySettings"))',review)
    def test_air_and_lighting_preserved(self):
        field=(SRC/'FieldGuide.cpp').read_text(encoding='utf8')
        lens=(SRC/'UI/WayfinderLens.cpp').read_text(encoding='utf8')
        self.assertIn('Dive / %s Raise',field)
        self.assertIn('FlightSpeedText(Flight.AirspeedMs)',field)
        self.assertIn('Radiance::LanternExposure::Resolve',lens)
        self.assertIn('FieldVideo::Camera(Grade,Surface && Surface->IsHDRViewport(),PC,View.PostProcessBlendWeight)',lens)
    def test_creation_does_not_save_either_lantern_comparison(self):
        owner=(SRC/'Waymark.cpp').read_text(encoding='utf8')
        gate=owner.split('bool AHorizonController::CompassIslandSource')[1].split('bool AHorizonController::CompassIslandReceipt')[0]
        self.assertIn('Island->LanternComparison',gate)
        receipt=owner.split('bool AHorizonController::CompassIslandReceipt')[1].split('bool AHorizonController::CreateCompassIsland')[0]
        self.assertIn('Land->LanternComparison',receipt)
        self.assertIn('Record->LanternComparison',receipt)
        store=owner.split('bool StoreSlot(')[1].split('bool Store(')[0]
        self.assertIn('CanSave(Mark->LanternComparison)',store)
        self.assertNotIn('const FString Slot =',store)
        manual=(SRC/'UI/CompassManual.cpp').read_text(encoding='utf8')
        self.assertIn('!S.Island()->LanternComparison',manual)
        self.assertIn('SetPalette();',manual)
        self.assertIn('CompassIslandSource(Source,Version)',manual)
if __name__=='__main__':unittest.main()
