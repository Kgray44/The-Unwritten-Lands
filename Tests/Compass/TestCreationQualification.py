"""Synthetic parser fixtures only; these do not claim native visual/save evidence."""
import sys
import tempfile
from pathlib import Path
import zlib
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
import CompassCreationQualification as Q
sha="a"*40
with tempfile.TemporaryDirectory(prefix="compass-parser-",dir=Path(__file__).resolve().parent) as tmp:
    house=Path(tmp)/"WayfinderTest-Compass-Creation-Test"
    save=house/"Saved"/"SaveGames";save.mkdir(parents=True)
    frames=house/"Saved"/"Screenshots";frames.mkdir()
    records=[]
    for k,d in enumerate((b"synthetic initial save",b"synthetic new arrival")):
        file=f"Probe_{k}.sav";(save/file).write_bytes(d)
        records.append(f"{file} bytes={len(d)} crc={zlib.crc32(d):08x} world={'1' if k==0 else '2'}")
    for k,name in enumerate(Q.REQUIRED):Image.new("RGB",(320,240),(k*23,40,k*27)).save(frames/(name+".png"))
    log=house/"native.log"
    content="GENESIS_BUILD no=1 revision="+sha[:8]+"\n"+"\n".join(f"COMPASS_CREATION_REVIEW step={i} ok=1" for i in range(29))
    content+="\nCOMPASS_CREATION_REVIEW baseline="+records[0]+"\nCOMPASS_CREATION_REVIEW arrival="+records[1]+" seed=-42 radius=320 relief=50 digest=87654321 original_unchanged=1\nCOMPASS_CREATION_REVIEW_LOCAL PASS seed=-42 radius=320 relief=50 digest=87654321 original_unchanged=1 new_save_unchanged=1 reentry=1\nLogExit: Exiting.\n"
    log.write_text(content)
    def inspect():return Q.inspect(log,house,expected_revision=sha,expected_resolution=(320,240),exit_code=0)
    def reject():
        try:inspect()
        except ValueError:return
        raise AssertionError("Invalid evidence admitted")
    assert inspect()["status"]=="LOCAL_CREATION_PASS_PENDING_VISUAL_REVIEW"
    log.write_text(content.replace("step=5 ok=1","step=6 ok=1"));reject();log.write_text(content)
    log.write_text(content.replace("new_save_unchanged=1","new_save_unchanged=0"));reject();log.write_text(content)
    target=save/"Probe_0.sav";original=target.read_bytes();target.write_bytes(b"x"*len(original));reject();target.write_bytes(original)
    (save/"Probe_2.sav").write_bytes(b"x");reject();(save/"Probe_2.sav").unlink()
    (frames/(Q.REQUIRED[-1]+".png")).unlink();reject()
print("PASS synthetic evidence parser admission/rejection fixtures only")
