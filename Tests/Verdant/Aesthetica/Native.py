"""Inspect V4 native packages before admission. Read-only. Does not load UE."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess

from Check import F1, F2, ROOT, SOURCE, Surfaces
from Tools.Verdant.Aesthetica import Catchment
from Tools.Verdant.Aesthetica import Bedrock, Distance, Escarpment, Facies, Fracture, Humus, Ridge, Spall, Watershed

REL = Path("Content/UnwrittenLands/Verdant/Aesthetica")
GAME = "/Game/UnwrittenLands/Verdant/Aesthetica/"


def inspect(project, ridge_only=False, bedrock_only=False, distance_only=False, watershed_only=False,
            escarpment_only=False, spall_only=False, fracture_only=False, humus_only=False, facies_only=False,
            scarp_faces_only=False, catchment_only=False, litter_only=False, seat_only=False, sod_only=False, drift_only=False,
            understory_only=False, berm_only=False, granofels_only=False, swale_only=False, mulch=None, headwall=None,
            massif_only=False, colluvium_only=False, lamina_only=False, ecotone_only=False, forest_floor_only=False):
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
    isolated = sum((ridge_only, bedrock_only, distance_only, watershed_only, escarpment_only,
                    spall_only, fracture_only, humus_only, facies_only, scarp_faces_only, catchment_only,
                    litter_only, seat_only, sod_only, drift_only, understory_only, berm_only, granofels_only, swale_only,
                    mulch is not None, headwall is not None, massif_only, colluvium_only, lamina_only, ecotone_only, forest_floor_only))
    if isolated > 1:
        raise ValueError("Check one isolated project at a time")
    if headwall not in (None,"Foliation","Regolith"):
        raise ValueError("Unknown Headwall control")
    extension = understory_only or berm_only
    from_mulch = massif_only or colluvium_only or ecotone_only or forest_floor_only
    if from_mulch or (root / "Massif").exists():
        from Tools.Verdant.Aesthetica import Massif
        if from_mulch:
            mulch = Massif.SWALE
    if mulch is not None and not re.fullmatch("[0-9a-f]{40}",mulch):
        raise ValueError("Supply the full approved Swale commit")
    landscape = drift_only or swale_only or extension or mulch is not None or headwall=="Regolith"
    organic = litter_only or sod_only or landscape
    derived = humus_only or facies_only or catchment_only or organic
    cliff = escarpment_only or fracture_only or derived
    if bedrock_only or distance_only or watershed_only or cliff:
        references = {k: v for k, v in references.items() if k.startswith("F1/") and
                      ("Duff" in k or k.startswith("F1/T_Gneiss_"))}
    if watershed_only or cliff or (root / "Valley").exists():
        shaders["Watershed"] = Watershed.from_duff(shaders["Duff"])
        gravel = ["F2/T_Shingle_"+ch for ch in Surfaces.CHANNELS]
        if watershed_only or cliff:
            references.update({key: [] for key in gravel})
        references["Valley/M_Watershed"] = references["F1/M_Duff"] + gravel + [
            "F1/T_Gneiss_"+ch for ch in Surfaces.CHANNELS]
        references["Valley/MI_Watershed"] = ["Valley/M_Watershed"]
    if cliff or (root / "Escarpment").exists():
        shaders["Escarpment"] = Escarpment.derive(shaders["Watershed"])
        extra = "Escarpment/T_Fissure_Field"
        references[extra] = []
        references["Escarpment/M_Escarpment"] = references["Valley/M_Watershed"]+[extra]
        references["Escarpment/MI_Escarpment"] = ["Escarpment/M_Escarpment"]
    if fracture_only or derived or (root / "Fracture").exists():
        shaders["Fracture"] = Fracture.derive(shaders["Escarpment"])
        extra = "Fracture/T_Fracture_Field"
        references[extra] = []
        references["Fracture/M_Fracture"] = references["Escarpment/M_Escarpment"]+[extra]
        references["Fracture/MI_Fracture"] = ["Fracture/M_Fracture"]
    if humus_only or (root / "Humus").exists():
        shaders["Humus"] = Humus.derive(shaders["Fracture"])
        references["Humus/M_Humus"] = references["Fracture/M_Fracture"]
        references["Humus/MI_Humus"] = ["Humus/M_Humus"]
    if facies_only or (root / "Facies").exists():
        shaders["Facies"] = Facies.derive(shaders["Fracture"])
        references["Facies/M_Facies"] = references["Fracture/M_Fracture"]
        references["Facies/MI_Facies"] = ["Facies/M_Facies"]
    if catchment_only or organic or (root / "Catchment").exists():
        shaders["Catchment"] = Catchment.derive(shaders["Fracture"])
        references["Catchment/M_Catchment"] = references["Fracture/M_Fracture"]
        references["Catchment/MI_Catchment"] = ["Catchment/M_Catchment"]
    if organic or (root / "Litter").exists():
        from Tools.Verdant.Aesthetica import LitterLayer
        shaders["Litter"] = LitterLayer.derive(shaders["Catchment"])
        extra = ["Litter/T_Litter_Pigment","Litter/T_Litter_Field"]
        references.update({p:[] for p in extra})
        references["Litter/M_Litter"] = references["Catchment/M_Catchment"]+extra
        references["Litter/MI_Litter"] = ["Litter/M_Litter"]
    if sod_only or (root / "Sod").exists():
        from Tools.Verdant.Aesthetica import SodLayer
        shaders["Sod"] = SodLayer.derive(shaders["Litter"])
        references["Sod/T_Sod_Field"] = []
        references["Sod/M_Sod"] = references["Litter/M_Litter"]+["Sod/T_Sod_Field"]
        references["Sod/MI_Sod"] = ["Sod/M_Sod"]
    if drift_only or extension or (root / "Drift").exists():
        from Tools.Verdant.Aesthetica import DriftLayer
        shaders["Drift"] = DriftLayer.derive(shaders["Litter"])
        references["Drift/T_Drift_Field"] = []
        references["Drift/M_Drift"] = references["Litter/M_Litter"]+["Drift/T_Drift_Field"]
        references["Drift/MI_Drift"] = ["Drift/M_Drift"]
    if swale_only or mulch is not None or (root / "Swale").exists():
        from Tools.Verdant.Aesthetica import SwaleLayer
        shaders["Swale"] = SwaleLayer.derive(shaders["Litter"])
        references["Swale/T_Swale_Field"] = []
        references["Swale/M_Swale"] = references["Litter/M_Litter"]+["Swale/T_Swale_Field"]
        references["Swale/MI_Swale"] = ["Swale/M_Swale"]
    if mulch is not None or (root / "Mulch").exists():
        from Tools.Verdant.Aesthetica import Mulch
        shaders["Mulch"] = Mulch.derive(shaders["Swale"])
        references["Mulch/M_Mulch"] = references["Swale/M_Swale"]
        references["Mulch/MI_Mulch"] = ["Mulch/M_Mulch"]
    if massif_only or (root / "Massif").exists():
        shaders["Massif"] = Massif.derive(shaders["Mulch"])
        references["Massif/T_Massif_Field"] = []
        references["Massif/M_Massif"] = references["Mulch/M_Mulch"]+["Massif/T_Massif_Field"]
        references["Massif/MI_Massif"] = ["Massif/M_Massif"]
    if colluvium_only or (root / "Colluvium").exists():
        from Tools.Verdant.Aesthetica import Colluvium
        shaders["Colluvium"] = Colluvium.derive(shaders["Mulch"])
        references["Colluvium/M_Colluvium"] = references["Mulch/M_Mulch"]
        references["Colluvium/MI_Colluvium"] = ["Colluvium/M_Colluvium"]
    if ecotone_only or (root / "Ecotone").exists():
        from Tools.Verdant.Aesthetica import Ecotone
        shaders["Ecotone"] = Ecotone.derive(shaders["Mulch"])
        references["Ecotone/M_Ecotone"] = references["Mulch/M_Mulch"]
        references["Ecotone/MI_Ecotone"] = ["Ecotone/M_Ecotone"]
    if forest_floor_only or (root / "ForestFloor").exists():
        from Tools.Verdant.Aesthetica import ForestFloor
        shaders["ForestFloor"] = ForestFloor.derive(shaders["Mulch"])
        references["ForestFloor/M_ForestFloor"] = references["Mulch/M_Mulch"]
        references["ForestFloor/MI_ForestFloor"] = ["ForestFloor/M_ForestFloor"]
    if understory_only or (root / "Understory").exists():
        from Tools.Verdant.Aesthetica import Understory
        shaders["Understory"] = Understory.derive(shaders["Drift"])
        references["Understory/M_Understory"] = references["Drift/M_Drift"]
        references["Understory/MI_Understory"] = ["Understory/M_Understory"]
    if berm_only or (root / "Berm").exists():
        from Tools.Verdant.Aesthetica import BermLayer
        shaders["Berm"] = BermLayer.derive(shaders["Drift"])
        references["Berm/T_Berm_Field"] = []
        references["Berm/M_Berm"] = references["Drift/M_Drift"]+["Berm/T_Berm_Field"]
        references["Berm/MI_Berm"] = ["Berm/M_Berm"]
    if headwall=="Regolith" or (root/"Regolith").exists():
        from Tools.Verdant.Aesthetica import Headwall
        shaders["Regolith"] = Headwall.regolith(shaders["Litter"])
        references["Regolith/M_Regolith"] = references["Litter/M_Litter"]
        references["Regolith/MI_Regolith"] = ["Regolith/M_Regolith"]
    if ridge_only or seat_only or headwall=="Foliation":
        references = {k: v for k, v in references.items() if "Gneiss" in k}
    if headwall=="Foliation" or (root/"Foliation").exists():
        from Tools.Verdant.Aesthetica import Headwall
        shaders["Foliation"] = Headwall.foliation(shaders["Gneiss"])
        references["Foliation/M_Foliation"] = references["F1/M_Gneiss"]
        references["Foliation/MI_Foliation"] = ["Foliation/M_Foliation"]
    if seat_only or (root / "StoneSeat").exists():
        from Tools.Verdant.Aesthetica import StoneSeat
        shaders["StoneSeat"] = StoneSeat.derive(shaders["Gneiss"])
        references["StoneSeat/M_StoneSeat"] = references["F1/M_Gneiss"]
        references["StoneSeat/MI_StoneSeat"] = ["StoneSeat/M_StoneSeat"]
    if ridge_only or (root / "F3").exists():
        shaders.update(Shoulder=Ridge.shoulder(shaders["Gneiss"]), Ledge=Ridge.LEDGE)
        for kind in ("Ledge", "Shoulder"):
            master = "F3/M_" + kind
            references[master] = references["F1/M_Gneiss"]
            references["F3/MI_"+kind] = [master]
    for edition, required in (("F4", bedrock_only), ("F4B", distance_only)):
        if not (required or (root / edition).exists()):
            continue
        shaders.update(Bedrock=Bedrock.bedrock(shaders["Duff"]), Outcrop=Bedrock.OUTCROP)
        rock = ["F1/T_Gneiss_"+ch for ch in Surfaces.CHANNELS]
        references[edition+"/M_Bedrock"] = references["F1/M_Duff"] + rock
        references[edition+"/M_Outcrop"] = rock
        for kind in ("Bedrock", "Outcrop"):
            references[edition+"/MI_"+kind] = [edition+"/M_"+kind]
    if spall_only or scarp_faces_only:
        references.clear()
    with_faces = not isolated and (root / "Scarps").exists()
    if spall_only or with_faces or ((root / "Cove").exists() and not scarp_faces_only):
        references["Cove/"+Spall.NAME] = [Spall.ROCK]
    if scarp_faces_only or with_faces:
        from Tools.Verdant.Aesthetica import ScarpFaces
        if ScarpFaces.ADDITIONS!=("SM_SlipBed","SM_Splinters"):
            raise ValueError("Unexpected Scarp mesh recipe")
        for name in ScarpFaces.ADDITIONS:
            references["Scarps/"+name] = [Spall.ROCK]
    if spall_only or scarp_faces_only:
        rock = Path("Content/UnwrittenLands/Landscape/M_LittoralBeds.uasset")
        pin = subprocess.check_output(["git", "show", "38d60c69:"+rock.as_posix()], cwd=ROOT, text=True)
        if "oid sha256:"+sha256((project/rock).read_bytes()).hexdigest() not in pin.splitlines():
            raise ValueError("Changed Landscape stone")
    if granofels_only or lamina_only:
        references.clear()
    if lamina_only or (not isolated and (root / "Lamina").exists()):
        references["Lamina/T_Lamina_Field"] = []
    if granofels_only or (not isolated and (root / "Granofels").exists()):
        for ch in Surfaces.CHANNELS:
            references["Granofels/T_Granofels_"+ch] = []
    found = {p.relative_to(root).with_suffix("").as_posix() for p in root.rglob("*.uasset")}
    if found != set(references):
        raise ValueError("Wrong package set " + str(found ^ set(references)))
    inventory = {}
    for key, deps in sorted(references.items()):
        p = root / (key + ".uasset")
        data = p.read_bytes()
        if ((isolated and key.startswith(("F1/", "F2/"))) or (cliff and key.startswith("Valley/"))
                or ((fracture_only or derived) and key.startswith("Escarpment/"))
                or (derived and key.startswith("Fracture/")) or (organic and key.startswith("Catchment/"))
                or ((sod_only or landscape) and key.startswith("Litter/"))
                or (extension and key.startswith("Drift/")) or (mulch is not None and key.startswith("Swale/"))
                or (from_mulch and key.startswith("Mulch/"))):
            pins = {"Valley":"fca42b01","Escarpment":"dbc97998","Fracture":"f84e6cd4",
                    "Catchment":"c66c6421","Litter":"184a15f8","Drift":"210b761c","Swale":mulch}
            if from_mulch:
                pins["Mulch"] = Massif.MULCH
            pin = pins.get(key.split("/")[0],"e2e9315f")
            ref = pin + ":" + (REL/(key+".uasset")).as_posix()
            pointer = subprocess.check_output(["git", "show", ref], cwd=ROOT, text=True)
            if "oid sha256:"+sha256(data).hexdigest() not in pointer.splitlines():
                raise ValueError("Changed input " + key)
        # Reject pointers, unreviewed project dependencies and absolute local
        # import paths. Source filenames should be relative to the package.
        if not data.startswith(b"\xc1\x83\x2a\x9e"):
            raise ValueError("Not a native package " + key)
        for path in ("\\Users\\", "/Users/", str(Path.home()), ".codex", "VASurfaces.uproject"):
            if any(path.lower().encode(fmt) in data.lower() for fmt in ("utf-8", "utf-16-le")):
                raise ValueError("Local path in " + key)
        names = {p.decode() for p in re.findall(rb"/Game/[a-zA-Z0-9_/-]+", data)}
        expected = {name if name.startswith("/Game/") else GAME+name for name in [key, *deps]}
        if names != expected:
            raise ValueError(key + " unexpected/missing path " + repr(names ^ expected))
        if p.stem.startswith("M_"):
            kind = p.stem[2:]
            body = shaders[kind]
            shader = (Distance.derive(kind, body) if key.startswith("F4B/") else body).encode()
            if shader not in data.replace(b"\r", b""):
                raise ValueError("Shader differs in " + key)
            if kind=="Colluvium" and (Colluvium.VERTEX.encode() not in data.replace(b"\r",b"") or
                    b"MaterialExpressionVertexInterpolator" not in data):
                raise ValueError("Missing mixed sediment vertex calculation")
        if p.stem.startswith("T_") and (p.stem+".tga").encode() not in data:
            raise ValueError("Missing source tag " + key)
        inventory[key] = {"bytes": len(data), "sha256": sha256(data).hexdigest()}
    return inventory


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("project", nargs="?", type=Path, default=ROOT)
    parser.add_argument("--ridge", action="store_true", help="Check the isolated F3 project")
    parser.add_argument("--bedrock", action="store_true", help="Check the isolated F4 project")
    parser.add_argument("--distance", action="store_true", help="Check the isolated F4B project")
    parser.add_argument("--watershed", action="store_true", help="Check the isolated V8 project")
    parser.add_argument("--escarpment", action="store_true", help="Check the isolated cliff project")
    parser.add_argument("--spall", action="store_true", help="Check the isolated Cove mesh project")
    parser.add_argument("--scarp-faces", action="store_true", help="Check only the two additional scarps")
    parser.add_argument("--fracture", action="store_true", help="Check the isolated 12.8 m section")
    parser.add_argument("--humus", action="store_true", help="Check the isolated Cove soil pair")
    parser.add_argument("--facies", action="store_true", help="Check the isolated regional pair")
    parser.add_argument("--catchment", action="store_true", help="Check the isolated Wildwood pair")
    parser.add_argument("--litter", action="store_true", help="Check the isolated litter project")
    parser.add_argument("--seat", action="store_true", help="Check the isolated dry stone trial")
    parser.add_argument("--sod", action="store_true", help="Check the isolated Sod project")
    parser.add_argument("--drift", action="store_true", help="Check the isolated Drift project")
    parser.add_argument("--understory", action="store_true", help="Check the isolated woodland-gap material")
    parser.add_argument("--berm", action="store_true", help="Check the isolated dry strand material")
    parser.add_argument("--granofels", action="store_true", help="Check the three fine cliff maps")
    parser.add_argument("--swale", action="store_true", help="Check the separate distant turf treatment")
    parser.add_argument("--mulch",metavar="SWALE_REV",help="Verify the woodland parent and its exact Swale input")
    parser.add_argument("--massif", action="store_true", help="Verify the dry cliff study and its exact inputs")
    parser.add_argument("--lamina", action="store_true", help="Verify only the replacement section texture")
    parser.add_argument("--colluvium",action="store_true",help="Verify the isolated mixed sediment material")
    parser.add_argument("--ecotone",action="store_true",help="Verify only the isolated forest and meadow trial")
    parser.add_argument("--forest-floor",action="store_true",help="Verify the separate Verdant II floor trial")
    parser.add_argument("--headwall",choices=("Regolith","Foliation"))
    args = parser.parse_args()
    print(json.dumps(inspect(args.project, args.ridge, args.bedrock, args.distance,
                             args.watershed, args.escarpment, args.spall, args.fracture, args.humus,
                             args.facies, args.scarp_faces, args.catchment, args.litter, args.seat,
                             args.sod, args.drift, args.understory, args.berm, args.granofels, args.swale, args.mulch,
                             args.headwall, args.massif, args.colluvium, args.lamina, args.ecotone, args.forest_floor), indent=2))
