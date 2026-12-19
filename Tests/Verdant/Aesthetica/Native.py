"""Inspect V4 native packages before admission. Read-only. Does not load UE."""
from hashlib import sha256
import json
from pathlib import Path
import re
import sys

from Check import F1, F2, ROOT, SOURCE, Surfaces

REL = Path("Content/UnwrittenLands/Verdant/Aesthetica")
GAME = "/Game/UnwrittenLands/Verdant/Aesthetica/"


def inspect(project):
    root = (project / REL).resolve()
    shaders = {k: Surfaces.derive(k, body) for k, body in SOURCE.items()}
    shaders["Shingle"] = Surfaces.with_shingle(shaders["Duff"])
    references = {}
    for edition, manifest in (("F1", F1), ("F2", F2)):
        for kind in manifest["seeds"]:
            master = edition + "/M_" + kind
            references[edition + "/MI_" + kind] = [master]
            references[master] = []
            for name in (("Duff", "Shingle") if kind == "Shingle" else (kind,)):
                for channel in Surfaces.CHANNELS:
                    texture = ("F2" if name == "Shingle" else "F1") + "/T_" + name + "_" + channel
                    references[texture] = []
                    references[master].append(texture)
    found = {p.relative_to(root).with_suffix("").as_posix() for p in root.rglob("*.uasset")}
    if found != set(references):
        raise ValueError("Wrong package set " + str(found ^ set(references)))
    inventory = {}
    for key, deps in sorted(references.items()):
        p = root / (key + ".uasset")
        data = p.read_bytes()
        # Reject pointers, unreviewed project dependencies and absolute local
        # import paths. Source filenames should be relative to the package.
        if not data.startswith(b"\xc1\x83\x2a\x9e"):
            raise ValueError("Not a native package " + key)
        for path in ("\\Users\\", "/Users/", str(Path.home()), ".codex", "VASurfaces.uproject"):
            if any(path.lower().encode(fmt) in data.lower() for fmt in ("utf-8", "utf-16-le")):
                raise ValueError("Local path in " + key)
        names = {p.decode() for p in re.findall(rb"/Game/[a-zA-Z0-9_/-]+", data)}
        expected = {GAME+name for name in [key, *deps]}
        if names != expected:
            raise ValueError(key + " unexpected/missing path " + repr(names ^ expected))
        if p.stem.startswith("M_"):
            shader = shaders[p.stem[2:]].encode()
            if shader not in data.replace(b"\r", b""):
                raise ValueError("Shader differs in " + key)
        if p.stem.startswith("T_") and (p.stem+".tga").encode() not in data:
            raise ValueError("Missing source tag " + key)
        inventory[key] = {"bytes": len(data), "sha256": sha256(data).hexdigest()}
    return inventory


if __name__ == "__main__":
    print(json.dumps(inspect(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT), indent=2))
