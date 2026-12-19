"""Optional three-form comparison. Separate from both Vale and Copse."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ValeAuthor
import ValeEdge

if __name__ == "__main__":
    import unreal
    ValeAuthor.author(unreal, ValeEdge, ValeEdge.profile, "BIOSPHERE_VALE_EDGE",
                      ValeEdge.selection, ValeEdge.RECEIPT)
