"""Private real Slate/native Compass local journey evidence admission.

The engine runs only through Core's existing guarded worker. This module
validates its logs and actual rendered files; it does not launch Unreal,
make a screenshot, fabricate missing cases or grant merge authority.
"""
from pathlib import Path
import hashlib
import math
import re
import struct
from PIL import Image

REQUIRED=("CompassSimple","CompassAdvanced","CompassExpert","CompassSymptomSearch","CompassPending","CompassApplied","CompassPauseReturn")
TOKEN="COMPASS_REVIEW_LOCAL PASS scopes=title_pause_depth_search_pin_draft_apply_discard_reopen native_owner=bloom restored="


def png(path):
    with path.open('rb') as f:
        header=f.read(24)
        if len(header)!=24 or header[:8]!=b'\x89PNG\r\n\x1a\n' or header[12:16]!=b'IHDR':raise ValueError('Not actual PNG')
        w,h=struct.unpack('>II',header[16:24]);f.seek(0)
        if w<320 or h<240 or w>7680 or h>4320:raise ValueError('Unexpected viewport bounds')
        digest=hashlib.file_digest(f,'sha256').hexdigest()
    with Image.open(path) as im:
        if im.format!='PNG' or im.size!=(w,h):raise ValueError('Rendered image decode mismatch')
        im.verify()
    return {'width':w,'height':h,'sha256':digest,'bytes':path.stat().st_size}


def inspect(log,actual_profile,*,expected_revision,expected_resolution,exit_code,require_motor=False):
    """A scoped local route receipt; does not establish full Compass qualification."""
    if exit_code!=0:raise ValueError('Native process not successfully exited')
    if re.fullmatch(r'[a-f0-9]{40}',expected_revision) is None:raise ValueError('Exact source revision required')
    root=Path(actual_profile).resolve();log=Path(log).resolve()
    if not root.name.startswith('WayfinderTest-Compass-'):raise ValueError('Private Compass profile required')
    text=log.read_text(encoding='utf8',errors='replace')
    if not re.search(r'GENESIS_BUILD [^\n]*revision='+re.escape(expected_revision[:8]),text):raise ValueError('Build revision not attested')
    if re.search(r'COMPASS_REVIEW FAIL|Fatal error|Ensure condition failed',text):raise ValueError('Native Compass failed')
    steps=[int(n) for n in re.findall(r'COMPASS_REVIEW step=(\d+) ok=1',text)]
    if steps!=list(range(63 if require_motor else 31)) or len(re.findall(re.escape(TOKEN)+r'[012](?=\s|$)',text))!=1:raise ValueError('Incomplete real local journey')
    if 'LogExit: Exiting.' not in text:raise ValueError('Clean native exit not recorded')
    comparison='NOT_RUN'
    if 'COMPASS_REVIEW comparison active observed=1' in text:comparison='NATIVE_LEASE_OBSERVED_PENDING_VISUAL_REVIEW'
    elif 'COMPASS_REVIEW comparison NOT_RUN' not in text:raise ValueError('Missing comparison disposition')
    motor=motor_readings(text) if require_motor else None
    names=list(REQUIRED)+(['CompassHeldCompare'] if comparison!='NOT_RUN' else [])
    if require_motor:names.extend(MOTOR_IMAGES)
    images={}
    for name in names:
        matches=list(root.rglob(name+'.png'))
        if len(matches)!=1:raise ValueError('Actual unique rendered capture missing: '+name)
        p=matches[0].resolve()
        if not p.is_relative_to(root):raise ValueError('Capture outside private profile')
        receipt=png(p)
        if (receipt['width'],receipt['height'])!=tuple(expected_resolution):raise ValueError('Capture resolution mismatch: '+name)
        images[name]=receipt
    if len({v['sha256'] for n,v in images.items() if n!='CompassHeldCompare'})<5:raise ValueError('Repeated still does not demonstrate navigation')
    if require_motor and len({images[n]['sha256'] for n in MOTOR_IMAGES}) != len(MOTOR_IMAGES):raise ValueError('Repeated motor image')
    return {'motor':motor,'status':'LOCAL_ROUTE_PASS_PENDING_VISUAL_REVIEW','scope':'title/pause depth search pin draft apply/discard reopen only; exact native bloom owner restored','revision':expected_revision,'steps':len(steps),'comparison':comparison,'images':images,'remaining':['native binding capture','native safe display timeout','shared-world authority','real physics/isolated world owner','full profile selection','field performance routes','packaged qualification','owner visual review'],'publication_authority':False}

