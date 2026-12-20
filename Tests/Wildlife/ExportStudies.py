"""Write review-only GLBs to ignored local storage. No Content or save changes."""
import hashlib
import json
from pathlib import Path
import runpy
import struct


HERE = Path(__file__).resolve().parent
SHELF = HERE.parents[1] / "Local" / "Fauna"


def save(name, pieces):
    size = sum(map(len, pieces))
    if not 28 < size <= 20 * 1024**2:
        raise ValueError("Unexpected study size")
    digest = hashlib.sha256()
    for piece in pieces:
        digest.update(piece)
    path = SHELF / name
    # Never overwrite an artist's file or duplicate an identical export.
    if not path.exists():
        with path.open("xb") as out:
            for piece in pieces:
                out.write(piece)
    with path.open("rb") as data:
        if hashlib.file_digest(data, "sha256").digest() != digest.digest():
            raise ValueError(f"Different study at {path}")
    print(name, size, digest.hexdigest())


def squirrel():
    writer = runpy.run_path(str(HERE / "PineStage.py"))
    review = runpy.run_path(str(HERE / "PineReview.py"))
    mesh, _ = review["controls"]()
    glb = writer["package"](mesh)
    writer["check_body"](mesh, glb)
    save("PineClimber-147.glb", [glb])


def beaver():
    motion = runpy.run_path(str(HERE / "BeaverPaddle.py"))
    rig = motion["rig"]
    doc, binary = rig["source"](SHELF / rig["file"])
    motion["inspect_tracks"](doc, binary)
    updated, extra = motion["append_tracks"](doc, binary)
    if (updated["animations"][:5] != doc["animations"] or
            updated["meshes"] != doc["meshes"] or updated["skins"] != doc["skins"]):
        raise ValueError("Modified land clips or skin")
    # GLB permits up to three padding bytes after the declared buffer.
    body = binary[:doc["buffers"][0]["byteLength"]]
    size = len(body) + len(extra)
    if updated["buffers"][0]["byteLength"] != size:
        raise ValueError("Water tracks must follow the embedded land data")
    for clip in updated["animations"][5:]:
        for channel in clip["channels"]:
            sampler = clip["samplers"][channel["sampler"]]
            for index in (sampler["input"], sampler["output"]):
                view = updated["bufferViews"][updated["accessors"][index]["bufferView"]]
                start = view["byteOffset"]
                if start % 4 or start < len(body) or start + view["byteLength"] > size:
                    raise ValueError("Invalid channel offset")
    desc = json.dumps(updated, separators=(",", ":"), allow_nan=False).encode()
    desc += b" " * (-len(desc) % 4)
    pad = bytes(-size % 4)
    total = 28 + len(desc) + size + len(pad)
    head = struct.pack("<4sIII4s", b"glTF", 2, total, len(desc), b"JSON")
    chunk = struct.pack("<I4s", size + len(pad), b"BIN\0")
    save("BeaverBank-147.glb", [head, desc, chunk, body, extra, pad])


if __name__ == "__main__":
    SHELF.mkdir(parents=True, exist_ok=True)
    squirrel()
    beaver()
