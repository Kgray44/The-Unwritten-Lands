"""Display-only shrub and moss. Never replace the stock mesh or edit a map."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ValeAuthor
import Lowbush

if __name__ == "__main__":
    import unreal
    ValeAuthor.author(unreal, Lowbush, Lowbush.profile, "BIOSPHERE_LOWBUSH",
                      Lowbush.selection, Lowbush.RECEIPT)
