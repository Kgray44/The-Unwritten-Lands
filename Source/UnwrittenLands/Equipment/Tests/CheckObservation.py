"""Audit clean shutter prints and the actual optics on the Five Faces route."""
import argparse
from pathlib import Path
import math
import re
import statistics
import sys

from AuditFieldWalk import digest, png_size
from CheckFieldHistogram import stats
from CheckFieldPrints import measure

sys.path.insert(0,str(Path(__file__).resolve().parents[4]/"Tools"))
import FieldLatency


def check(log, folder, before):
    text = log.read_text(encoding="utf-8-sig",errors="replace")
    assert text.count("FIELD_WALK PASS")==1 and "FIELD_WALK FAIL" not in text
    assert "FIELD_RESTORED observation" in text and "FIELD_WALK distance=" in text
    assert re.findall(r"FIELD_CLIMATE \d (.+)",text)==[
        "Golden Coast","Morning Stillness","Golden Coast","Passing Squall","Ocean Tempest","Moonlit Waters"]
    labels = "ridge-wide ridge-long recompose refocused golden sunset-minus sunset-plus morning morning-bank coast coast-bank squall squall-bank tempest moon moon-sky".split()
    if not before:
        labels.insert(2,"shore-detail")
        labels[1:1]=["inlet-wide","inlet-long"]
        labels.insert(labels.index("morning"),"sunset-return")
        assert "FIELD_RING held=" in text
        assert text.count("FIELD_INSTRUMENT SM_ObservationCamera held")==1
    blocks = re.split(r"FIELD_OBSERVATION ",text)[1:]
    assert [b.split()[0] for b in blocks]==labels
    data = {}
    seen = set()
    for key, b in zip(labels,blocks):
        one = b.split("FIELD_PRINT ok=1")[0]
        assert "FIELD_PRINT ok=1" in b and one.count("FIELD_CAMERA Checking photograph")==1
        (file,width,height), = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size: (\d+) x (\d+)',one)
        path=folder/(file+".png")
        assert path.resolve().parent==folder.resolve() and not path.is_symlink()
        assert path.stat().st_size<=32*1024**2 and png_size(path)==(int(width),int(height))
        assert "FIELD_DETAILS valid=1" in one
        hist,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",one)
        assert stats(path)==tuple(map(int,hist))
        seen.add(digest(path))
        (pose,fov),=re.findall(r"GENESIS_PHOTO position=(.+) fov=([\d.]+)",one)
        lens,=re.findall(r"FIELD_LENS mm=([\d.]+) horizontal=([\d.]+) focusCm=([\d.]+) f=([\d.]+) bias=([-\d.]+) kelvin=(\d+)",one)
        mm,angle,cm,fstop,bias,kelvin=map(float,lens)
        assert abs(angle-float(fov))<.06 and abs(math.degrees(2*math.atan(18/mm))-angle)<.06
        assert fstop==4 and kelvin==0 and abs(cm-float(b.split()[1][6:]))<.1
        y,_,grad=measure(path)
        data[key]=(file,pose,mm,cm,bias,float(y.mean()),float(grad))
    assert len(seen)==len(labels)
    for group in (["morning","coast","squall","tempest","moon"],["ridge-wide","ridge-long","recompose","refocused"],["golden","sunset-minus","sunset-plus"]):
        assert len({data[k][1] for k in group})==1
    assert [data[k][2] for k in ("ridge-wide","ridge-long","recompose","refocused")]==[24.,99.,99.,99.]
    if not before:
        assert data["inlet-wide"][1]==data["inlet-long"][1]
        assert [data[k][2] for k in ("inlet-wide","inlet-long")]==[24.,99.]
    assert [data[k][4] for k in ("sunset-minus","golden","sunset-plus")]==[-1.,0.,1.]
    low,zero,high=(data[k][5] for k in ("sunset-minus","golden","sunset-plus"))
    print("Exposure -1,0,+1",low,zero,high)
    if before and not low<zero<high:
        print("FAIL baseline exposure order in unsettled scene")
    else:
        assert low<zero<high
    if not before:
        from CheckFieldReview import verify_preview
        verify_preview(text,folder,[folder/(r[0]+".png") for r in data.values()],folder/(data["golden"][0]+".png"))
        again=data["sunset-return"]
        assert again[1]==data["golden"][1] and abs(again[4])<.01
        print("Return to neutral",again[5])
        assert low<again[5]<high and abs(again[5]-zero)<.12*zero
    r,far=data["recompose"],data["refocused"]
    if before:
        assert abs(r[3]-far[3])<1.
    else:
        assert abs(data["shore-detail"][3]-r[3])<1. and far[3]>2*r[3] and far[6]>1.25*r[6]
    times=FieldLatency.measure(text)
    assert len(times)==len(labels)
    for stage in ("engine","next_tick","verify","total"):
        v=[row[stage] for row in times]
        print(stage,"median",round(statistics.median(v),3),"peak",max(v))
    print("Baseline" if before else "PASS",len(data),"verified photographs. Focus cm",r[3],far[3],"gradient",r[6],far[6])
    return data


def compare(before,after):
    """Compare matching shutter labels only. This instrumented run is not an FPS test."""
    def rows(log):
        text=log.read_text(encoding="utf-8-sig",errors="replace")
        assert text.count("FIELD_WALK PASS")==1 and "FIELD_WALK FAIL" not in text
        keys=re.findall(r"FIELD_OBSERVATION (\S+) focus=",text)
        times=FieldLatency.measure(text)
        assert len(times)==len(set(keys))==len(keys)
        return dict(zip(keys,times))
    first,second=rows(before),rows(after)
    assert len(first)==16 and first.keys()<second.keys()
    for stage in ("engine","next_tick","verify","total"):
        prev=[row[stage] for row in first.values()]
        now=[second[key][stage] for key in first]
        print("Shared",len(prev),stage,"median ms",round(statistics.median(prev),3),"->",
              round(statistics.median(now),3),"peak ms",max(prev),"->",max(now))
    print("Queued within 1 ms of processing",sum(row["next_tick"]<=1 for row in second.values()),"of",len(second))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("--before",action="store_true")
    parser.add_argument("--restart",type=Path)
    parser.add_argument("--compare",type=Path)
    args=parser.parse_args()
    saved=Path(__file__).resolve().parents[4]/"Saved"
    folder=saved/"Screenshots/WindowsEditor"
    data=check(args.log,folder,args.before)
    if args.compare:
        compare(args.compare,args.log)
    if args.restart:
        from CheckFieldJournal import verify_record
        verify_record(args.log.read_text(encoding="utf-8-sig",errors="replace"),saved,
                      args.restart.read_text(encoding="utf-8-sig",errors="replace"),
                      [folder/(row[0]+".png") for row in data.values()])
