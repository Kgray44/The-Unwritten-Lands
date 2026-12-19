"""Make an empty content-only authoring project. No renderer or lease acquisition."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import shutil
import subprocess

from Surfaces import ORIGINALS

ROOT = Path(__file__).resolve().parents[3]
OUTPUT = ROOT / "Tests/Verdant/Aesthetica/Generated"
ASSETS = Path("Content/UnwrittenLands/Environment")


def stage(source, job, bars=False):
    if not job.isalnum() or job in ("F1", "F2"):
        raise ValueError("Use a new alphanumeric job")
    project = OUTPUT / job
    copies = []
    for base, _ in ORIGINALS.values():
        for tag in ("M_", "MI_"):
            rel = ASSETS / (tag + base + ".uasset")
            pointer = subprocess.check_output(["git", "show", "38d60c69:"+rel.as_posix()],
                                              cwd=ROOT, text=True)
            path = source / rel
            if "oid sha256:"+sha256(path.read_bytes()).hexdigest() not in pointer.splitlines():
                raise ValueError("Unreviewed binary or LFS pointer " + str(rel))
            copies.append((path, project/rel))
    for edition in (("F1", "F2") if bars else ("F1",)):
        manifest = json.loads(Path(__file__).with_name(edition+".json").read_text())
        for name, data in manifest["files"].items():
            path = OUTPUT / edition / name
            if path.parent != OUTPUT/edition or sha256(path.read_bytes()).hexdigest() != data["sha256"]:
                raise ValueError("Unknown texture " + name)
            copies.append((path, project/path.relative_to(ROOT)))
    project.mkdir(exist_ok=False)
    for src, dst in copies:
        dst.parent.mkdir(exist_ok=True, parents=True)
        shutil.copyfile(src, dst)
    (project/"Config").mkdir()
    # Only an engine map in this disposable project. No plugin or settings
    # changes to the game, no game module, build or saved world to shadow.
    (project/"Config/DefaultEngine.ini").write_text(
        "[/Script/EngineSettings.GameMapsSettings]\nEditorStartupMap=/Engine/Maps/Entry\n"
        "GameDefaultMap=/Engine/Maps/Entry\n", encoding="utf-8")
    (project/"VASurfaces.uproject").write_text(json.dumps({
        "FileVersion": 3, "EngineAssociation": "5.9",
        "Plugins": [{"Name": name, "Enabled": True} for name in
                    ("PythonScriptPlugin", "EditorScriptingUtilities")]}), encoding="utf-8")
    print(project/"VASurfaces.uproject")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path, help="Read-only source project with resolved Windward materials")
    p.add_argument("job")
    p.add_argument("--bars", action="store_true")
    args = p.parse_args()
    stage(args.source, args.job, args.bars)
