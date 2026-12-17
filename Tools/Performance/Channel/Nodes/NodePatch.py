"""Print a review diff for Creek.cpp. No file writes or automatic application."""
import argparse
import difflib
import hashlib
from pathlib import Path
import sys


ROOT = Path(__file__).resolve().parents[4]
SOURCE = "Source/UnwrittenLands/Creek.cpp"
# 038, through the end of stitching. Leave the render, shingle and query suffix alone.
END = "    BedIndices=MoveTemp(Stitched);\n"
PREFIX_SHA256 = "8227d28c54500f1c08aef09e5f7ddb77d8e2cf31066dece0ddd68b67746acfa5"

INCLUDES = '''#if UE_BUILD_DEVELOPMENT
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif
'''
SCRATCH = '''#if UE_BUILD_DEVELOPMENT
    TArray<int32> PatchNodeIds;
    if (D>=8 && D<=32 && FParse::Param(FCommandLine::Get(),TEXT("ChannelNodes")))
        PatchNodeIds.SetNumUninitialized((D+1)*(D+1));
#endif
'''
NODE_SIGNATURE = "    auto Node=[&](int I,int J,const FIntPoint& Range,bool Shared=true)"
FIND = '''        if (Shared)
        {
            if (const int32* Existing=Index.Find(Key)) return *Existing;
        }'''
ADD = "        if (Shared) Index.Add(Key,Id);"
PATCH_LOOP = '''            if (PatchNodeIds.Num())
            {
                // Visit each patch vertex when the original A,B,C,E walk first reaches it.
                // Only the perimeter participates in neighbour sharing and stitching.
                const int Stride=D+1;
                for (int J=0;J<D;++J)
                for (int I=0;I<D;++I)
                {
                    const int U=X*D+I,V=Y*D+J;
                    const int A=J*Stride+I,B=A+1,C=A+Stride,E=C+1;
                    if (!I && !J) PatchNodeIds[A]=Node(U,V,*Range);
                    if (!J) PatchNodeIds[B]=Node(U+1,V,*Range);
                    if (!I) PatchNodeIds[C]=Node(U,V+1,*Range);
                    PatchNodeIds[E]=Node(U+1,V+1,*Range,I+1==D || J+1==D);
                    Face(PatchNodeIds[A],PatchNodeIds[C],PatchNodeIds[B]);
                    Face(PatchNodeIds[B],PatchNodeIds[C],PatchNodeIds[E]);
                }
                continue;
            }
'''


def transform(text: str) -> str:
    """Return a patched copy of the pinned prefix, preserving the input newline style."""
    newline = "\r\n" if "\r\n" in text else "\n"
    original = text.replace("\r\n", "\n")
    if original.replace("\n", newline) != text or original.count(END) != 1:
        raise ValueError("Expected one complete Creek stitching block and consistent newlines")
    start, _, tail = original.partition(END)
    prefix = start + END
    if hashlib.sha256(prefix.encode("utf-8")).hexdigest() != PREFIX_SHA256:
        raise ValueError("Creek node or stitching source changed since 038")

    def replace(anchor, replacement):
        nonlocal prefix
        if original.count(anchor) != 1 or prefix.count(anchor) != 1:
            raise ValueError("Expected one original Creek anchor")
        prefix = prefix.replace(anchor, replacement)

    include = '#include "Materials/MaterialInstanceDynamic.h"\n'
    replace(include, include + INCLUDES)
    index = "    TMap<FIntPoint,int32> Index;\n"
    replace(index, index + SCRATCH)
    replace("    auto Node=[&](int I,int J,const FIntPoint& Range)", NODE_SIGNATURE)
    replace("        if (const int32* Existing=Index.Find(Key)) return *Existing;", FIND)
    replace("        Index.Add(Key,Id);", ADD)
    loop = "            for (int J=Y*D;J<(Y+1)*D;++J)\n"
    replace(loop, "#if UE_BUILD_DEVELOPMENT\n" + PATCH_LOOP + "#endif\n" + loop)
    return (prefix + tail).replace("\n", newline)


def generate(root=ROOT):
    text = (Path(root) / SOURCE).read_bytes().decode("utf-8")
    patched = transform(text)
    return "".join(difflib.unified_diff(text.splitlines(True), patched.splitlines(True),
                                        "a/" + SOURCE, "b/" + SOURCE))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT, help="source checkout to inspect")
    args = parser.parse_args()
    try:
        diff = generate(args.root)
    except (OSError, ValueError) as error:
        parser.error("Cannot read compatible Creek.cpp" if isinstance(error, OSError) else str(error))
    sys.stdout.buffer.write(diff.encode("utf-8"))
