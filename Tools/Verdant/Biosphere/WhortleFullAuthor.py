"""Only in the assigned private authoring window. No existing package writes."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ValeAuthor
import WhortleFull

if __name__ == "__main__":
    import unreal
    ValeAuthor.author(unreal, WhortleFull, WhortleFull.profile, "BIOSPHERE_WHORTLE_FULL",
                      WhortleFull.selection, WhortleFull.RECEIPT)
