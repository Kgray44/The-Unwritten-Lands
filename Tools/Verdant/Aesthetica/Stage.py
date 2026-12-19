"""Make an empty content-only authoring project. No renderer or lease acquisition."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import shutil
import subprocess

from Surfaces import CHANNELS, ORIGINALS

ROOT = Path(__file__).resolve().parents[3]
OUTPUT = ROOT / "Tests/Verdant/Aesthetica/Generated"
ASSETS = Path("Content/UnwrittenLands/Environment")


def stage(source, job, bars=False, ridge=False, bedrock=False, watershed=False, escarpment=False,
          spall=False, fracture=False, humus=False, facies=False, catchment=False, litter=False, seat=False,
          sod=False, drift=False, understory=False, berm=False, granofels=False, swale=False, mulch=None, headwall=None,
          massif=False, colluvium=False, lamina=False, ecotone=False, forest_floor=False):
    editions = ("F1", "F2", "F3", "F4", "F4B", "Valley", "Escarpment", "Cove", "Fracture",
                "Humus", "Facies", "Catchment", "Litter", "StoneSeat", "Sod", "Drift",
                "Understory", "Berm", "Granofels", "Swale", "Mulch", "Regolith", "Foliation", "Massif", "Colluvium", "Ecotone", "ForestFloor")
    if not job.isalnum() or job in editions+("Lamina",):
        raise ValueError("Use a new alphanumeric job")
    project = OUTPUT / job
    copies = []

    def asset(folder, rel, ref="38d60c69"):
        pointer = subprocess.check_output(["git", "show", ref+":"+rel.as_posix()],
                                          cwd=ROOT, text=True)
        path = folder / rel
        if "oid sha256:"+sha256(path.read_bytes()).hexdigest() not in pointer.splitlines():
            raise ValueError("Unreviewed binary or LFS pointer " + str(rel))
        copies.append((path, project/rel))

    if sum((bars, ridge, bedrock, watershed, escarpment, spall, fracture, humus, facies, catchment,
            litter, seat, sod, drift, understory, berm, granofels, swale, mulch is not None, headwall is not None,
            massif, colluvium, lamina, ecotone, forest_floor)) > 1:
        raise ValueError("Use independent private projects")
    if headwall not in (None,"Foliation","Regolith"):
        raise ValueError("Unknown Headwall control")
    stone = seat or headwall=="Foliation"
    extension = understory or berm
    from_mulch = massif or colluvium or ecotone or forest_floor
    if from_mulch:
        import Massif
        mulch = Massif.SWALE
    if mulch is not None and (len(mulch)!=40 or any(c not in "0123456789abcdef" for c in mulch)):
        raise ValueError("Supply the full approved Swale commit")
    landscape = drift or swale or extension or mulch is not None or headwall=="Regolith"
    derived = humus or facies or catchment or litter or sod or landscape
    cliff = escarpment or fracture or derived
    valley = watershed or cliff
    if spall:
        asset(source, ASSETS.parent/"Landscape/M_LittoralBeds.uasset")
    elif ridge or bedrock or valley or stone:
        if ridge or bedrock:
            asset(source, ASSETS.parent/"Landscape/M_LittoralBeds.uasset")
        base = "Gneiss" if ridge or stone else "Duff"
        maps = ("Gneiss",) if ridge or stone else ("Gneiss", "Duff")
        for name in ("M_"+base, "MI_"+base, *("T_"+m+"_"+ch for m in maps for ch in CHANNELS)):
            asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/F1"/(name+".uasset"), "e2e9315f")
        if valley:
            for channel in CHANNELS:
                asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/F2"/("T_Shingle_"+channel+".uasset"), "e2e9315f")
        if cliff:
            for prefix in ("M_", "MI_"):
                asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/Valley"/(prefix+"Watershed.uasset"), "fca42b01")
            if fracture or derived:
                for item in ("M_Escarpment", "MI_Escarpment", "T_Fissure_Field"):
                    asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/Escarpment"/(item+".uasset"), "dbc97998")
            if derived:
                for item in ("M_Fracture", "MI_Fracture", "T_Fracture_Field"):
                    asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/Fracture"/(item+".uasset"), "f84e6cd4")
            if litter or sod or landscape:
                for item in ("M_Catchment","MI_Catchment"):
                    asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/Catchment"/(item+".uasset"), "c66c6421")
            if sod or landscape:
                for item in ("M_Litter","MI_Litter","T_Litter_Pigment","T_Litter_Field"):
                    asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/Litter"/(item+".uasset"), "184a15f8")
            if mulch is not None:
                for item in ("M_Swale","MI_Swale","T_Swale_Field"):
                    asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/Swale"/(item+".uasset"), mulch)
            if from_mulch:
                for item in ("M_Mulch","MI_Mulch"):
                    asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/Mulch"/(item+".uasset"), Massif.MULCH)
            if extension:
                for item in ("M_Drift","MI_Drift","T_Drift_Field"):
                    asset(ROOT, ASSETS.parent/"Verdant/Aesthetica/Drift"/(item+".uasset"), "210b761c")
        if escarpment or fracture or sod or drift or berm or swale or massif:
            name = ("Massif" if massif else "Swale" if swale else "Berm" if berm else "Drift" if drift else "Sod" if sod else
                    "Fracture" if fracture else "Escarpment")
            data = json.loads(Path(__file__).with_name(name+".json").read_text())
            path = OUTPUT/name/("T_"+("Fissure" if escarpment else name)+"_Field.tga")
            if data["name"] != path.name or sha256(path.read_bytes()).hexdigest() != data["sha256"]:
                raise ValueError("Unreviewed section")
            copies.append((path, project/path.relative_to(ROOT)))
    elif lamina:
        source_file = OUTPUT/"Lamina/T_Lamina_Field.tga"
        manifest = json.loads(Path(__file__).with_name("Lamina.json").read_text())
        if manifest["name"]!=source_file.name or sha256(source_file.read_bytes()).hexdigest()!=manifest["sha256"]:
            raise ValueError("Unreviewed section")
        copies.append((source_file,project/source_file.relative_to(ROOT)))
    elif not granofels:
        for base, _ in ORIGINALS.values():
            for tag in ("M_", "MI_"):
                asset(source, ASSETS / (tag + base + ".uasset"))
    editions = () if ridge or bedrock or valley or spall or stone else (("F1", "F2") if bars else ("F1",))
    if litter:
        editions = ("Litter",)
    if granofels:
        editions = ("Granofels",)
    if lamina:
        editions = ()
    for edition in editions:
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
    plugins = ["PythonScriptPlugin", "EditorScriptingUtilities"]
    if spall:
        plugins.append("GeometryScripting")
    (project/"VASurfaces.uproject").write_text(json.dumps({
        "FileVersion": 3, "EngineAssociation": "5.9",
        "Plugins": [{"Name": name, "Enabled": True} for name in plugins]}), encoding="utf-8")
    print(project/"VASurfaces.uproject")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path, help="Read-only source project with resolved Windward materials")
    p.add_argument("job")
    mode = p.add_mutually_exclusive_group()
    mode.add_argument("--bars", action="store_true")
    mode.add_argument("--ridge", action="store_true")
    mode.add_argument("--bedrock", action="store_true")
    mode.add_argument("--watershed", action="store_true")
    mode.add_argument("--escarpment", action="store_true")
    mode.add_argument("--spall", action="store_true")
    mode.add_argument("--fracture", action="store_true")
    mode.add_argument("--humus", action="store_true")
    mode.add_argument("--facies", action="store_true")
    mode.add_argument("--catchment", action="store_true")
    mode.add_argument("--litter", action="store_true")
    mode.add_argument("--seat", action="store_true")
    mode.add_argument("--sod", action="store_true")
    mode.add_argument("--drift", action="store_true")
    mode.add_argument("--understory", action="store_true")
    mode.add_argument("--berm", action="store_true")
    mode.add_argument("--granofels", action="store_true")
    mode.add_argument("--swale", action="store_true")
    mode.add_argument("--mulch",metavar="SWALE_REV",help="Use the verified native Swale parent and field")
    mode.add_argument("--massif",action="store_true",help="Use verified Mulch and the folded cliff field")
    mode.add_argument("--lamina",action="store_true",help="One independent replacement section for the existing Massif slot")
    mode.add_argument("--colluvium",action="store_true",help="Use verified Mulch for the mixed sediment study")
    mode.add_argument("--ecotone",action="store_true",help="Use verified Mulch for the forest and meadow study")
    mode.add_argument("--forest-floor",action="store_true",help="Use only Mulch as the Verdant II ground control")
    mode.add_argument("--headwall",choices=("Regolith","Foliation"))
    args = p.parse_args()
    stage(**vars(args))
