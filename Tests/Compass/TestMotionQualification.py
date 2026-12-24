"""Synthetic parser fixtures only. No Unreal or real screenshot claim."""
import tempfile
import sys
from pathlib import Path
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
import CompassMotionQualification as Q

SHA="b"*40
BASE="GENESIS_BUILD no=1 revision="+SHA+"\nCOMPASS_REVIEW_LOCAL PASS scopes=title_pause_depth_search_pin_draft_apply_discard_reopen native_owner=bloom restored=1\n"
END="COMPASS_MOTION_DONE diagnostic_only=1\nLogExit: Exiting.\n"

def rec(phase,req=-1,post=-1,paint=-1,elapsed=-1,active=0,fresh=0,ink=-1):
    paper=int(phase!="before")
    width=1000*paper
    if active:
        t=elapsed/280.;p=t*t*(3-2*t)
        left=width*(1-p)*.5;right=width*(1+p)*.5;opacity=.25*(1-p)
    else:left=0;right=width;opacity=0
    values=(req,post,paper,fresh,paper,paint,elapsed,active,0,width,left,right,opacity,paper,fresh,paint,ink)
    return "COMPASS_MOTION_CAPTURE requested="+phase+" "+" ".join(f"{k}={v:.4f}" for k,v in zip(Q.FIELDS,values))+"\n"

with tempfile.TemporaryDirectory(dir=Path(__file__).resolve().parent,prefix="synthetic-motion-") as temp:
    profile=Path(temp)/"WayfinderTest-Compass-MotionFixture"
    frames=profile/"Saved"/"Screenshots";frames.mkdir(parents=True)
    for i,n in enumerate(Q.NAMES.values()):Image.new("RGB",(320,240),(i*33,40,200)).save(frames/(n+".png"))
    log=profile/"probe.log"
    before=rec("before")
    early=rec("early",8,60,25,18,1,1,.19)
    mid=rec("mid",100,170,120,109,1,1,.65)
    settled=rec("settled",390,470,400,290,0,1,1)
    full=BASE+before+early+mid+settled+END
    def inspect(text):
        log.write_text(text)
        return Q.inspect(log,profile,expected_revision=SHA,expected_resolution=(320,240),exit_code=0)
    def reject(text):
        try:inspect(text)
        except ValueError:return
        raise AssertionError("invalid fixture admitted")
    assert inspect(full)["status"]=="LOCAL_MOTION_PHASES_OBSERVED_PENDING_VISUAL_REVIEW"
    missing="COMPASS_MOTION_MISSING requested=mid reason=real_window_missed\n"
    assert inspect(BASE+before+early+missing+settled+END)["status"]=="LOCAL_MOTION_CAPTURE_PARTIAL"
    cached=early.replace("fresh_paper=1.0000","fresh_paper=0.0000")
    assert inspect(full.replace(early,cached))["captures"]["early"]["observed"]=="cached_active"
    assert inspect(full.replace(early,cached))["status"]=="LOCAL_MOTION_CAPTURE_PARTIAL"
    reject(full.replace(early,early.replace("elapsed_ms=18.0000","elapsed_ms=179.0000")))
    reject(BASE+before+mid+early+settled+END)
    reject(full.replace("fresh_paper=1.0000","fresh_paper=3.0000",1))
    reject(full.replace("COMPASS_REVIEW_LOCAL PASS","COMPASS_REVIEW_LOCAL FAIL"))
    duplicate=frames/(Q.NAMES["mid"]+".png")
    duplicate.write_bytes((frames/(Q.NAMES["early"]+".png")).read_bytes())
    assert inspect(full)["status"]=="LOCAL_MOTION_CAPTURE_PARTIAL"
    duplicate.unlink();reject(full)
print("PASS synthetic motion receipt full/partial/cached/reordered/geometry/duplicate/missing-frame fixtures; native execution NOT RUN")
