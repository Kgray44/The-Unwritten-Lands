"""Review-only constraint layout trials. No writes to the game or its assets."""
import argparse
import difflib
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SRC = "Source/UnwrittenLands/Character/"
DRAPE = "ExplorerDrape.h"
DYNAMICS = "ExplorerDynamics.h"
TEST = "Tests/ExplorerDrapeTest.cpp"
TUNIC = "ExplorerTunic.h"
TUNIC_SHA = "f924d09b6c121d8224611e9b264eb461dbc9ac6a4a20a71a99952bf99510a2fb"
TRAIL_SHA = "ff33a88a45b714aab269500daa64d379864543825b687dfcb3b243323e899e27"
# e72e036 and integrated db14ecd use the same tunic, dynamics and native test.
BOOT_SHA = "c2b12c119ef4ff5fb2a6c035d2c385c7e08cc326d012c3cde128a8680d49b3c4"
PINS = {
    DRAPE: {"c55be43b32d888d84650f83a31f3d23b865c9a7e7960a775278fce0290ab0a90", TRAIL_SHA, BOOT_SHA},
    DYNAMICS: {"06ec279df5fd093c62e0bbcfb7138a6a8528e1c80b35ebdca71f399a25871321",
               # Wren adds FHairSpring.FreeLengthCm only. Drape is unchanged.
               "5fa746837e9e81e2e16f8e3a766687318f3d6d5b0d101bcc857c05cb3b96c13c",
               "e8a510384408dbf619640f4f64da07b0227f0d41512ff3e9fac91f6481fe9fa7"},
    TEST: {"95221a732b79a3f5a1c682503ef3d83e9fe1c6f2ab7398186efc4cca3e895c41"},
}
ARMS = ("Original", "Packed", "Prefix", "Both", "Limits", "Combined")


def sources(root):
    def checked(name, allowed):
        with (root/SRC/name).open("rb") as file:
            data = file.read(65537).replace(b"\r\n", b"\n")
        if hashlib.sha256(data).hexdigest() not in allowed:
            raise ValueError("Review changed input before testing "+name)
        return data.decode("utf-8")

    result = {name: checked(name, allowed) for name, allowed in PINS.items()}
    if '#include "ExplorerTunic.h"' in result[DRAPE]:
        result[TUNIC] = checked(TUNIC, {TUNIC_SHA})
        if hashlib.sha256(result[DYNAMICS].encode()).hexdigest() != (
                "5fa746837e9e81e2e16f8e3a766687318f3d6d5b0d101bcc857c05cb3b96c13c"):
            raise ValueError("Review changed dynamics with tunic")
    return result


def once(text, old, new):
    if text.count(old) != 1:
        raise ValueError("Expected exactly one matching region")
    return text.replace(old, new)


def transform(text, arm):
    if arm not in ARMS:
        raise ValueError("Unknown comparison")
    if arm in ("Packed", "Both", "Combined"):
        text = once(text, "#include <array>", "#include <array>\n#include <cstdint>")
        text = once(text, "    struct Thread { int a, b;", """    static_assert(N>0 && N<=65536);
    using VertexIndex = std::uint16_t;
    struct Thread { VertexIndex a, b;""")
        text = once(text, "Threads[Count++]={a,k,", "Threads[Count++]={VertexIndex(a),VertexIndex(k),")
    if arm in ("Prefix", "Both", "Combined"):
        text = once(text, """            for (int i=0;i<Count;++i)
            {
                const Thread& link=Threads[(pass&1) ? Count-i-1 : i];
                if (link.b<W) continue;""", """            // Fit emits the pinned row first, with one- and two-column seams.
            static_assert(W>=2);
            constexpr int Pinned=(W-1)+(W-2);
            for (int i=Pinned;i<Count;++i)
            {
                const Thread& link=Threads[(pass&1) ? Count-1-(i-Pinned) : i];""")
    if arm in ("Limits", "Combined"):
        begin = text.index("                // The folded yoke")
        end = text.index("                Position[k].z=std::min(Position[k].z,rise);")
        body = text[begin:end]
        body = once(body, "const float rise=", "RiseLimit[k-W]=")
        loop = "        for (int pass=0;pass<4;++pass)"
        before = """        // Only the free rows move during constraint projection. Recompute
        // after pinning each step so shoulder lift still affects every pass.
        std::array<float,N-W> RiseLimit;
        for (int k=W;k<N;++k)
        {
            const Point anchor=Position[k%W];
""" + "".join(line[4:] for line in body.splitlines(True)) + "        }\n"
        text = once(text, text[begin:end], "")
        text = once(text, "std::min(Position[k].z,rise)", "std::min(Position[k].z,RiseLimit[k-W])")
        text = once(text, loop, before+loop)
    return text


