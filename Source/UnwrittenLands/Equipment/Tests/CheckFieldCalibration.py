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


def control_blocks(text):
    assert "FIELD_WALK PASS" in text and "FIELD_EXPOSURE PASS" in text
    assert "FIELD_RESTORED exposure" in text
    assert not re.search(r"FIELD_WALK (FAIL|DEFER)|Fatal error|Assertion failed|Ensure condition failed|LogPython: Error",text)
    blocks=text.split("FIELD_EXPOSE ")[1:]
    assert [b.split()[0] for b in blocks]==["base","iso","faster","iris","slower","bias","auto_bias","automatic","quick"]
    assert text.count("FIELD_PRINT ok=1")==text.count("FIELD_LENS mm=")==8
    assert text.count("FIELD_MANUAL_LIGHT ")==text.count("FIELD_FINAL_LIGHT ")==6
    rows=[]
    poses=set()
    for block in blocks[:6]:
        shot=block.split("FIELD_PRINT ok=1")[0]
        assert "FIELD_PRINT ok=1" in block
        pattern=r"iris=([\d.]+) hz=(\d+) iso=(\d+) bias=([-\d.]+)"
        views=re.findall("FIELD_FINAL_LIGHT applied=1 "+pattern,shot)
        requests=re.findall("FIELD_MANUAL_LIGHT "+pattern,shot)
        assert len(views)==len(requests)==1,"missing or repeated manual exposure confirmation"
        final,cache=views[0],requests[0]
        assert all(abs(float(a)-float(b))<.0001 for a,b in zip(final,cache))
        pose,=re.findall(r"GENESIS_PHOTO position=(.+) fov=39\.60",shot)
        poses.add(pose)
        rows.append(final)
    assert len(poses)==1
    parameters(rows)
    assert text.count("FIELD_AUTO_LIGHT ")==2
    automatic=[]
    for block,bias in zip(blocks[6:8],("1.00","0.00")):
        shot=block.split("FIELD_PRINT ok=1")[0]
        assert "FIELD_PRINT ok=1" in block and "FIELD_LENS mm=50.0" in shot
        assert f"bias={bias} kelvin=0" in shot
        restored=re.findall(r"FIELD_AUTO_LIGHT restored=1 bias=([-\d.]+)",shot)
        assert len(restored)==1
        automatic.append(float(restored[0]))
    # Daylight may have its own bias. The player's one stop is additive.
    assert abs(automatic[0]-automatic[1]-1.)<.002
    assert "FIELD_PRINT" not in blocks[8] and "fov=90.00" in blocks[8]
    return blocks


def controls(text,folder):
    from CheckFieldJournal import verify_record,manual
    from CheckFieldReview import verify_preview
    blocks=control_blocks(text)
    files=[]
    levels=[]
    for index,block in enumerate(blocks):
        capture=block.split("FIELD_PRINT ok=1")[0]
        (leaf,w,h),=re.findall(r'Tracing Screenshot "(ScreenShot\d+)" taken with size: (\d+) x (\d+)',capture)
        path=folder/(leaf+".png")
        assert not path.is_symlink() and path.resolve().parent==folder.resolve()
        assert path.stat().st_size<=32*1024**2 and png_size(path)==(int(w),int(h))
        assert int(w)*int(h)<=9*1024**2
        if index!=8:
            row,=re.findall(r"FIELD_HIST pixels=(\d+) saturated=(\d+) peak=(\d+)",capture)
            assert stats(path)==tuple(map(int,row))
        if index<6:
            levels.append(float(measure(path)[0].mean()))
        files.append(path)
    assert len(set(files))==9 and len({png_size(p) for p in files})==1
    assert len({digest(p) for p in files[:6]})==6
    saved=folder.parent.parent
    verify_record(text,saved,None,files[:8])
    ident,=re.findall(r"FIELD_JOURNAL fixture=([0-9A-Fa-f]{32})",text)
    data=(saved/"Automation"/"FieldCamera"/(ident+".bin")).read_bytes()
    assert int.from_bytes(data[4:8],"little")==2 and manual.unpack(data[-36:-32])==(4,1600)
    verify_preview(text,folder,files[:8],files[5])
    print("PASS camera and final view agree, record round trip, review, automatic return and quick photo")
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
    parser.add_argument("--controls",action="store_true")
    args = parser.parse_args()
    measured = (controls if args.controls else plates)(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.folder)
    print("Mean linear Y",measured)
    compare(measured)
    print("PASS relative light response and reciprocity. No shutter motion or absolute scene calibration.")
