"""Optional real native motion receipt. No image generation, simulation or claim of visual acceptance."""
from pathlib import Path
import math
import re
from CompassQualification import png

PHASES=("before","early","mid","settled")
NAMES={p:"CompassMotion"+p.title() for p in PHASES}
FIELDS=("request_ms","processed_ms","paper","fresh_paper","generation","paint_ms","elapsed_ms",
        "active","suppressed","width","left","right","opacity","ink","fresh_ink","ink_paint_ms","ink_progress")
BOOL=("paper","fresh_paper","active","suppressed","ink","fresh_ink")
NUMBER=r"([-+\d.eE]+)"
RECORD=r"COMPASS_MOTION_CAPTURE requested=(\w+) "+" ".join(k+"="+NUMBER for k in FIELDS)
MISSING=r"COMPASS_MOTION_MISSING requested=(\w+) reason=(\w+)"

def inspect(log,actual_profile,*,expected_revision,expected_resolution,exit_code):
    if exit_code!=0 or not re.fullmatch(r"[a-f0-9]{40}",expected_revision):
        raise ValueError("successful native exit and exact source required")
    root=Path(actual_profile).absolute()
    if root.resolve()!=root or not root.name.startswith("WayfinderTest-Compass-"):
        raise ValueError("fresh private Compass profile required")
    text=Path(log).read_text(encoding="utf8",errors="replace")
    if not re.search(r"GENESIS_BUILD [^\n]*revision="+r"(?:"+re.escape(expected_revision)+"|"+re.escape(expected_revision[:8])+r")(?=\s|$)",text):
        raise ValueError("build revision not attested")
    if "COMPASS_REVIEW_LOCAL PASS" not in text or "LogExit: Exiting." not in text:
        raise ValueError("settled baseline native route did not pass")
    if re.search(r"COMPASS_REVIEW FAIL|Fatal error|Ensure condition failed",text):
        raise ValueError("native route failed")
    if text.count("COMPASS_MOTION_DONE diagnostic_only=1")!=1:
        raise ValueError("optional motion route did not reach its terminal disposition")
    rows={};missing={}
    order=re.findall(r"COMPASS_MOTION_(?:CAPTURE|MISSING) requested=(\w+)",text)
    if order!=list(PHASES):raise ValueError("motion disposition sequence is incomplete or unordered")
    for match in re.finditer(RECORD,text):
        phase,*raw=match.groups()
        if phase not in PHASES or phase in rows:raise ValueError("unexpected/repeated native motion record")
        values=list(map(float,raw))
        if not all(map(math.isfinite,values)):raise ValueError("nonfinite motion witness")
        r=dict(zip(FIELDS,values))
        if any(r[k] not in (0,1) for k in BOOL):raise ValueError("invalid motion flag")
        if r["fresh_paper"]>r["paper"] or r["fresh_ink"]>r["ink"]:raise ValueError("fresh paint without paint")
        if phase=="before":
            if r["paper"] or r["ink"] or r["request_ms"]!=-1 or r["processed_ms"]!=-1:
                raise ValueError("before still was not before opening")
            r["observed"]="before_open"
        else:
            if r["request_ms"]<0 or r["processed_ms"]<r["request_ms"]:raise ValueError("invalid native capture time")
            if r["paper"]:
                if not (r["generation"]>=1 and 0<=r["paint_ms"]<=r["processed_ms"]+.1 and
                        0<=r["left"]<=r["right"]<=r["width"]+.1 and 0<=r["opacity"]<=.2501):
                    raise ValueError("impossible painted paper geometry")
            if r["ink"]:
                if not (0<=r["ink_progress"]<=1 and 0<=r["ink_paint_ms"]<=r["processed_ms"]+.1):
                    raise ValueError("impossible painted ink")
            if r["fresh_paper"] and r["paint_ms"]+.1<r["request_ms"]:raise ValueError("fresh paper predates capture")
            if r["fresh_ink"] and r["ink_paint_ms"]+.1<r["request_ms"]:raise ValueError("fresh ink predates capture")
            if r["active"]:
                if not r["paper"] or r["suppressed"] or not (0<=r["elapsed_ms"]<280.1):
                    raise ValueError("invalid active painted roll")
                # The recorded geometry is the actual production roll formula.
                t=min(1.,r["elapsed_ms"]/280.); eased=t*t*(3-2*t)
                if abs(r["left"]-.5*r["width"]*(1-eased))>.15 or abs(r["right"]-.5*r["width"]*(1+eased))>.15 or abs(r["opacity"]-.25*(1-eased))>.001:
                    raise ValueError("painted roll geometry differs from its recorded elapsed state")
            # An active/cached or missed frame is reported accurately, not
            # promoted to a fresh active witness on name alone.
            r["observed"]=("active_paint" if r["active"] and r["fresh_paper"] else
                           "cached_active" if r["active"] else
                           "settled_paint" if r["paper"] and not r["suppressed"] and r["elapsed_ms"]>=279.9 else
                           "suppressed_or_unobserved")
        matches=list((root/"Saved"/"Screenshots").rglob(NAMES[phase]+".png"))
        if len(matches)!=1 or matches[0].resolve()!=matches[0] or not matches[0].is_relative_to(root):
            raise ValueError("actual unique native motion screenshot missing")
        image=png(matches[0])
        if (image["width"],image["height"])!=tuple(expected_resolution):raise ValueError("capture dimensions mismatch")
        rows[phase]={**r,"image":image}
    for phase,reason in re.findall(MISSING,text):
        if phase not in PHASES or phase in rows or phase in missing:raise ValueError("repeated/contradictory phase disposition")
        missing[phase]=reason
    if set(rows)|set(missing)!=set(PHASES):raise ValueError("missing native phase disposition")
    live=[r for p,r in rows.items() if p in ("early","mid") and r["observed"]=="active_paint"]
    distinct=(len({r["image"]["sha256"] for r in rows.values()})==len(rows))
    full=("before" in rows and len(live)==2 and live[0]["elapsed_ms"]<live[1]["elapsed_ms"] and
          live[0]["generation"]==live[1]["generation"] and
          "settled" in rows and rows["settled"]["observed"]=="settled_paint" and
          rows["settled"]["generation"]==live[1]["generation"] and
          any(r["fresh_ink"] and 0<r["ink_progress"]<1 for r in live) and
          rows["settled"]["ink"] and rows["settled"]["ink_progress"]==1 and distinct)
    return {"status":"LOCAL_MOTION_PHASES_OBSERVED_PENDING_VISUAL_REVIEW" if full else "LOCAL_MOTION_CAPTURE_PARTIAL",
            "revision":expected_revision,"scope":"Real private Slate opening stills and actual paint timing only; not continuous frame pacing, animated video, owner visual approval or packaged qualification",
            "captures":rows,"not_run":missing,"publication_authority":False}
