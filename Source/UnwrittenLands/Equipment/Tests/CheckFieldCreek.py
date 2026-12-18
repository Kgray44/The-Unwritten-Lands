"""Check the three private SDR exposures from FieldWalk -FieldTimeStudy."""
import argparse
from pathlib import Path
import re

import numpy as np

from AuditFieldWalk import png_size, digest
from CheckFieldPrints import measure
from CheckFieldHistogram import stats


def audit(text, folder):
    if re.search(r"FIELD_WALK (FAIL|DEFER)|Fatal error|Assertion failed|Ensure condition failed|Unhandled Exception",text):
        raise ValueError("Unclean editor exit")
    assert text.count("FIELD_WALK PASS")==text.count("FIELD_CREEK PASS")==1
    cancelled, = re.findall(r"FIELD_TIME cancelled samples=(\d+)",text)
    assert int(cancelled)>=2
    row, = re.findall(r"FIELD_TIME duration=10 samples=(\d+) world=([\d.]+) gap=([\d.]+) "
                      r"readMeanMs=([\d.]+) readMaxMs=([\d.]+) buffer=(\d+) released=0 file=(ScreenShot\d+\.png)",text)
    count,elapsed,gap,mean,worst,memory,name = row
    assert 51<=int(count)<=241 and 10.<=float(elapsed)<=10.2 and 0.<float(gap)<=.2
    assert 0.<=float(mean)<=float(worst)<=100.
    keys = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size:',text)
    first,last = keys
    paths = [folder/p for p in (first+".png",name,last+".png")]
    traces = re.findall(r"FIELD_PRINT ok=(\d) size=(\d+)x(\d+) throughVerificationMs=([\d.]+)",text)
    hist = re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",text)
    assert len(traces)==len(hist)==text.count("FIELD_NOTE matched=1 staleRejected=1")==3
    assert text.index(first+'" taken')<text.index("FIELD_TIME duration=")<text.index(last+'" taken')
    for file,receipt,counts in zip(paths,traces,hist):
        assert not file.is_symlink() and file.resolve().parent==folder.resolve() and file.stat().st_size<=32*1024**2
        ok,w,h,latency = receipt
        assert ok=="1" and png_size(file)==(int(w),int(h)) and int(w)*int(h)<=1920*1080
        assert stats(file)==tuple(map(int,counts))
        assert int(memory)==int(w)*int(h)*16
    assert len({digest(path) for path in paths})==3
    print("PASS cancellation, timing, release, photo identities and output statistics",row)
    return [measure(path)[0] for path in paths]


def region(frames, box):
    x,y,w,h = box
    assert min(x,y)>=0 and min(w,h)>=16
    before,blend,after = [frame[y:y+h,x:x+w] for frame in frames]
    assert all(frame.shape==(h,w) for frame in (before,blend,after))
    def detail(frame):
        return np.mean(np.abs(np.diff(frame,axis=0)))+np.mean(np.abs(np.diff(frame,axis=1)))
    relative = detail(blend)/max(1.e-8,(detail(before)+detail(after))/2.)
    return np.mean(abs(after-before)),relative


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("folder",type=Path)
    for label in ("--water","--rock"):
        parser.add_argument(label,nargs=4,type=int,metavar=("X","Y","WIDTH","HEIGHT"))
    args = parser.parse_args()
    frames = audit(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)
    if args.water or args.rock:
        assert args.water and args.rock
        stream = region(frames,args.water)
        stone = region(frames,args.rock)
        print("mean absolute change between ordinary views, relative gradient in blend")
        print("stream",args.water,stream)
        print("rock",args.rock,stone)
        assert stream[0]>stone[0] and stream[1]<stone[1] and .85<stone[1]<1.15
        print("PASS local scene comparison only. Review framing and motion separately.")
