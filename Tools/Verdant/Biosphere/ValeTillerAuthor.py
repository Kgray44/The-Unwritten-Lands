"""One optional sedge. A native authoring window is required separately."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ValeAuthor
import ValeTiller

if __name__ == "__main__":
    import unreal
    ValeAuthor.author(unreal, ValeTiller, ValeTiller.profile, "BIOSPHERE_VALE_TILLER",
                      ValeTiller.selection, ValeTiller.RECEIPT)
