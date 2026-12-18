"""Audit the original photograph against the 096 review sequence. Private profile only."""
from pathlib import Path
import sys
import re
import numpy as np
from PIL import Image
from CheckFieldReview import tiles
from AuditFieldWalk import png_size

base=Path(sys.argv[1]).resolve(strict=True)
key=sys.argv[2]
assert re.fullmatch("[0-9]{3}-FCStock[A-Z]",key)
folder=(base/"Tests"/key/"Saved/Screenshots").resolve(strict=True)
assert folder.parent.parent.parent==base/"Tests" and folder.parent.parent.name==key
log=(base/"Evidence"/(key+".log")).read_text(encoding="utf-8-sig",errors="replace")
shots=sorted(folder.rglob("ScreenShot*.png"))
assert len(shots)==13
assert all(not s.is_symlink() and s.resolve().is_relative_to(folder) and
           s.stat().st_size<=16*1024**2 and png_size(s)==(1536,864) for s in shots)
assert log.count("FIELD_PRINT ok=1")==log.count("GENESIS_PHOTO position=")==1
assert "LogExit: Exiting." in log and not re.search("Fatal error|Ensure condition failed|Unhandled Exception",log)
source=shots[4]
assert [s.stem for s in shots]==[f"ScreenShot{i:05d}" for i in range(13)]
assert all(a.stat().st_mtime_ns<b.stat().st_mtime_ns for a,b in zip(shots,shots[1:]))
events=[]
def press(frame,key,span=4):
    events.extend([(frame,"Input.+key "+key),(frame+span,"Input.-key "+key)])
press(240,"V")
press(375,"C")
press(505,"RightMouseButton")
press(705,"F",120)
press(644,"MouseScrollUp",1)
press(675,"Tab")
press(750,"LeftMouseButton")
press(900,"PageUp")
press(1020,"MouseScrollUp",1)
press(1110,"MouseScrollDown",1)
press(1200,"PageUp")
press(1270,"RightMouseButton")
press(1410,"C")
press(1550,"W",110)
events.extend((t,"Shot") for t in (205,466,617,728,870,994,1080,1170,1240,1390,1530,1710))
events.append((1738,"defer "*16+"quit"))
observed=re.findall(r'CSVEvent "CsvExecCommand : (.+?)" \[Frame (\d+)\]',log)
assert [(int(t),command) for command,t in observed]==sorted(events)
assert not any(s in log.lower() for s in ("-benchmark","-usefixedtimestep","-fieldworker"))
assert re.search(r"GENESIS_PHOTO position=.* fov=36\.24\b",log)
assert log.index("Shot\" [Frame 728]")<log.index("GENESIS_PHOTO position=")<log.index("FIELD_PRINT ok=1")<log.index("Shot\" [Frame 870]")
loc=re.findall(r'FindFloor: .* at location X=([\d.-]+)',log.split('Shot" [Frame 1530]')[1])
assert len(loc)>10 and abs(float(loc[-1])-float(loc[0]))>150
print("Walk cm",loc[0],loc[-1])
ref=tiles(source,(0,0,1536,864))
for frame in (shots[6],shots[8]):
    err=np.abs(ref-tiles(frame,(215,111,1106,622))).mean()
    print("Whole frame tile error",err)
    assert err<.055
def pixels(i):
    with Image.open(shots[i]) as im:
        return np.asarray(im.convert("RGB"),dtype=np.int16)
centre=pixels(4)[288:576,512:1024]
assert centre.std(axis=(0,1)).max()>5
display=pixels(7)[134:710,256:1280]
delta=np.abs(display.reshape(288,2,512,2,3)-centre[:,None,:,None,:])
print("Centre mean and 99th percentile",delta.mean(),np.percentile(delta,99))
assert delta.max()==0
print("PASS original, full frame, 2x and back to full frame")