def proposal(root, arm):
    original = sources(root)[DRAPE]
    candidate = transform(original, arm)
    return "".join(difflib.unified_diff(original.splitlines(True), candidate.splitlines(True),
                                        "a/"+SRC+DRAPE, "b/"+SRC+DRAPE))


def build(root, work, fp, test=None):
    src = sources(root)
    (work/DYNAMICS).write_text(src[DYNAMICS], encoding="utf-8")
    flags = ["cl.exe", "/nologo", "/std:c++17", "/O2", "/W4", "/EHsc", "/permissive-",
             "/fp:"+fp, "/I.", "/FeReplay.exe"]
    if TUNIC in src:
        (work/TUNIC).write_text(src[TUNIC], encoding="utf-8")
        flags.append("/DUL_TRIAL_TUNIC=1")
        if hashlib.sha256(src[DRAPE].encode()).hexdigest() == BOOT_SHA:
            flags.append("/DUL_TRIAL_BOOTS=1")
    if test is not None:
        (work/DRAPE).write_text(transform(src[DRAPE], test), encoding="utf-8")
        (work/"Tests").mkdir()
        (work/TEST).write_text(src[TEST], encoding="utf-8")
        flags.extend(["/DEXPLORER_TEST_MAIN", TEST])
    else:
        for arm in ARMS:
            code = transform(src[DRAPE], arm)
            if arm == "Original":
                code = once(code, "namespace ExplorerDrape", "namespace "+arm)
                if TUNIC in src:
                    code = once(code, "namespace Original\n{", "namespace Original\n{\nusing ExplorerDrape::Tunic;")
            else:
                # Reuse the exact control input types, including sleeve fitting,
                # so every solver receives the very same precomputed Frame.
                code = ('#pragma once\n#include "DrapeOriginal.h"\n#include <cstdint>\nnamespace '
                        +arm+' {\nusing Original::Point;\nusing Original::Frame;\n'
                        +code[code.index("struct Cloth\n"):])
            # A bare Limits.h shadows the C runtime limits.h on Windows.
            (work/("Drape"+arm+".h")).write_text(code, encoding="utf-8")
        flags.extend(["/WX", str(HERE/"Replay.cpp")])
    env = dict(os.environ, TMP=str(work), TEMP=str(work))
    subprocess.run(flags, cwd=work, env=env, timeout=45, check=True)
    return work/"Replay.exe"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=(*ARMS[1:], "verify", "pairs", "native-test"))
    parser.add_argument("--test-arm", choices=ARMS)
    parser.add_argument("--fp", choices=("precise", "fast"), default="precise")
    args = parser.parse_args()
    if (args.mode == "native-test") != bool(args.test_arm):
        parser.error("Choose a test arm only for native-test")
    if args.mode in ARMS:
        sys.stdout.buffer.write(proposal(ROOT, args.mode).encode("utf-8"))
    else:
        local = ROOT/"Local"
        local.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=local) as tmp:
            exe = build(ROOT, Path(tmp), args.fp, args.test_arm)
            command = [str(exe)] if args.test_arm else [str(exe), args.mode]
            subprocess.run(command, cwd=tmp, timeout=45, check=True)