MOTOR_IMAGES=("CompassManuscriptFaces","CompassMotorFree","CompassMotorBrake","CompassMotorReversed","CompassMotorDiscarded")


def motor_readings(text):
    if text.count("COMPASS_MOTOR_REVIEW PASS actual_focus_steps_reset_discard_restore=1")!=1:
        raise ValueError("Actual motor route terminal witness missing")
    faces=re.findall(r"COMPASS_MOTOR_FONT text=(.*?) face=(\S+) width=([\d.]+) glyph_width=([\d.]+)",text)
    if [(a,b) for a,b,_,_ in faces]!=[("The Field Manual","IMFellEnglish.ttf"),("Index","Caveat.ttf")] or any(float(w)<=0 or float(g)<=0 for _,_,w,g in faces):
        raise ValueError("Rendered font face or measured glyph missing")
    n=r"([-+\d.eE]+)"
    pattern=(r"COMPASS_MOTOR_READING stage=(\S+) Tick (\d+) \| "+n+r" s \| Contact (open|closed)"
             r" / Crank "+n+r" rad/s \| motor "+n+r" rad/s / Motor "+n+r" V \| "+n+r" A \| "+n+r" N m"
             r" / Hand input "+n+r" J \| kinetic "+n+r" J \| heat "+n+r" J / Winding loss "+n+r" J \| brake work "+n+r" J"
             r" / Energy residual "+n+r" J")
    records={}
    for match in re.finditer(pattern,text):
        stage,tick,seconds,contact,*values=match.groups()
        if stage in records:raise ValueError("Repeated motor stage")
        numbers=list(map(float,[seconds,*values]))
        if not all(map(math.isfinite,numbers)):raise ValueError("Nonfinite motor observation")
        row=dict(zip(("seconds","crank","shaft","volts","amps","torque","input","kinetic","heat","winding","brake","residual"),numbers))
        row.update(tick=int(tick),contact=contact)
        if abs(row["seconds"]-row["tick"]/120.)>.001 or abs(row["residual"])>1e-6:
            raise ValueError("Motor tick or energy residual mismatch")
        records[stage]=row
    if list(records)!=["free_open","free_spin","free_loaded","reset","brake_loaded","reverse_loaded"]:
        raise ValueError("Incomplete actual UI motor readback")
    for stage in ("free_open","reset"):
        r=records[stage]
        if r["tick"]!=0 or r["contact"]!="open" or any(abs(r[v])>.001 for v in ("crank","shaft","volts","amps","torque","input","kinetic","heat","winding","brake")):
            raise ValueError("Motor reset did not restore private initial state")
    spin=records["free_spin"]
    if spin["tick"]!=360 or spin["contact"]!="open" or spin["crank"]<=0 or abs(spin["shaft"])>.001:
        raise ValueError("No open-contact production spin")
    free,brake,reverse=(records[s] for s in ("free_loaded","brake_loaded","reverse_loaded"))
    for row in (free,brake,reverse):
        if row["tick"]!=720 or row["contact"]!="closed" or row["input"]<=0 or row["heat"]<=0 or row["winding"]<=0 or row["shaft"]*row["torque"]<=0:
            raise ValueError("Invalid actual production loaded motor")
        if abs(row["volts"]-1.2*row["shaft"]-8*row["amps"])>.007:
            raise ValueError("Rendered motor electrical readback not reconciled")
    if not (free["shaft"]>0 and free["amps"]>0 and 0<brake["shaft"]<free["shaft"] and brake["brake"]>0 and reverse["shaft"]<0 and reverse["amps"]<0):
        raise ValueError("Free/brake/reversed behavior not distinguished")
    return {"font_faces":[{"text":a,"face":b,"widget_width":float(w),"glyph_width":float(g)} for a,b,w,g in faces],
            "stages":records,"scope":"Actual memory-only Ingenuity specimen via Slate, not shared world physics or owner visual approval"}