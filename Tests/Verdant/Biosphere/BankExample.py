"""Extract only the original test mesh, in a scratch fixture. No world edits."""
from pathlib import Path
import subprocess
import sys

base = "Tests/Verdant/Terra/"
text = subprocess.check_output(["git", "show", "3e0b5808:"+base+"Terrain.cpp"], text=True)
mesh = text[:text.index("using Surface=T::Surface<Vec>;")]
assert mesh.count("struct Mesh") == 1 and mesh.endswith("};\n")
target = Path(sys.argv[1])
(target/"BankMesh.inl").write_text(mesh, encoding="utf-8")

# Only the legacy WalkStand fixture includes Unreal logging, never used
# on the Wildwood path. Preserve the editor trial for actual terrain,
# seating and canopy code on both sides of the legacy include.
legacy = target.parent/"Biosphere"/"LivingReplay.inl"
snippet = legacy.read_text(encoding="utf-8")
if not snippet.startswith('#pragma push_macro("WITH_EDITOR")'):
    legacy.write_text('#pragma push_macro("WITH_EDITOR")\n#undef WITH_EDITOR\n#define WITH_EDITOR 0\n'
                      + snippet + '\n#pragma pop_macro("WITH_EDITOR")\n', encoding="utf-8")
