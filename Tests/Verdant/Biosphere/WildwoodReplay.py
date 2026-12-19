"""Extract Core's 117 WoodlandFloor including the gated Vale substitution."""
from pathlib import Path
import sys

src = "Source/UnwrittenLands/Landscape/LivingLandscape.cpp"
text = (Path(__file__).resolve().parents[3]/src).read_text(encoding="utf-8")
method = text[text.index("    static unsigned ValeForm("):text.index("    bool SubmitFlowers(")]
assert method.count("void ") == 1 and "++Flowers;" in method and "if (ValeReady)" in method
dest = Path(sys.argv[1])/"WoodlandFloor.inl"
dest.write_text(method, encoding="utf-8")
