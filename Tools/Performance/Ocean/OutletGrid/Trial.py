"""Review and replay an editor-only Core trial. Never edits the project."""
import argparse
import difflib
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
SRC = "Source/UnwrittenLands/"
PINS = {
    "Island.cpp": "3dbfee80ed18832f05bb5dc638faa85bf41ac26b",
    "ShoreGrid.h": "c9abb9294fa073aa2af237e7a7c24f1c5b76b043",
    "OutletGrid.h": "3665aecfae7563c3ed0da4f2210f6aae11c74ee4",
    "CoastLandform.h": "fd46b732604d1348fdbd5c9142e79f29edf84a59",
    "CoastField.h": "cf2f2683e4d76e68421bdfd88f98582a8a005790",
    "CoastSwell.h": "cf581a21f3033e1d2c187f974b481c7d44b4f5dc",
    "CoastRill.h": "a108adae245cef6978858e8f5cef9b8d9cb4d8a2",
    "CoastCurrent.h": "1a93548ab943f1f9aded705b4ebb50ed79001b80",
    "CoastDrainage.h": "10ae23d6c0c17b2b17c3e9f9c69b5dbff63ca1be",
    "CoastBends.h": "28466c1dd1514ee145483a267784daec86828c2d",
    "CoastCreek.h": "6d0cb85a47ee8502f3664dbb6f55122f5c69d026",
    "CoastSwash.h": "7562d31ad62bc6555164c7b030a25d082ea8863f",
    "CoastPlume.h": "11521d80409038b7a8c38306f70872adeb2065dc",
    "Performance/Reach/Terms.h": "fe959ebc4f6da0a1e53240ccb6381a441cac179f",
}
TEST = "54f8ab2f242432a2b709cde836d031d6f0a191cf"
RUNOFF = {**PINS,
          "Island.cpp": ("667746b01d635b0acd652fea56b1841579bca1d6",
                         "428c4f52f7e571001bbeeec726e99adbcf5792ca"),
          "CoastPlume.h": "99c3fe4395476e51e8d0f7ddd441f89084158c2c",
          "CoastRunoff.h": "72b6cc29d0f2ca5ee99285f847636b5b3a9205ae"}


def checked(path, pin):
    with path.open("rb") as stream:
        data = stream.read(131073)
    if len(data) > 131072:
        raise ValueError("Oversize source")
    data = data.replace(b"\r\n", b"\n")
    reviewed = pin if isinstance(pin, tuple) else (pin,)
    if hashlib.sha1(b"blob %d\0" % len(data)+data).hexdigest() not in reviewed:
        raise ValueError("Review changed " + path.name)
    return data.decode("utf-8")


def once(text, old, new):
    if text.count(old) != 1:
        raise ValueError("Review changed integration point")
    return text.replace(old, new)


def header(text):
    # Extract the reviewed arithmetic once. The generic and row paths
    # retain one definition of the depth predicate and insertion order.
    first = text.index("            const double x=depth(a)")
    stop = text.index("        }\n        return mid;", first)
    body = "".join(line[8:] for line in text[first:stop].splitlines(True))
    body = once(body, "mid=std::max", "return std::max")
    helper = ("template<int Width,class DepthAt,class Insert>\n"
              "int ShoreMidpoint(int a,int b,double limit,DepthAt& depth,Insert& insert)\n{\n"
              + body + "}\n\n")
    new = text[:first]+"            mid=ShoreMidpoint<Width>(a,b,limit,depth,insert);\n"+text[stop:]
    anchor = "// Each original edge has one owner"
    rows = (HERE/"Rows.inl").read_text(encoding="utf-8")
    return once(new, anchor, helper + rows.rstrip() + "\n\n" + anchor)


