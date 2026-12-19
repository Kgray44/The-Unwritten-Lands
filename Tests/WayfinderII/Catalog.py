"""Check the actual Homestead enum against all authored profile drawings.
Use from a VS x64 developer shell with an admitted Homestead.h path.
"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

header = Path(sys.argv[1]).read_text(encoding="utf-8")
enum = re.search(r"enum class EHomeKind\s*:\s*uint8\s*\{([^}]+)\}", header)
assert enum
items = enum.group(1).split("Count")[0].strip().strip(",").split(",")
assert all(re.fullmatch("[A-Za-z]+", item.strip()) for item in items)
source = r"""
#include "BuilderArt.h"
#include <cassert>
#include <set>
#include <vector>
using namespace WayfinderII::Workshop;
enum class K { ITEMS, Count };
int main()
{
    std::set<std::vector<int>> All;
    for (int I=0;I<int(K::Count);++I)
    {
        assert(Section(K(I))!=ESection::Count);
        std::vector<int> Shape;
        Emblem(K(I),[&](std::initializer_list<FPoint> Stroke){
            assert(Stroke.size()>1);
            for (auto P:Stroke)
            {
                assert(P.X>=0 && P.X<=48 && P.Y>=0 && P.Y<=40);
                Shape.push_back(P.X+P.Y*49);
            }
            Shape.push_back(-1);
        });
        assert(!Shape.empty() && All.insert(Shape).second);
    }
    assert(Section(K::Count)==ESection::Count);
}
"""
root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as work:
    path = Path(work) / "Drawings.cpp"
    path.write_text(source.replace("ITEMS", ",".join(items)), encoding="ascii")
    subprocess.run(["cl.exe", "/nologo", "/W4", "/WX", "/EHsc", "/std:c++20",
                    "/I" + str(root / "Source/UnwrittenLands/UI/WayfinderII"), path], cwd=work, check=True)
    subprocess.run([path.with_suffix(".exe")], cwd=work, check=True)
print(f"{len(items)} typed drawings with sections, distinct strokes and bounded coordinates")
