"""Write review-only GLBs to ignored local storage. No Content or save changes."""
import hashlib
import json
import math
from pathlib import Path
import runpy
import struct


HERE = Path(__file__).resolve().parent
SHELF = HERE.parents[1] / "Local" / "Fauna"


def verify_glb(path):
    with path.open("rb") as src:
        magic,version,total,n,jtag=struct.unpack("<4sIII4s",src.read(20))
        if (magic,version,total,jtag)!=(b"glTF",2,path.stat().st_size,b"JSON") or n>4*1024**2:
            raise ValueError("Corrupt header")
        doc=json.loads(src.read(n))
        size,btag=struct.unpack("<I4s",src.read(8))
        base=src.tell()
        length=doc["buffers"][0]["byteLength"]
        if btag!=b"BIN\0" or base+size!=total or not length<=size<=length+3:
            raise ValueError("Unexpected binary payload")
        for view in doc["bufferViews"]:
            if view["buffer"] or view.get("byteOffset",0)+view["byteLength"]>length:
                raise ValueError("Out of range view")
        joints=set(doc["skins"][0]["joints"])
        def read_floats(index,width):
            a=doc["accessors"][index]
            v=doc["bufferViews"][a["bufferView"]]
            if a["componentType"]!=5126 or a["type"]!={1:"SCALAR",4:"VEC4"}[width]:
                raise ValueError("Wrong animation format")
            offset=a.get("byteOffset",0)
            stride=v.get("byteStride",4*width)
            start=base+v.get("byteOffset",0)+offset
            if offset+stride*(a["count"]-1)+4*width>v["byteLength"]:
                raise ValueError("Key outside view")
            for i in range(a["count"]):
                src.seek(start+i*stride)
                yield struct.unpack("<%df"%width,src.read(4*width))
        for clip in doc["animations"]:
            seen=set()
            for channel in clip["channels"]:
                target=channel["target"]
                ident=target["node"],target["path"]
                if ident in seen or ident[0] not in joints:
                    raise ValueError("Invalid bone or duplicate target")
                seen.add(ident)
                sampler=clip["samplers"][channel["sampler"]]
                times=[t for t, in read_floats(sampler["input"],1)]
                if not times or not all(math.isfinite(t) and t>=0 for t in times) or any(b<=a for a,b in zip(times,times[1:])):
                    raise ValueError("Invalid clock")
                if doc["accessors"][sampler["output"]]["count"]!=len(times):
                    raise ValueError("Missing motion samples")
                if target["path"]=="rotation" and any(not abs(math.hypot(*q)-1)<.001 for q in read_floats(sampler["output"],4)):
                    raise ValueError("Invalid rotation")
        print(path.name, len(joints), [c["name"] for c in doc["animations"]])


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
    verify_glb(path)
    print(name, size, digest.hexdigest())


def squirrel():
    transfer = runpy.run_path(str(HERE / "PineTransfer.py"))
    mesh, _ = transfer["controls"]()
    save("PineTransfer-147.glb", [transfer["extended"](mesh)])
    escape = runpy.run_path(str(HERE / "PineEscape.py"))
    save("PineEscape-147.glb", [escape["study"](escape["art"]["build"]())])


def rabbit():
    brush = runpy.run_path(str(HERE / "BrushBody.py"))
    save("BrushRabbit-147.glb", [brush["study"](brush["build"]())])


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
    rabbit()
    beaver()
