"""Extract Core's 117 WoodlandFloor including the gated Vale substitution."""
from pathlib import Path
import subprocess
import sys

src = "Source/UnwrittenLands/Landscape/LivingLandscape.cpp"
pin = {"117": "33b9fcf6", "118": "beefca21", "Roam": "db5178aa", "RoamE": "6993e286"}[sys.argv[2] if len(sys.argv) > 2 else "117"]
text = subprocess.check_output(["git", "show", pin+":"+src], text=True)
method = text[text.index("    static unsigned ValeForm("):text.index("    bool SubmitFlowers(")]
assert method.count("void ") == 1 and "++Flowers;" in method and "if (ValeReady)" in method
# Mirror the exact accepted transform before the stub discards orientation.
marker = "Target=&ValePlants[Code-501];"
turn = "FRotator(0.,360.*R(N+7),0.).Vector()"
assert method.count(marker) == 1 and method.count(turn) == 1
method = method.replace(marker, "{"+marker+
    " Captured.push_back({Code,U,V,Height-Seat.Down,Size,Tall,Up,"+turn+"});}")
assert method.count("Target->Emplace(") == 1
method = method.replace("Target->Emplace(", "if (Target==&Group && Kind==H::Bilberry) "
    "Bilberry.push_back({unsigned(Kind),U,V,Height-Seat.Down,Size,Tall,Up,"+turn+"}); "
    "if (Target==&Group && Kind==H::Moss) "
    "Moss.push_back({unsigned(Kind),U,V,Height-Seat.Down,Size,Tall,Up,"+turn+"}); Target->Emplace(")
assert method.count("++Flowers;") == 1
method = method.replace("++Flowers;", "Roots117.push_back({I,J,K,U,V,Kind}); ++Flowers;")
dest = Path(sys.argv[1])/"WoodlandFloor.inl"
dest.write_text(method, encoding="utf-8")
