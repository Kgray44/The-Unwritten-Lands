"""Six-shot manual light response experiment. Never infer motion sampling."""
import argparse
import math
from pathlib import Path
import re

from AuditFieldWalk import png_size, digest
from CheckFieldPrints import measure
from CheckFieldHistogram import stats


def parameters(rows):
    expected = [(4.,4.,1600.,0.),(4.,4.,3200.,0.),(4.,8.,3200.,0.),
                (math.sqrt(32.),8.,3200.,0.),(math.sqrt(32.),4.,3200.,0.),(4.,4.,1600.,1.)]
    assert len(rows)==len(expected)
    for row,planned in zip(rows,expected):
        assert all(abs(float(value)-reference)<.0001 for value,reference in zip(row,planned)),(row,planned)


def plates(text,folder):
    assert "FIELD_WALK PASS" in text and "FIELD_CALIBRATION PASS" in text
    assert not re.search(r"FIELD_WALK (FAIL|DEFER)|Fatal error|Assertion failed|Ensure condition failed|Unhandled Exception",text)
    rows = re.findall(r"FIELD_PLATE iris=([\d.]+) inverseSeconds=([\d.]+) ISO=(\d+) bias=([-\d.]+)",text)
    shots = re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size: (\d+) x (\d+)',text)
    counted = re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",text)
    assert len(rows)==len(shots)==len(counted)==text.count("FIELD_PRINT ok=1")==6
    assert len({(w,h) for _,w,h in shots})==1
    parameters(rows)
    levels = []
    distinct = set()
    for params,shot,counts,target in zip(rows,shots,counted,(2.,1.,2.,3.,2.,1.)):
        iris,rate,iso,bias = map(float,params)
        ev = math.log2(iris**2*rate*100./iso)-bias
        assert abs(ev-target)<.0001
        name,w,h = shot
        path = folder/(name+".png")
        assert path.resolve().parent==folder.resolve() and not path.is_symlink()
        assert path.stat().st_size<=32*1024**2 and png_size(path)==(int(w),int(h))
        assert stats(path)==tuple(map(int,counts))
        distinct.add(digest(path))
        levels.append(float(measure(path)[0].mean()))
    assert len(distinct)==6
    return levels


def compare(levels):
    normal,iso,fast,dark,slow,plus = levels
    assert min(iso,plus)>1.1*max(normal,fast,slow)
    assert dark<.9*min(normal,fast,slow)
    # Live vegetation and local tone mapping preclude a raw one-stop ratio.
    assert max(normal,fast,slow)<1.1*min(normal,fast,slow)
    assert max(iso,plus)<1.1*min(iso,plus)


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    parser.add_argument("folder",type=Path)
    args = parser.parse_args()
    measured = plates(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)
    print("Mean linear Y",measured)
    compare(measured)
    print("PASS relative light response and reciprocity. No shutter motion or absolute scene calibration.")
