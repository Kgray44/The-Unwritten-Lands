import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];SRC=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class GroundArtVariationSource(unittest.TestCase):
    def test_preserves_original_identity_and_envelope(self):
        h=(SRC/"ForestArt.h").read_text(encoding="utf8")
        block=h[h.index("inline bool SelectGroundVisual"):h.index("inline constexpr double GroundMassStepM")]
        for x in ("!m.GroundArtTrial","!m.GroundArtVariations","GroundVariantBudget=24","p.OriginalVisualRole=p.Kind","p.Kind=role","p.Scale=factor","wx/d->WidthM","wy/d->DepthM","1.04*hz/d->HeightM","p.Interaction!=Contact::Rooted"):
            self.assertIn(x,h)
        for x in ("p.Id=","p.X=","p.Y=","p.Z=","p.EmbedM=","p.HeelRadiusM=","p.ParentId=","p.Interaction="):self.assertNotIn(x,block)
    def test_native_opt_in_positions_and_provenance(self):
        n=(SRC/"ForestArtNative.cpp").read_text(encoding="utf8")
        self.assertIn("Ground art visual variations require exact private asset admission",n)
        self.assertIn("STUDIO_GROUND_ACCENT_REPLACEMENT",n)
        self.assertIn("STUDIO_GROUND_ACCENT_POSITION",n)
        self.assertIn("Actual.Id!=Item.Id",n)
        self.assertIn("optical_motion=0",n)
if __name__=="__main__":unittest.main()
