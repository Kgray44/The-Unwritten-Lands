"""Private additive UE authoring. Requires the single Core lease and signal."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import Bower
import ValeAuthor


def selection(line):
    return ValeAuthor.request(line, Bower, "-bowercopse", "-bowerforms=")


if __name__ == "__main__":
    import unreal
    ValeAuthor.author(unreal, Bower, Bower.profile, "BIOSPHERE_BOWER",
                      selection, Bower.RECEIPT)
