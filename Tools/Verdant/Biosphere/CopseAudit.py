"""Measure Copse geometry. Run with --emit for an explicit new catalogue on stdout."""
import json
from pathlib import Path

import Copse
from ValeAudit import MATERIAL_SHA, PIVOT, describe, encoded, require

RECEIPT = Path(__file__).with_name("Copse.json")
HEADER = RECEIPT.parents[3]/"Source/UnwrittenLands/Verdant/Biosphere/Copse.h"
GRADE = .32
MINIMUM, MAXIMUM = .8, 1.08


def profile(name, levels):
    h = Copse.HABITS[name]
    row = describe(name, levels, Copse, MAXIMUM, 1., GRADE, 12500)
    row.update(code=h.code, fruit=h.code in (521, 522))
    for m in levels:
        require(len(m.buried) == h.canes*(6, 4, 3, 3)[m.lod], "lost cane")
        require(any(int(u) == Copse.FERTILE for u, _ in m.uv1) == (row["fruit"] and m.lod < 2),
                "fruit tier")
    require(row["triangles"][3] <= 1650, "far budget")
    return row


def measure():
    return dict(revision=1, material=Copse.MATERIAL, materialSha256=MATERIAL_SHA,
                screenSizes=Copse.SIZES, uniformScale=[MINIMUM, MAXIMUM], maxGrade=GRADE,
                pivotCm=list(PIVOT), forms=[profile(name, [Copse.model(name, i) for i in range(4)])
                                           for name in Copse.HABITS])


def table(record):
    result = """#pragma once
// Measured with Tools/Verdant/Biosphere/CopseAudit.py, all four tiers.
// M_HerbWind, tangent placement, uniform scale. Lengths in metres at unit size.
// Use TiltedM for exclusion, SupportM for ground contact. No added sink or body.
namespace Verdant::Biosphere::Copse
{
inline constexpr double MinScale=.8, MaxScale=1.08, MaxGrade=.32, ReliefM=.012;
struct Form
{
    unsigned Code;
    const char* Name;
    int StemClass;
    bool Fruit;
    double HeightM, SupportM, SweptM, TiltedM;
    unsigned Triangles[4];
};
inline constexpr Form Forms[]={
"""
    for r in record["forms"]:
        dims = [r["maxCm"][2], r["supportCm"], r["sweptRadiusCm"], r["tiltedRadiusCm"]]
        result += '    {'+str(r["code"])+',"'+r["name"]+'",'+str(r["stemClass"])+','
        result += str(r["fruit"]).lower()+','+','.join(f'{d*.01:.2f}' for d in dims)
        result += ',{'+','.join(map(str, r["triangles"]))+'}},\n'
    return result+"""};
inline constexpr const Form* Find(unsigned code)
{
    return code>=521 && code<=524 ? &Forms[code-521] : nullptr;
}
}
"""


if __name__ == "__main__":
    import sys
    data = measure()
    if sys.argv[1:] == ["--emit"]:
        print(encoded(data), end="")
    elif sys.argv[1:] == ["--table"]:
        print(table(data), end="")
    elif sys.argv[1:]:
        raise SystemExit("CopseAudit.py [--emit | --table]")
    else:
        require(data == json.loads(RECEIPT.read_text(encoding="utf-8")), "recipe drift")
        require(table(data) == HEADER.read_text(encoding="utf-8"), "profile drift")
        for row in reversed(data["forms"]):
            for i in range(3, -1, -1):
                from ValeAudit import inspect_mesh
                require(inspect_mesh(Copse.model(row["name"], i), 12500) == row["sha256"][i],
                        "order dependence")
        print("PASS four forms, 16 tiers, material sweep, tier union, portable profiles")
