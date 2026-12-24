"""Actual isolated Compass binding/windowed-owner evidence (never launches)."""
from pathlib import Path
import re
from CompassQualification import REQUIRED,TOKEN,png

def inspect(log,profile,*,expected_revision,expected_resolution,exit_code):
    if exit_code!=0 or not re.fullmatch(r"[0-9a-f]{40}",expected_revision):
        raise ValueError("native process/identity not successful")
    root=Path(profile).resolve(); raw=Path(log).read_text(encoding="utf8",errors="replace")
    if not root.name.startswith("WayfinderTest-Compass-") or "LogExit: Exiting." not in raw:
        raise ValueError("private native terminal absent")
    if not re.search(r"GENESIS_BUILD [^\n]*revision="+expected_revision[:8],raw) or re.search(r"COMPASS_REVIEW FAIL|Fatal error|Ensure condition failed",raw):
        raise ValueError("native evidence failed")
    steps=[int(x) for x in re.findall(r"COMPASS_REVIEW step=(\d+) ok=1",raw)]
    if steps[:49]!=list(range(31))+list(range(100,118)) or raw.count("COMPASS_BINDING_CAPTURE_REVIEW PASS actual_slate_keyboard_mouse_conflict_stage_apply_restore_focus_loss=1")!=1 or len(re.findall(re.escape(TOKEN)+r"[012](?=\s|$)",raw))!=1:
        raise ValueError("actual binding route incomplete")
    names=(*REQUIRED,"CompassBindingConflict","CompassBindingMouse")
    images={}
    for name in names:
        files=list(root.rglob(name+".png"))
        if len(files)!=1 or not files[0].resolve().is_relative_to(root):
            raise ValueError("missing private capture "+name)
        images[name]=png(files[0])
        if (images[name]["width"],images[name]["height"])!=tuple(expected_resolution):raise ValueError("wrong capture size")
    if images["CompassBindingConflict"]["sha256"]==images["CompassBindingMouse"]["sha256"]:raise ValueError("duplicated binding evidence")
    full="COMPASS_WINDOWED PASS actual_timeout_keep_restore=1 physical_focus_loss=NOT_RUN hdr=NOT_RUN"
    refused="COMPASS_WINDOWED NOT_RUN foreground_or_monitor_lease_unavailable=1 actual_windowed_unchanged=1"
    early="COMPASS_WINDOWED NOT_RUN early_watchdog_revert=1 actual_windowed_unchanged=1"
    tail=steps[49:]
    if raw.count(full)==1 and raw.count("COMPASS_WINDOWED_WATCHDOG actual_expired=1 focused=1 applied=1 active=1 owner=1 surface=1 monitor=1")==1 and tail==list(range(118,130)) and all(raw.count(s)==1 for s in ("COMPASS_WINDOWED stage=draft","COMPASS_WINDOWED stage=lease","COMPASS_WINDOWED stage=timeout restored=1280x720 saved_unchanged=1 elapsed_deadline=1","COMPASS_WINDOWED stage=keep")):
        display="LOCAL_WINDOWED_TIMEOUT_KEEP_RESTORE_PASS"
    elif raw.count(refused)==1 and tail==list(range(118,122)):
        display="NOT_RUN_FOREGROUND_OR_MONITOR_UNAVAILABLE"
    elif raw.count(early)==1 and tail==list(range(118,123)):
        display="NOT_RUN_EARLY_WATCHDOG_REVERT"
    else:raise ValueError("actual windowed review missing or incomplete")
    return {"status":"LOCAL_BINDING_CAPTURE_PASS","display":display,"physical_focus_loss":"NOT_RUN","hdr":"NOT_RUN","revision":expected_revision,"steps":steps,"images":images,"publication_authority":False}
