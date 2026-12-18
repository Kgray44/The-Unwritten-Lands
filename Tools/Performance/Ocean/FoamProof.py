"""Emit the 076 transport and rainfall scalar replay to stdout. No engine or timing."""
import sys
from hashlib import sha1

from . import FoamWetness as trial


def source(root=trial.ROOT):
    for name, expected in (("CoastGust.h", "bb2b1cdaa1fd282e3666e00a77b551b5e4572df0"),
                           ("CoastField.h", "ab0bdb421d0ce9b1d87d5411b331baf07124edab")):
        with (root / trial.SOURCE / name).open("rb") as f:
            data = f.read(262145)
        if sha1(b"blob %d\0" % len(data)+data).hexdigest() != expected:
            raise ValueError("Review 076 rain dependencies")
    original, proposed = {}, {}
    for name in trial.PINS:
        with (root / trial.SOURCE / name).open("rb") as f:
            data = f.read(262145)
        original[name] = trial.checked(name, data)
        proposed[name] = trial.candidate(name, data)

    def part(text, begin, end):
        if text.count(begin) != 1:
            raise ValueError("Ambiguous 076 replay anchor")
        i = text.index(begin)
        return text[i:text.index(end, i)]

    wet = part(original["CoastClimate.cpp"], "float AIsland::GroundWetness(", "\ndouble AIsland::CloudTravelAt(")
    wet = wet.replace("{\n", "{\n    ++Calls;\n", 1)
    basic = part(original["Creek.cpp"], "    const double Wet=GroundWetness(ServerSeconds);", "    const auto Jet=")
    reused = part(proposed["Creek.cpp"], "    if (Foam && (Foam->Source", "    const auto Jet=")
    decl = part(proposed["Horizon.h"], "    struct FFoamWetness {", "\n")
    obj = part(proposed["StreamFoam.cpp"], "    AIsland::FFoamWetness PassWetness", "\n")
    motion = part(original["StreamFoam.cpp"], "    const int Steps=", "    constexpr int Pieces=")
    if part(proposed["StreamFoam.cpp"], "    const int Steps=", "    constexpr int Pieces=") != motion:
        raise ValueError("Transport or spawn order changed")
    fields = part(original["Spindrift.h"], "    struct FFleck\n", "    TArray<FFleck")
    harness = (root/"Tools/Performance/Ocean/FoamProof.inl").read_text(encoding="utf8")
    for tag, code in (("DECL", decl), ("WETNESS", wet), ("BASIC", basic), ("REUSE", reused),
                      ("FIELDS", fields), ("PASS", obj), ("MOTION", motion)):
        marker = "// @"+tag
        if harness.count(marker) != 1:
            raise ValueError("Review 076 replay template")
        harness = harness.replace(marker, code)
    return harness


if __name__ == "__main__":
    sys.stdout.buffer.write(source().encode("utf8"))
