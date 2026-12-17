"""Emit a review-only unified diff, or an isolated header for the native replay."""
import argparse
import difflib
from pathlib import Path
import sys


BASIS = """// Evaluate immutable dispersion and direction once per band. Use the same
// math as the point query, including hypot, and keep authoring values above.
struct WaveBasis
{
    double Omega, DX, DY;
};

template<std::size_t N>
inline std::array<WaveBasis,N> PrepareBands(const SwellBand (&bands)[N])
{
    std::array<WaveBasis,N> result{};
    for (std::size_t i=0; i<N; ++i)
    {
        const auto& wave=bands[i];
        const double k=std::hypot(wave.KX,wave.KY);
        result[i]={std::sqrt(9.81*k),wave.KX/k,wave.KY/k};
    }
    return result;
}

inline const auto SpreadBasis=PrepareBands(Spectrum);
inline const auto SimpleBasis=PrepareBands(Swells);

"""


def once(source, old, replacement):
    if source.count(old) != 1:
        raise ValueError("Source drift, review before using the candidate")
    return source.replace(old, replacement)


def proposal(source):
    source = once(source, '#include "CoastField.h"', '#include "CoastField.h"\n#include <array>')
    source = once(source, "// Parametric Gerstner", BASIS + "// Parametric Gerstner")
    source = once(source, "    const auto* bands = spread",
                  "    const auto* basis = spread ? SpreadBasis.data() : SimpleBasis.data();\n"
                  "    const auto* bands = spread")
    source = once(source, "        const double k = std::hypot(wave.KX, wave.KY);\n"
                  "        const double omega = std::sqrt(9.81*k);",
                  "        const double omega = basis[i].Omega;")
    return once(source, "const double dx = wave.KX/k, dy = wave.KY/k;",
                "const double dx = basis[i].DX, dy = basis[i].DY;")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--replay", action="store_true")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[3]
    path = "Source/UnwrittenLands/CoastSwell.h"
    old = (root / path).read_text(encoding="utf8")
    new = proposal(old)
    if args.replay:
        # Exercise the actual proposal and the unchanged shore equations in
        # a second namespace, sharing the original Ramp function.
        shore = (root / "Source/UnwrittenLands/CoastSwash.h").read_text(encoding="utf8")
        code = once(new, "namespace Coast\n{", "namespace Trial\n{\nusing Coast::Ramp;")
        code += "\n" + once(shore[shore.index("namespace Coast"):], "namespace Coast", "namespace Trial")
    else:
        code = "".join(difflib.unified_diff(old.splitlines(True), new.splitlines(True),
                                            "a/" + path, "b/" + path))
    sys.stdout.buffer.write(code.encode("utf-8"))
