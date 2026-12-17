"""Admit only reviewed, locally skeleton-bound garments. Never upload them."""
from pathlib import Path
from hashlib import sha256
import shutil


TAILOR = Path("Content/UnwrittenLands/Characters/Tailor")
BOUND = {
    "SK_HillBoots.uasset": "dcd96cfcd98ffb462492c7f5b2dd6c97344d6447f7fffe9401e209a7111ef531",
    "SK_RidgeTunic.uasset": "35aa4695b8f1a3d94191a43d045d935c9fa4083d54a8cfee07eaabdc2570a5f0",
}


def install(source, target):
    """Fail closed before writing over an edit, junction or unknown binding."""
    def check(root, filename, digest, optional=False):
        path = root / TAILOR / filename
        if path.resolve() != path or path.is_symlink():
            raise ValueError(f"Redirected garment path {path}")
        if optional and not path.exists():
            return path
        if not path.is_file() or path.stat().st_size > 8 * 1024**2 or sha256(path.read_bytes()).hexdigest() != digest:
            raise ValueError(f"Missing or changed local garment {path}")
        return path

    pairs = [(check(source, name, digest), check(target, name, digest, True))
             for name, digest in BOUND.items()]
    (target / TAILOR).mkdir(exist_ok=True, parents=True)
    for src, dest in pairs:
        if not dest.exists():
            with src.open("rb") as reader, dest.open("xb") as writer:
                shutil.copyfileobj(reader, writer)
        check(target, dest.name, BOUND[dest.name])
    return {(TAILOR / name).as_posix() for name in BOUND}
