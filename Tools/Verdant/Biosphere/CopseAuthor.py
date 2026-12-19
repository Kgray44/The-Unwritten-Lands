"""Private additive UE authoring. Requires the single Core lease and signal."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Copse
import CopseAudit
import ValeAuthor


def selection(line):
    return ValeAuthor.request(line, Copse, "-copseshrubs", "-copseforms=")


if __name__ == "__main__":
    import unreal
    ValeAuthor.author(unreal, Copse, CopseAudit.profile, "BIOSPHERE_COPSE",
                      selection, CopseAudit.RECEIPT)
