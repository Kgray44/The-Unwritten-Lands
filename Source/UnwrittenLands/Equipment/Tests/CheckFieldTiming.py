"""Attach five unmodified CSV captures to two FieldTiming logs. Keep metadata private."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[4]/"Tools"))
from FrameAudit import audit
from FreeGaze.Compare import check_capture


def route(text,trial):
    expected = ["stowed","held","finder","restored"] if trial else ["baseline"]
    if text.count("FIELD_TIMING PASS")!=1 or "Log file closed" not in text or re.search(
            r"FIELD_TIMING (FAIL|DEFER)|FIELD_PRINT |FIELD_CAMERA Checking photograph|Tracing Screenshot|"
            r"Fatal error|Ensure condition failed|LogPython: Error:|GENESIS_REVIEW YIELD",text):
        raise ValueError("Contaminated or incomplete session")
    start = re.findall(r"FIELD_TIMING begin=(\w+) fov=([\d.]+) position=([^\r\n]+)",text)
    ends = re.findall(r"FIELD_TIMING end=(\w+)",text)
    if [r[0] for r in start]!=expected or ends!=expected:
        raise ValueError("Missing or out-of-order phases")
    captures = re.findall(r"Capture started\. CSV ID:\s*([0-9a-fA-F-]+)",text)
    stop = re.findall(r'CSVEvent "Cmd: CsvProfile STOP" \[Frame (\d+)\]',text)
    frames = re.findall(r"LogCsvProfiler: Display:\s+Frames : (\d+)",text)
    assert len(set(captures))==len(captures)==len(stop)==len(frames)==len(expected)
    assert all(int(k)+1==int(v) for k,v in zip(stop,frames))
    for phase,angle,position in start:
        assert abs(float(angle)-(39.598 if phase=="finder" else 90.))<.2
        window = text.split("FIELD_TIMING begin="+phase+" ",1)[1].split("FIELD_TIMING end="+phase,1)[0]
        assert window.count("Capture started. CSV ID:")==1 and not re.search(
            "Compiling shaders|ShaderCompileWorker|LogShaderCompilers: Display:.*remaining|GENESIS_PHOTO",window)
    assert len({r[2] for r in start})==1
    world = re.findall(r"GENESIS_ISLAND digest=(\w+)",text)
    assert world
    return (world[-1],start[0][2]),list(zip(expected,map(str.lower,captures),map(int,frames)))


def compare(logs,profiles):
    assert len({p.resolve() for p in profiles})==5
    ref,base = route(logs[0],False)
    new,states = route(logs[1],True)
    assert new==ref
    assert len({m[1] for m in base+states})==5
    context = None
    rows = {}
    for path,(label,uid,count) in zip(profiles,base+states):
        assert not path.is_symlink() and path.stat().st_size<=128*1024**2
        with path.open(encoding="utf-8-sig",errors="replace",newline="") as stream:
            _,_,meta,command = check_capture(stream,(uid,count))
            flags=set(re.findall(r"(?<!\S)-(\w+)",command))
            assert {"fieldtiming","freegaze","csvgpustats","waymarktest"}<=flags
            assert not flags.intersection({"benchmark","fieldfaces","fieldoptics","fieldevidence","fieldmeterstudy"})
            assert ("fieldcamera" in flags)==(label!="baseline")
            if context is None:
                context=meta
            assert context==meta
            stream.seek(0)
            result=audit(stream)
        assert 4.5<=result["elapsed_s"]<=6.5
        print(label,"frames",count,"above 33.3 ms",result["over_33_3_ms"])
        for group in ("times_ms","gauges"):
            for key,value in result[group].items():
                print(key, "unmeasured" if not value else (value["median"],value["p95"],value["p99"],value["maximum"]))
        rows[label]=result
    print("Matched CSV identities. Review power, background load, camera position and render settings independently.")
    print("Finder changes FOV and scene cost. These phases cannot isolate the cost of the HUD.")
    return rows


if __name__=="__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("logs",type=Path,nargs=2)
    p.add_argument("profiles",type=Path,nargs=5,help="baseline stowed held finder restored")
    args = p.parse_args()
    compare([file.read_text(encoding="utf-8-sig",errors="replace") for file in args.logs],args.profiles)
