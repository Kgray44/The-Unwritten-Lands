"""Private native negative focus/owner admission only. No positive binding/display claim."""
from pathlib import Path
import re
from CompassQualification import REQUIRED,TOKEN,png

def require(value,why):
    if not value:raise ValueError(why)

def inspect(log,profile,*,expected_revision,expected_resolution,exit_code):
    root=Path(profile).resolve();raw=Path(log).read_text(encoding='utf8',errors='replace')
    require(exit_code==0 and re.fullmatch('[a-f0-9]{40}',expected_revision) and root.name.startswith('WayfinderTest-Compass-') and 'LogExit: Exiting.' in raw,'Actual private native terminal missing')
    require(re.search(r'GENESIS_BUILD [^\n]*revision='+expected_revision[:8],raw) and not re.search(r'COMPASS_REVIEW FAIL|Fatal error|Ensure condition failed',raw),'Native evidence failed')
    steps=[int(x) for x in re.findall(r'COMPASS_REVIEW step=(\d+) ok=1',raw)]
    require(steps==list(range(31))+[100,101,115,116,117,118,119,120,121] and len(re.findall(re.escape(TOKEN)+r'[012](?=\s|$)',raw))==1,'Actual isolated denial route incomplete')
    begin=re.findall(r'COMPASS_BINDING_LEASE stage=begin slate_active=(\d) app_focused=(\d) manual_focused=(\d) descendant_focused=(\d)',raw)
    cancelled=re.findall(r'COMPASS_FOCUS_SAFETY binding_cancelled=1 no_draft=1 native_keymap_unchanged=1 slate_active=(\d) app_focused=(\d) positive_capture=NOT_RUN',raw)
    focus=re.findall(r'COMPASS_BINDING_ROUTE_FOCUS slate_active=(\d) app_focused=(\d) panel=1 manual_focused=(\d) descendant_focused=(\d) listening=0 keymap_restored=1',raw)
    require(len(begin)==len(cancelled)==len(focus)==1 and cancelled[0]==focus[0][:2] and '0' in cancelled[0],'Actual no lease and cancelled listening state missing')
    # Witness cancellation from exact production path; no synthetic focus function is used.
    cancels=re.findall(r'COMPASS_BINDING_LEASE stage=(?:interaction_cancel|tick_cancel) expired=(\d) slate_active=(\d) app_focused=(\d) ',raw)
    widget=re.findall(r'COMPASS_BINDING_LEASE stage=widget_focus_lost slate_active=(\d) app_focused=(\d) cause=\d+',raw)
    require(any(v[0]=='0' and '0' in v[1:] for v in cancels) or any('0' in v for v in widget),'Actual focus cancellation cause not witnessed')
    require(raw.count('COMPASS_FOCUS_SAFETY binding_return=1 native_keymap_unchanged=1')==1,'Actual binding return absent')
    draft=re.findall(r'COMPASS_WINDOWED stage=draft baseline=1280x720 target=(\d+)x(\d+) saved=(\d+)x(\d+) confirmed=(\d+)x(\d+)',raw)
    denied=re.findall(r'COMPASS_FOCUS_SAFETY windowed_denied=1 actual=1280x720 saved=(\d+)x(\d+) confirmed=(\d+)x(\d+) preview_active=0 owner_draft_reset=1 slate_active=(\d) app_focused=0',raw)
    require(len(draft)==len(denied)==1 and 960<=int(draft[0][0])<1280 and 540<=int(draft[0][1])<720 and draft[0][2:]==denied[0][:4],'Actual windowed draft/owner denial saved state mismatch')
    final='COMPASS_FOCUS_SAFETY PASS actual_offscreen_denial=1 native_keymap_unchanged=1 saved_confirmed_unchanged=1 positive_capture=NOT_RUN timeout=NOT_RUN keep=NOT_RUN physical_focus_loss=NOT_RUN hdr=NOT_RUN'
    require(raw.count(final)==1 and not any(x in raw for x in ('COMPASS_BINDING_CAPTURE_REVIEW PASS','COMPASS_WINDOWED PASS','COMPASS_WINDOWED stage=lease','COMPASS_WINDOWED stage=keep')),'Unexpected positive capture or output mutation')
    images={}
    for name in (*REQUIRED,'CompassBindingUnfocused','CompassDisplayUnfocused'):
        files=list(root.rglob(name+'.png'));require(len(files)==1 and files[0].resolve().is_relative_to(root),'Missing actual isolated capture '+name)
        images[name]=png(files[0]);require((images[name]['width'],images[name]['height'])==tuple(expected_resolution),'Actual capture resolution mismatch')
    require(images['CompassBindingUnfocused']['sha256']!=images['CompassDisplayUnfocused']['sha256'],'Identical denial captures')
    return {'status':'LOCAL_OFFSCREEN_FOCUS_SAFETY_DENIAL_PASS','scope':'Actual offscreen binding cancellation and refused windowed preview, saved/native owner unchanged','revision':expected_revision,'steps':steps,'images':images,'positive_binding_capture':'NOT_RUN','display_timeout_keep_restore':'NOT_RUN','physical_focus_loss':'NOT_RUN','hdr':'NOT_RUN','publication_authority':False}
