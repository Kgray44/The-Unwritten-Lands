"""Generate an unapplied CPU rain experiment or the portable comparison header."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys

SOURCE = "Source/UnwrittenLands/CoastRain.h"
RUNTIME = "Source/UnwrittenLands/Rainfall.cpp"
ORIGINAL = "    return point-span*std::floor((point-eye+radius)/span);"
MODE = "#if defined(_MSC_VER) && defined(_M_FP_PRECISE) && !defined(__FAST_MATH__)"
REPLACEMENT = MODE + """
    // The fixed rain volume normally keeps all three coordinates in range.
    // Preserve the original expression at wraps and for other volume sizes.
    const double offset=point-eye+radius;
    if (radius==1080. && offset>=0. && offset<span) return point;
#endif
""" + ORIGINAL


def generate(root, probe=False):
    old = (root / SOURCE).read_text(encoding="utf-8")
    caller = (root / RUNTIME).read_text(encoding="utf-8")
    known = {"dbaa34ba43db4914a534e6d068d9a19fe16ba4ef26da1509c7c294a1f5f8467e",
             "bcfd2fe37529366b2f5bc759f82698ae128837c78579fa9a1127b91da9f6749e",
             "e12889b1b41390b2b54601ecd580cc30a23273cfd0d687e27f8ec913534f421b"}
    if (hashlib.sha256(old.encode()).hexdigest() not in known
            or old.count(ORIGINAL) != 1 or caller.count("Coast::NearEye(") != 3
            or "constexpr double Radius=1080.," not in caller):
        raise ValueError("Inspect changes to CoastRain or the rain volume first")
    new = old.replace(ORIGINAL, REPLACEMENT)
    if probe:
        body = new[new.index("inline double NearEye("):].split("\n}", 1)[0] + "\n}\n"
        flag = MODE + "\ninline constexpr bool Enabled=true;\n#else\ninline constexpr bool Enabled=false;\n#endif\n"
        return "#pragma once\nnamespace RainTrial\n{\n" + flag + body + "}\n"
    return "".join(difflib.unified_diff(old.splitlines(True), new.splitlines(True),
                                        "a/" + SOURCE, "b/" + SOURCE))


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[3])
    args.add_argument("--probe", action="store_true")
    options = args.parse_args()
    sys.stdout.buffer.write(generate(options.root, options.probe).encode("utf-8"))