def island(text):
    cache = "        Cache.Init(-1,3*Count);"
    new = once(text, cache, """#if WITH_EDITOR
        const bool Rows=GetNetMode()==NM_Standalone &&
            FParse::Param(FCommandLine::Get(),TEXT("ShoreRows")) &&
            Coast::ShoreRowOrder<Width>(Triangles.GetData(),Triangles.Num());
#else
        constexpr bool Rows=false;
#endif
        Cache.Init(-1,Rows ? Width-1 : 3*Count);""")
    begin = """        Coast::ShoreGrid<Width>(Triangles.GetData(),Triangles.Num(),ShoreDetailDepth,Cache.GetData(),
            [&](int32 I){ return -P[I].Z*.01; },Insert,
            [&](int32 A,int32 B,int32 C)
            {"""
    new = once(new, begin, """        auto SampleDepth=[&](int32 I){ return -P[I].Z*.01; };
        auto RefineFace=[&](int32 A,int32 B,int32 C)
        {""")
    return once(new, """                if (Refine && Grid.Near(WaterP[A].X*.01,WaterP[A].Y*.01)) Grid.Refine(A,B,C,Mid,Emit);
                else Emit(A,B,C);
            });""", """            if (Refine && Grid.Near(WaterP[A].X*.01,WaterP[A].Y*.01)) Grid.Refine(A,B,C,Mid,Emit);
            else Emit(A,B,C);
        };
        if (Rows) Coast::ShoreRows<Width>(ShoreDetailDepth,Cache.GetData(),SampleDepth,Insert,RefineFace);
        else Coast::ShoreGrid<Width>(Triangles.GetData(),Triangles.Num(),ShoreDetailDepth,Cache.GetData(),
                                     SampleDepth,Insert,RefineFace);
#if WITH_EDITOR
        if (Probe.Audit) UE_LOG(LogTemp,Display,TEXT("GENESIS_SHORE_ROWS enabled=%d allocated=%llu"),
            int32(Rows),static_cast<unsigned long long>(Cache.GetAllocatedSize()));
#endif""")


def inputs(root):
    pins = RUNOFF if (root/SRC/"CoastRunoff.h").is_file() else PINS
    src = {name: checked(root/SRC/name, pin) for name, pin in pins.items()}
    return src, checked(root/"Tests/ShoreGrid.cpp", TEST)


def patch(root):
    src, _ = inputs(root)
    result = []
    for name, edit in (("ShoreGrid.h", header), ("Island.cpp", island)):
        old = src[name]
        path = SRC + name
        result.extend(difflib.unified_diff(old.splitlines(True), edit(old).splitlines(True), "a/"+path, "b/"+path))
    return "".join(result)

def fixture(test, runoff=False):
    # Invoke Core's original outlet, interpolation and perimeter assertions
    # after comparing all first-pass callbacks on the same input.
    test = test.replace("../Source/UnwrittenLands/", "")
    test = once(test, "int main()", "void NativeTests()")
    if runoff:
        # Reuse exactly the same vertices, topology and interpolation checks
        # at both endpoints of the new wetness range.
        test = once(test, "        const Coast::Plume jet{grid.X,grid.Y,grid.U,grid.V,.23207};",
                    """        const Coast::Plume dry{grid.X,grid.Y,grid.U,grid.V,.23207};
        for (double wet : {0., 1.})
        {
        const auto jet=dry.WithRunoff(wet);
        assert(std::abs(jet.Rate-(wet ? .3132945 : .23207))<1.e-10);
        std::printf("wet=%.0f rate=%.7f ",wet,jet.Rate);""")
        test = once(test, "        assert(after<before);", "        assert(after<before);\n        }")
    # The stock test allocates its cache before building the inputs. Exclude
    # terrain generation from times, but include cache init and order checks.
    test = once(test, "base,cache(3*W*W,-1);", "base;")
    return once(test, """    Coast::ShoreGrid<W>(base.data(),int(base.size()),5.,cache.data(),
        [&](int i){return v[i].d;},insert,emit);""", """    auto depth=[&](int i){return v[i].d;};
    if (Timing)
    {
        if (version==5) Benchmark<W>(base,depth,seed);
        return;
    }
    Verify<W>(base,depth,seed);
    Coast::ShoreRows<W>(5.,Scratch.data(),depth,insert,emit);""")


def build(work, root):
    src, test = inputs(root)
    island(src["Island.cpp"])
    def write(name, text):
        (work/name).parent.mkdir(exist_ok=True, parents=True)
        (work/name).write_text(text, encoding="utf-8")
    for name, body in src.items():
        if name.endswith(".h"):
            write(name, header(body) if name == "ShoreGrid.h" else body)
    write("Stock.h", once(src["ShoreGrid.h"], "namespace Coast", "namespace Stock"))
    write("Fixture.inl", fixture(test, runoff="CoastRunoff.h" in src))
    subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/O2", "/W4", "/WX", "/EHsc", "/permissive-",
                    "/fp:precise", "/I.", "/FeReplay.exe", str(HERE/"Replay.cpp")],
                   cwd=work, check=True, timeout=45)
    return work/"Replay.exe"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--patch", action="store_true")
    mode.add_argument("--verify", action="store_true")
    mode.add_argument("--pairs", action="store_true")
    args = parser.parse_args()
    if args.patch:
        sys.stdout.buffer.write(patch(args.root).encode("utf-8"))
    else:
        local = ROOT/"Local"
        local.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=local) as directory:
            exe = build(Path(directory), args.root)
            subprocess.run([str(exe), "--pairs" if args.pairs else "--verify"], cwd=directory,
                           check=True, timeout=45)
