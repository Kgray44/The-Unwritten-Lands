"""One empty-slot authoring session. No changes to any existing asset."""
import sys
import traceback
from pathlib import Path
import unreal as u

args = u.SystemLibrary.get_command_line().split()
root = "/Game/UnwrittenLands/Characters/"
location = Path(__file__).resolve().parent
sys.path.insert(0, str(location))


def mount(label, action):
    try:
        if u.EditorAssetLibrary.does_asset_exist(root + label):
            u.log("EMBODY_PRESERVED "+label)
        else:
            action()
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("EMBODY_AUTHOR FAIL "+label)


try:
    assert all(v in args for v in ("-unattended", "-AuthorWanderer", "-AuthorSaltWool",
                                   "-AuthorTrailCloth", "-AuthorWandererBase", "-AuthorHillOutfit"))
    import EmbodimentLayers
    import EmbodimentCloak
    import EmbodimentPortrait
    import EmbodimentTailor
    mount("M_WandererBase", EmbodimentLayers.create)
    mount("M_SaltWool", EmbodimentCloak.author)
    mount("Portrait/SM_WandererHead", lambda: EmbodimentPortrait.author(u))
    EmbodimentTailor.author(u)
    for child in ("M_WandererBase", "M_SaltWool", "Portrait/SM_WandererHead",
                  "Tailor/SK_HillBoots", "Tailor/SK_HillTunic"):
        assert u.EditorAssetLibrary.does_asset_exist(root+child), child
    u.log("EMBODY_AUTHOR PASS")
except Exception:
    u.log_error(traceback.format_exc())
    u.log("EMBODY_AUTHOR FAIL")
finally:
    sys.path.remove(str(location))
    u.SystemLibrary.quit_editor()
