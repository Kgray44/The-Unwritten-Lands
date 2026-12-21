"""Portable distance and release checks, in cm. No world, traces or rendered proof.

For the paired Core patches set HOME_FIELD_TREE to the patched source root.
Otherwise check the Homestead side alone in this checkout.
"""
from itertools import product
from math import cos, dist, hypot, radians, sin
from os import environ
from pathlib import Path
import re
import unittest

ROOT = Path(environ.get("HOME_FIELD_TREE", Path(__file__).resolve().parents[2]))
SOURCE = ROOT / "Source/UnwrittenLands"
HEADER = (SOURCE / "Homestead/FieldSupport.h").read_text(encoding="utf-8")
ACCESS = (SOURCE / "Homestead/FieldAccess.h").read_text(encoding="utf-8")


class VisibleField(unittest.TestCase):
    def test_snap_and_diagonal_release(self):
        # Rotate all four corners of the permitted world-space release
        # error back to the stand axes. Cover both ends of the pulley snap.
        limits = tuple(float(re.search(r"Abs\(Shift\." + k + r"\)>([\d.]+)", HEADER)[1])
                       for k in "XYZ")
        for deg, snap, dx, dy, dz in product(range(360), (-35, 0, 35),
                                            (-.25, .25), (-.25, .25), (-.25, .25)):
            c, s = cos(radians(deg)), sin(radians(deg))
            offset = snap + dx*c + dy*s, dy*c - dx*s, dz
            self.assertTrue(all(abs(x) <= m for x, m in zip(offset, limits)))
        for bad in ((36, 0, 0), (0, .4, 0), (0, 0, 1)):
            self.assertFalse(all(abs(x) <= m for x, m in zip(bad, limits)))

    def test_separate_placement_and_operation(self):
        direct, visible = HEADER.split("inline FResult QueryVisible(")
        self.assertRegex(direct, r"inline FResult Query\([\s\S]*?R,(?:Detail::ESurvey::Place|nullptr)\);")
        self.assertIn("&CurrentHit);", visible)
        for gate in ("!Visible && FVector::DistSquared(Eye,R.Aim)",
                     "!Visible && (FVector::DistSquared(Eye,Out.Sole)",
                     "R.Half.X<=Reach", "R.Height<=Reach*2.", "Out.HighZ-Out.LowZ>12.",
                     "Detail::Contact(", "Detail::Clear(", "Detail::Beside(",
                     "Scene.SweepTestByChannel(Eye,Handle", "FCollisionShape::MakeSphere(4.f)"):
            self.assertIn(gate, direct)
        self.assertIn("RangeCm<=420.", ACCESS)
        self.assertIn("FVector::DistSquared(Eye,Handle)>RangeCm*RangeCm", ACCESS)

    def test_site_binding(self):
        for gate in ("Island.GetNetMode()!=NM_Standalone", "!Island.HasAuthority()",
                     "PC->GetPawn()!=&Player", "PC->GetViewTarget()!=&Player",
                     "R.Ignore->GetOwner()!=PC", "!R.Ignore->GetRootComponent()->IsRegistered()",
                     "R.Structure || !R.Ignore", "!Visible->IsValidBlockingHit()",
                     "Visible->GetActor()!=&Island", "Out.Surface.Get()!=Visible->GetComponent()",
                     "Out.Instance!=Visible->Item", "Hit.ImpactNormal.Z<.85",
                     "Water.Body!=Confluence::EBody::Dry"):
            self.assertIn(gate, HEADER)


@unittest.skipUnless("HOME_FIELD_TREE" in environ, "requires the matching Engineering caller")
class FieldCaller(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.code = (SOURCE / "Engineering/FieldDevices.cpp").read_text(encoding="utf-8")
        cls.survey = cls.code.split("void Survey(")[1].split("void Inspect(")[0]

    def test_across_island(self):
        span = re.search(r"Distance\(Eye,WorldSite->GetActorLocation\(\)\)\+([\d.]+)\*WorldSite->Recipe.Radius",
                         self.survey)
        self.assertIsNotNone(span)
        self.assertIn("End=Eye+Dir*Span", self.survey)
        self.assertIn("LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Mask)", self.survey)
        for metres, sx, sy, z in product((256, 512, 1024), (-1, 1), (-1, 1), (-.15, .45)):
            r = metres*100
            target = sx*.9375*r, sy*.9375*r, z*r
            for camera in ((0, 0, 180), (-target[0]+290, -target[1], 770)):
                length = hypot(*camera) + float(span[1])*metres
                self.assertGreater(length, dist(camera, target))
                self.assertGreater(dist(camera, target), 456)
        self.assertNotIn("Reach*Reach", self.survey)
        self.assertIn("ControlAccess(", self.survey)
        self.assertIn("constexpr double Reach=350.", self.code)

    def test_do_not_see_through_a_second_stand(self):
        mask = self.code.split("FCollisionQueryParams PlacementFilter()")[1].split("bool Visible(")[0]
        self.assertNotIn("AddIgnoredActor", mask)
        self.assertIn("Mode==Phase::Move ? Group.Find(Held) : -1", mask)
        self.assertIn("Mask.AddIgnoredComponent(Feet[Slot].Case.Get())", mask)
        for segment in ("Camera,Handle", "Camera,Site.Sole", "Eye,Site.Sole", "Eye,Handle"):
            self.assertIn("Clear(" + segment + ",Mask)", mask)
        self.assertIn("PlacementVisible(Eye,Site,Mask)", self.survey)

    def test_commit_uses_fresh_ray_and_displayed_cut(self):
        self.assertIn("O.Site=HomeField::QueryVisible(*WorldSite.Get(),*Walker.Get(),R,Hit)", self.survey)
        self.assertIn("if (O.Sight && CurrentHit) *CurrentHit=Hit;", self.survey)
        send = self.code.split("Answer Send(")[1]
        checks = ["GFrameCounter-Last.Frame>2", "Last={}", "Live=Query(false,&CurrentHit)",
                  "!Live.Site.SamePlacement(Displayed.Site)", "Install(Displayed,CurrentHit)"]
        self.assertEqual([send.index(k) for k in checks], sorted(send.index(k) for k in checks))
        install = self.code.split("Answer Install(")[1].split("Answer Start(")[0]
        mount = install.index("Group.Mount(")
        for guard in ("QueryVisible(*WorldSite.Get(),*Walker.Get(),O.Request,CurrentHit)",
                      "!Site.SamePlacement(O.Site)", "!HomeField::AnchorPresent(",
                      "!PlacementVisible(CurrentHit.TraceStart,O.Site,PlacementFilter())", "!ClearBelt(", "!ClearWires(",
                      "Group.Prepare(", "!NewFoot.Create(", "!NewGuard->IsRegistered()"):
            self.assertLess(install.index(guard), mount)


if __name__ == "__main__":
    unittest.main()
