"""Exercise the read-only walk audit without an editor or a player's album."""
from pathlib import Path
from unittest.mock import patch

from AuditFieldWalk import evidence

events = """
FIELD_WALK distance=173.2
FIELD_CHECK phase=2 first=False prints=0
Tracing Screenshot "ScreenShot00001" taken with size: 640 x 480
GENESIS_PHOTO position=X=0
FIELD_CAMERA Checking photograph
Tracing Screenshot "ScreenShot00002" taken with size: 640 x 480
FIELD_PRINT ok=1 size=640x480 throughVerificationMs=53.2
FIELD_CHECK phase=0 first=False prints=1
FIELD_WALK distance=220.8
FIELD_CHECK phase=2 first=True prints=1
GENESIS_PHOTO position=X=1
FIELD_CAMERA Checking photograph
Tracing Screenshot "ScreenShot00003" taken with size: 640 x 480
FIELD_PRINT ok=1 size=640x480 throughVerificationMs=48.3
FIELD_CHECK phase=0 first=True prints=2
FIELD_WALK distance=194.7
FIELD_WALK PASS
"""


def reject(source):
    try:
        evidence(source,Path.cwd())
    except ValueError:
        return
    raise AssertionError("Unexpected audit success")


if __name__=="__main__":
    with patch.object(Path,"stat") as stat, patch.object(Path,"is_symlink",return_value=False), \
         patch("AuditFieldWalk.png_size",return_value=(640,480)), \
         patch("AuditFieldWalk.digest",side_effect=lambda p:p.stem):
        stat.return_value.st_size = 512
        assert [p.stem for p,_,_ in evidence(events,Path.cwd())]==["ScreenShot00002","ScreenShot00003"]
        for old,new in (("PASS","FAIL"),("ok=1","ok=0"),("00003","00002"),("640 x","641 x"),
                        ("first=True","first=False"),("Checking photograph",""),
                        ("ScreenShot00002","../ScreenShot00002"),("GENESIS_PHOTO position=","")):
            reject(events.replace(old,new))
        with patch("AuditFieldWalk.digest",return_value="identical"):
            reject(events)
        stat.return_value.st_size = 32*1024**2+1
        reject(events)
    print("PASS simulated evidence matching and rejection cases")
