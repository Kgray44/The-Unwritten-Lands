"""Verify native variometer controls share the existing owner and transaction lifecycle."""
import unittest
from pathlib import Path
root=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
native=(root/"CompassNative/NativeSettings.cpp").read_text(encoding="utf-8")
pref=(root/"UI/WayfinderPreferences.h").read_text(encoding="utf-8")
owner=(root/"UI/WayfinderPreferences.cpp").read_text(encoding="utf-8")
class Vario(unittest.TestCase):
    def test_distinct_persistence_groups_and_capability(self):
        for group, suffix, cap in (("Vario","Variometer","kestrel.vario"),("VarioAudio","VariometerAudio","kestrel.vario-audio")):
            self.assertIn(f'case Group::{group}:return "Kestrel.{suffix}";',native)
            self.assertIn(f'case Group::{group}:return "{cap}";',native)
            self.assertIn(f'Pref->CanStoreGlider{group}())C.insert("{cap}")',native)
            self.assertIn(f'G==Group::{group}&&!Pref->CanStoreGlider{group}()',native)
            self.assertIn(f'bool CanStoreGlider{group}() const {{ return CanWriteGlider{group}; }}',pref)
    def test_flight_controls_read_real_values_and_write_only_existing_owners(self):
        self.assertIn('Def("Flight.Instruments.Variometer",Group::Vario,"Flight","Instruments"',native)
        self.assertIn('Def("Flight.Instruments.VariometerAudio",Group::VarioAudio,"Flight","Instruments"',native)
        self.assertIn("S.Vario=Pref->ShowGliderVario;S.VarioAudio=Pref->GliderVarioAudio",native)
        self.assertIn("if(Pref->ShowGliderVario!=Next.Vario&&!Pref->ToggleGliderVario())",native)
        self.assertIn("if(!Pref->SetGliderVarioAudio(Next.VarioAudio))",native)
        self.assertIn('S.VarioAudio=V;},0,0,100,1,"%"',native)
        self.assertIn('Group::Handling,Group::Vario,Group::VarioAudio,Group::Diagnostic',native)
        self.assertIn('V.Rollback=[this,G](const Values& Changes){EndCompare();return Impl->Write(G,Changes,true);}',native)
        self.assertIn('ShowGliderVario=!ShowGliderVario;return true;',owner)
        self.assertIn('GliderVarioAudio=Strength;return true;',owner)

    def test_attended_hanami_smoke_only_actual_owner_readback(self):
        menu=(root/"UI/WayfinderMenu.cpp").read_text(encoding="utf-8")
        self.assertIn("COMPASS_HANAMI_PAUSE_ROUTE compass_open=%d actual_enabled=%d actual_audio=%d",menu)
        self.assertIn("HanamiAttendedPreviewEnabled(Session->PC->GetWorld())",menu)
        marker=native.index("COMPASS_HANAMI_PREF_WRITE")
        self.assertGreater(marker,native.index("Native owner requested readback disagrees"))
        self.assertIn("!FApp::IsUnattended()&&WildwoodStudio::HanamiAttendedPreviewEnabled(PC->GetWorld())",native)
        self.assertNotIn("HanamiPreview05Smoke()",native)
        self.assertIn("requested_readback=1 rollback=%d flight_claim=0",native)
