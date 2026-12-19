"""Prepare only the Corries control and V3's portable fixture in a fresh scratch directory.

Use the unchanged a5aa7553 project headers on the MSVC include path.
This never alters that checkout. The legacy methods are required to parse
PassageStand, but its WaterOnly route never calls them.
"""
from pathlib import Path
import subprocess
import sys


def controls():
    def get(ref):
        return subprocess.check_output(["git","show",ref],text=True)

    stand = get("9a807b3b:Source/UnwrittenLands/Landscape/LivingLandscape.cpp")
    original = stand[stand.index("    void Colony("):stand.index("    void Mist(")]
    assert original.count("    void ")==5 and len(original)<60000
    body = get("a5aa7553:Tests/Verdant/Biosphere/WoodlandFixture.h")
    point = "            if (a.Producer==V::Drumlins::Producer)"
    assert body.count(point)==1 and len(body)<30000
    extra = "            if (a.Producer==V::Corries::Producer) return V::Corries::Inspect(a.Field,8,a,r,q).has_value();\n"
    fixture = '#include "Verdant/Terra/Corries.h"\n'+body.replace(point,extra+point)
    return {"CorriesFixture.h":fixture,"LivingReplay.inl":original}


if __name__=="__main__":
    assert len(sys.argv)==2 and sys.argv[1].isalnum()
    out = Path(__file__).parent/"Generated"/sys.argv[1]
    data = controls()
    out.mkdir(parents=True,exist_ok=False)
    for name,text in data.items():
        with (out/name).open("x",encoding="utf-8") as file:
            file.write(text)
