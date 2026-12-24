"""Future one-shot native capture driver. Does not run until explicitly invoked
under the normal Core worker admission after 373/374/375 are fully exited.
"""
from pathlib import Path
import argparse,hashlib,json,os,subprocess,sys,time,traceback
import Prepare
ROOT=Prepare.BASE;EVIDENCE=ROOT/"Evidence"
CURRENT=Path(__file__).resolve().parent
REPO=CURRENT.parents[3]
HELPER=ROOT/"LanternCacheVisualiser"
def sha(p):return Prepare.digest(p)
def write(path,report):
    tmp=path.with_suffix(".tmp");tmp.write_text(json.dumps(report,indent=2),encoding="utf8");os.replace(tmp,path)
def main(commit):
    assert len(commit)==40 and subprocess.check_output(["git","rev-parse","HEAD"],cwd=REPO,text=True).strip()==commit
    for name in ("Prepare.py","Capture.py","Evaluate.py","Run.py","TestPlan.py"):
        p=CURRENT/name;rel=p.relative_to(REPO).as_posix()
        assert p.read_bytes().replace(b"\r\n",b"\n")==subprocess.check_output(["git","show",commit+":"+rel],cwd=REPO),rel
    for n in ("373-kestrel-neutral-native-queue.json","374-lantern-coverage-native-queue.json","375-compass-combined-native-queue.json"):
        assert json.loads((EVIDENCE/n).read_bytes())["status"]=="SEQUENCE_EXITED","Run only after prior sequence exits and review terminal receipts"
    os.chdir(HELPER);sys.path.insert(0,str(HELPER/"Tools"));os.environ["UNWRITTEN_D_BUILD"]="1"
    import Package as P
    from Performance.Governor.Handoff import wait_for_phase
    assert P.D_ONLY,"D-only storage required"
    stamp=time.time_ns();prefix=f"hornbeam-render-{stamp}"
    result=EVIDENCE/(prefix+".json");log=EVIDENCE/(prefix+".log")
    proc=EVIDENCE/(prefix+".process.log");signal=EVIDENCE/(prefix+".yield")
    proof={"source_commit":commit,"status":"BLOCKED","publication_authority":False}
    write(result,proof)
    try:
        with P.lock("worker"):
            assert not P.ACTIVE.exists() and not P.PENDING.exists() and not (ROOT/"lantern-private-installed.json").exists()
            assert not P.playing() and not (ROOT/"gaming-mode.gate").exists(),"Owner playing"
            P.preflight()
            proof["stage_plan"]=Prepare.run(True);write(result,proof)
            project=Prepare.STAGE/"HornbeamRenderedProof.uproject"
            stage_script=Prepare.STAGE/"Saved"/"Capture.py"
            assert sha(stage_script)==sha(CURRENT/"Capture.py")
            assert not P.playing(),"Owner playing; retain stage without native launch"
            profile=Prepare.STAGE/"Saved"/"NativeUser";profile.mkdir()
            args=[P.UE/"Engine/Binaries/Win64/UnrealEditor.exe",project,
                  f"-ExecutePythonScript={stage_script}","-unattended","-RenderOffscreen","-NoSound","-NoP4","-NoSplash",
                  "-NoLiveCoding","-NoAutoRecompile","-NoRestoreOpenAssets","-SaveToUserDir",f"-UserDir={profile}",f"-abslog={log}",
                  f"-ZenDataPath={P.D_ENV['UE-ZenDataPath']}",f"-LocalDataCachePath={P.D_ENV['UE-LocalDataCachePath']}"]
            env={**os.environ,"UNWRITTEN_HORNBEAM_RENDER":"1","UNWRITTEN_REVIEW_YIELD":str(signal)}
            started=time.monotonic()
            with proc.open("xb") as out:
                child=P.start_phase(args,out,env=env)
                def renew():
                    P.preflight()
                    if time.monotonic()-started>2400:raise TimeoutError("Native proof exceeded 40 minute process bound")
                try:code,overlap=wait_for_phase(child,lambda:P.playing(review_pid=child.pid),lambda:signal.touch(exist_ok=False),renew)
                except Exception:
                    signal.touch(exist_ok=True)
                    # Scope any forced stop strictly to this owned child, never
                    # the player or a process outside this admitted proof.
                    try:child.wait(timeout=20)
                    except subprocess.TimeoutExpired:
                        child.terminate();child.wait(timeout=10)
                    raise
            proof.update(exit=code,overlap=overlap,log=str(log),log_sha256=sha(log));write(result,proof)
            if overlap or code==75:proof["status"]="YIELDED";write(result,proof);return
            assert code==0,"Native renderer did not exit cleanly"
            native=Prepare.STAGE/"Saved"/"NativeWind"/"result.json"
            assert native.is_file()
            proof["native_receipt"]=str(native);proof["native_sha256"]=sha(native)
            report=json.loads(native.read_bytes())
            if report["status"]!="CAPTURED_REVIEW_REQUIRED":raise RuntimeError(report.get("reason",report["status"]))
            # Portable analysis may follow under quiet capacity; do not start
            # a second native phase or modify the original/canonical world.
            from Evaluate import evaluate
            proof["analysis"]=evaluate(native.parent,report);proof["status"]="CAPTURED_REVIEW_REQUIRED";write(result,proof)
    except Exception as exc:
        proof["error"]=str(exc);write(result,proof);traceback.print_exc();raise
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("--sha",required=True)
    main(p.parse_args().sha)
