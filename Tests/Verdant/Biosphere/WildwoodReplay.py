"""Extract the original 117 WoodlandFloor method for a test checkout only."""
from pathlib import Path
import subprocess
import sys

src = "Source/UnwrittenLands/Landscape/LivingLandscape.cpp"
text = subprocess.check_output(["git", "show", "8cc4e1f1:"+src], text=True)
method = text[text.index("    void WoodlandFloor("):text.index("    bool SubmitFlowers(")]
assert method.count("void ") == 1 and "++Flowers;" in method
dest = Path(sys.argv[1])/"WoodlandFloor.inl"
dest.write_text(method, encoding="utf-8")
