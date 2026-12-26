"""Private real Slate/native Compass local journey evidence admission.

The engine runs only through Core's existing guarded worker. This module
validates its logs and actual rendered files; it does not launch Unreal,
make a screenshot, fabricate missing cases or grant merge authority.
"""
from pathlib import Path
import hashlib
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


def inspect(log,actual_profile,*,expected_revision,expected_resolution,exit_code):
    """A scoped local route receipt; does not establish full Compass qualification."""
    if exit_code!=0:raise ValueError('Native process not successfully exited')
    if re.fullmatch(r'[a-f0-9]{40}',expected_revision) is None:raise ValueError('Exact source revision required')
    root=Path(actual_profile).resolve();log=Path(log).resolve()
    if not root.name.startswith('WayfinderTest-Compass-'):raise ValueError('Private Compass profile required')
    text=log.read_text(encoding='utf8',errors='replace')
    if not re.search(r'GENESIS_BUILD [^\n]*revision='+re.escape(expected_revision[:8]),text):raise ValueError('Build revision not attested')
    if re.search(r'COMPASS_REVIEW FAIL|Fatal error|Ensure condition failed',text):raise ValueError('Native Compass failed')
    steps=[int(n) for n in re.findall(r'COMPASS_REVIEW step=(\d+) ok=1',text)]
    if steps!=list(range(31)) or len(re.findall(re.escape(TOKEN)+r'[012](?=\s|$)',text))!=1:raise ValueError('Incomplete real local journey')
    if 'LogExit: Exiting.' not in text:raise ValueError('Clean native exit not recorded')
    comparison='NOT_RUN'
    if 'COMPASS_REVIEW comparison active observed=1' in text:comparison='NATIVE_LEASE_OBSERVED_PENDING_VISUAL_REVIEW'
    elif 'COMPASS_REVIEW comparison NOT_RUN' not in text:raise ValueError('Missing comparison disposition')
    names=list(REQUIRED)+(['CompassHeldCompare'] if comparison!='NOT_RUN' else [])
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
    return {'status':'LOCAL_ROUTE_PASS_PENDING_VISUAL_REVIEW','scope':'title/pause depth search pin draft apply/discard reopen only; exact native bloom owner restored','revision':expected_revision,'steps':len(steps),'comparison':comparison,'images':images,'remaining':['native binding capture','native safe display timeout','shared-world authority','real physics/isolated world owner','full profile selection','field performance routes','packaged qualification','owner visual review'],'publication_authority':False}
