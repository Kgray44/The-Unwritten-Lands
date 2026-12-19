"""Run before native card authoring. Requalify any changed game art or capture source."""
from hashlib import sha256
from pathlib import Path
import re

HERE = Path(__file__).resolve().parents[1]
PROJECT = HERE.parents[2]
MESHES = (
    "Portrait/SM_WrenFace", "Portrait/M_ChestnutFace", "Portrait/T_WandererPortrait",
    "SM_TrailPack", "M_TrailCanvas", "M_SaltWool", "Tailor/SK_RidgeTunic", "Tailor/M_HillCloth",
    "Tailor/SK_HillBoots", "Tailor/M_WeltLeather",
)


def fingerprint(project, source):
    digest = sha256()
    for asset in MESHES:
        path = project / "Content/UnwrittenLands/Characters" / (asset+".uasset")
        if not path.is_file() or path.resolve() != path or path.stat().st_size > 8*1024*1024:
            raise ValueError(f"Invalid card dependency {asset}")
        digest.update(sha256(path.read_bytes()).digest())
    for name in ("CreatorCardBake.cpp", "FeltHat.cpp", "PortraitForms.h", "Tests/IdentityPortrait.py"):
        digest.update(sha256(source(name).replace(b"\r\n", b"\n")).digest())
    return digest.hexdigest()[:16]


def check(project, source):
    key = fingerprint(project, source)
    revision = re.search(rb'Revision\[\]=TEXT\("A_([0-9a-f]+)"\)', source("CreatorCardRecipe.h"))
    if not revision or revision[1].decode()!=key:
        raise ValueError(f"Review changed inputs before pinning A_{key}")
    print("PASS reviewed original card inputs A_"+key)


if __name__=="__main__":
    check(PROJECT, lambda name: (HERE/name).read_bytes())
