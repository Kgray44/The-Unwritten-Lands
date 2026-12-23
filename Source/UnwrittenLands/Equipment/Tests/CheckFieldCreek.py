"""Check the three private SDR exposures from FieldWalk -FieldTimeStudy."""
import argparse
from pathlib import Path
import re

import numpy as np

from AuditFieldWalk import png_size, digest
from CheckFieldPrints import measure
from CheckFieldHistogram import stats


def stability(text, cancellations):
    changed = text.count("FIELD_TIME view changed")
    deferred = int("-FieldReadback" in text)
    proof = int("-FieldSteady" in text)
    assert changed==deferred+proof
    if proof or "FIELD_STEADY" in text:
        bound, = re.findall(r"FIELD_STEADY maxBoundPx=([\d.]+)",text)
        assert text.count("FIELD_STEADY")==1 and 0.<=float(bound)<=.25
        assert text.count("FIELD_DEVELOP")==1
        assert text.index("Tracing Screenshot")<text.index("FIELD_STEADY")<text.index("FIELD_TIME duration=")
        assert text.index("FIELD_TIME duration=")<text.index("FIELD_DEVELOP worker=1 ok=1")<text.rindex("Tracing Screenshot")
    if proof:
        event, = re.finditer(r"FIELD_TIME view changed fixed=1 lens=1 mm=200\.000 boundPx=([\d.]+) "
                             r"turnDeg=([\d.]+) turnPx=([\d.]+) shiftCm=([\d.]+) fovDelta=([\d.]+)",text)
        bound,turn,rotation,shift,zoom = map(float,event.groups())
        assert .25<rotation<=bound<4. and .0038<=turn<=.0042 and shift<=.005 and zoom<=.00001
        assert len(cancellations)==2+deferred and text.count("FIELD_CREEK turn 0.004")==1
        assert int(cancellations[-1][1])>=2
        assert cancellations[-2].start()<text.index("FIELD_CREEK turn 0.004")<event.start()<cancellations[-1].start()
        assert cancellations[-1].start()<text.index("FIELD_CREEK telephoto cancelled")<text.index("Tracing Screenshot")
        return cancellations[:-1]
    return cancellations


def transfers(text, count, pixels):
    cancellations = list(re.finditer(r"FIELD_TIME cancelled samples=(\d+)",text))
    cancellations = stability(text,cancellations)
    assert "FIELD_TIME cancelled during processing" not in text
    if "-FieldReadback" not in text:
        assert "FIELD_TRANSFER" not in text and "FIELD_REFERENCE" not in text
        assert len(cancellations)==1 and int(cancellations[0][1])>=2
        return
    assert "-FieldReference" in text and len(cancellations)==2
    back,moved = cancellations
    assert min(int(back[1]),int(moved[1]))>=2
    assert text.count("FIELD_REFERENCE")==text.count("FIELD_TRANSFER")==1
    reference, = re.finditer(r"FIELD_REFERENCE pixels=(\d+) different=(\d+)",text)
    assert int(reference[1])==pixels and int(reference[2])==0
    timing, = re.finditer(r"FIELD_TRANSFER sent=(\d+) received=(\d+) checks=(\d+) staged=(\d+) "
                          r"issueMs=([\d.]+) mapMaxMs=([\d.]+) sampleMaxMs=([\d.]+) deliveryMaxMs=([\d.]+)",text)
    assert reference.start()<back.start()<text.index("FIELD_TIME view changed")<moved.start()
    assert moved.start()<text.index("FIELD_CREEK motion cancelled")<text.index("Tracing Screenshot")<timing.start()
    assert text.count("FIELD_DEVELOP")==1
    assert timing.start()<text.index("FIELD_TIME duration=")<text.index("FIELD_DEVELOP worker=1 ok=1")<text.rindex("Tracing Screenshot")
    assert text.rindex("Tracing Screenshot")<text.index("FIELD_RESTORED creek")<text.index("FIELD_WALK distance=")
    sent,received,checks,staged = map(int,timing.groups()[:4])
    assert sent==received==count and checks>=count and staged==pixels*4
    issue,mapping,sample,delivery = map(float,timing.groups()[4:])
    assert 0.<=issue<=count*(sample+.001) and 0.<=sample<=100. and 0.<=mapping<=100. and 0.<delivery<=16000.
    return issue/count,mapping,sample,delivery


def cadence(text):
    if "FIELD_CADENCE" not in text and "-FieldReadback" not in text:
        return
    result, = re.findall(r"FIELD_CADENCE ticks=(\d+) p50=([\d.]+) p95=([\d.]+) p99=([\d.]+) "
                         r"worst=([\d.]+) over33=(\d+)",text)
    n,median,p95,p99,worst,slow = map(float,result)
    assert 0.<n<8191 and 0.<median<=p95<=p99<=worst and 0.<=slow<=n
    assert (worst<=33.334 or slow>0) and (worst>=33.333 or slow==0)
    return int(n),median,p95,p99,worst,slow/n


def audit(text, folder):
    if re.search(r"FIELD_WALK (FAIL|DEFER)|Fatal error|Assertion failed|Ensure condition failed|Unhandled Exception",text):
        raise ValueError("Unclean editor exit")
    assert text.count("FIELD_WALK PASS")==text.count("FIELD_CREEK PASS")==1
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
    assert len({digest(path) for path in paths})==3 and len({r[1:3] for r in traces})==1
    intervals = cadence(text)
    if intervals:
        print("PIE Slate ticks, p50, p95, p99, max ms and fraction over 1/30 s",intervals)
    transfer = transfers(text,int(count),int(memory)//16)
    if transfer:
        print("PASS exact reference, movement cancellation, transfer counts and staging estimate")
        print("ms for mean issue, max map, max game sampling and max delivery", transfer)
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
