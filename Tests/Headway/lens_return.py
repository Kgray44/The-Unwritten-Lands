"""Use the real camera method bodies with Meridian's portable archive on disposable images."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

from media_loss import fixture

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "Source" / "UnwrittenLands"
MERIDIAN = "b4ab7483f3899390f515b501d2e23c3f9a10c952"


def owner_types(name):
    return subprocess.check_output(
        ["git", "--no-lazy-fetch", "show", f"{MERIDIAN}:Tests/Meridian/{name}"],
        cwd=ROOT, encoding="utf-8")


def section(file, start, stop):
    data = (SRC / file).read_text(encoding="utf-8")
    i = data.index(start)
    return data[i:data.index(stop, i)]


def assemble(out):
    # Extend only the fixture declarations for the extra camera fields.
    types = owner_types("OwnerTypes.h").split("struct FFieldPrint {")[0]
    for old, new in [
        ("T* GetData(){", "const T* GetData()const{return this->data();} T* GetData(){"),
        ("int64 Ticks;", "int64 Ticks{};"),
        ("struct FRotator {", "struct FRotator { double Pitch{},Roll{}; static const FRotator ZeroRotator;"),
        ("struct FIntPoint {", "struct FIntPoint {static const FIntPoint ZeroValue;"),
        ("using std::string::string;", "using std::string::string; FString ToLower()const{return *this;}"),
    ]:
        if types.count(old) != 1:
            raise RuntimeError("Unexpected type fixture")
        types = types.replace(old, new)
    (out / "OwnerTypes.h").write_text(types, encoding="utf-8")
    archive = owner_types("ColdArchive.h").split("enum { FILEWRITE_Append")[0]
    archive = archive[:archive.index("using FMemoryReader=")] + archive[archive.index("struct IFileManager"):]
    archive = archive.replace("bool IsLoading()", "bool IsSaving()const{return Output!=nullptr;} bool IsLoading()")
    (out / "Archive.h").write_text(archive, encoding="utf-8")
    camera = "Equipment/FieldPrint.cpp"
    pieces = [
        section("Equipment/FieldCamera.h", "enum class EFieldReadiness", "struct FFieldViewIntent"),
        "namespace FieldPrint {",
        section(camera, "static bool NumericLeaf(", "static TOptional<FieldAtlas::FPreview> PreviewLeaf"),
        "}",
        section(camera, "FString FFieldPrint::LightLabel(", "FString UFieldCamera::CaptionForPreview("),
        section("Equipment/FieldDetails.cpp", "namespace FieldDetails", "TOptional<FFieldPrint> UFieldCamera::MatchPrint"),
        "namespace WayfinderPrints {",
        section("UI/WayfinderAlbum.cpp", "static bool Read(", "static bool Write("),
        "}",
        "namespace Headway::PrivateNotes {",
        section("Headway/PrivateNotes.inl", "inline Print Reference(", "bool FJournal::Deliver("),
    ]
    (out / "LensMethods.inl").write_text("\n".join(pieces), encoding="utf-8")


def run(out, b3):
    assemble(out)
    subprocess.run([
        "cl.exe", "/nologo", "/std:c++20", "/EHsc", "/permissive-", "/W4", "/WX", "/MD", "/utf-8",
        "/I" + str(out), "/I" + str(SRC), "/I" + str(b3 / "c"), ROOT / "Tests/Headway/Lens.cpp",
        b3 / "lib/Win64/Release/BLAKE3.lib"], cwd=out, check=True,
        env=dict(os.environ, TEMP=str(out), TMP=str(out)))
    a = out / "ScreenShot00001.png"
    b = out / "ScreenShot00002.png"
    image = fixture(b"\x22\x33\x44")
    a.write_bytes(image)
    b.write_bytes(image)  # Deliberate identical pixels, separate shutters.

    def step(phase):
        subprocess.run([out / "Lens.exe", phase], cwd=out, check=True)

    step("ford")
    first, = out.glob(a.name + ".*.lens")
    second, = out.glob(b.name + ".*.lens")
    saved = first.read_bytes()
    step("restart")
    book = (out / "ford.book").read_bytes()
    for phase, data in [
        ("new-id", (out / "other-id.bin").read_bytes()),
        ("other-world", (out / "other-world.bin").read_bytes()),
        ("other-leaf", second.read_bytes()),
        ("damaged", saved[:-1] + bytes([saved[-1] ^ 1])),
        ("truncated", saved[:-1]),
        ("oversize", bytes(513)),
    ]:
        first.write_bytes(data)
        step(phase)
    first.unlink()
    step("missing")
    first.write_bytes(saved)
    step("restored")
    if book != (out / "ford.book").read_bytes() or image != a.read_bytes() or image != b.read_bytes():
        raise RuntimeError("Unexpected notebook or image change")


if __name__ == "__main__":
    parent, library = (Path(x).resolve(strict=True) for x in sys.argv[1:])
    if parent.is_relative_to(ROOT):
        raise SystemExit("Use a private scratch parent outside the repository")
    with tempfile.TemporaryDirectory(prefix="headway-lens-", dir=parent) as directory:
        run(Path(directory), library)
