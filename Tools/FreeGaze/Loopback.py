"""Two editor -game processes under ONE primary UnrealLease. No rendered or package claim."""
import argparse
import json
import os
import re
import socket
import subprocess
import time
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MAP = "/Game/UnwrittenLands/Worlds/Maps/L_Windward"
VIEW = (r"GAZE_LOOP_VIEW stage=(\d+) first=([01]) fov=([\d.]+) radius=([\d.]+) "
        r"side=(-?[\d.]+) clothes=1 ready=1")


def verify(host, peer, run):
    """Reject a partial or mismatched session even when both editors exit zero."""
    worlds = []
    for role, text, fovs, first, shoulder in (
            ("host", host, [90, 90, 36, 36, 82, 90], "000110", 22),
            ("peer", peer, [90, 71, 71, 90, 44, 90], "011000", -22)):
        command, = re.findall(r"LogInit: Command Line: ([^\r\n]+)", text)
        flags = set(command.lower().split())
        required = {"-game", "-unattended", "-nullrhi", "-freegaze", "-gazeloopback",
                    "-waymarktest", "-multihome=127.0.0.1", "-gazerun="+run}
        if not required <= flags or ("-gazehost" in flags) != (role=="host"):
            raise ValueError("Mismatched launch "+role)
        if re.search(r"Fatal error|Ensure condition failed|: Error:|GAZE_LOOP (?:FAIL|DEFER)", text):
            raise ValueError("Incomplete run "+role)
        joined, = re.findall(r"GAZE_LOOP_JOIN digest=([a-f0-9]{8}) revision=(\d+) world=([A-Fa-f0-9-]+)", text)
        worlds.append(joined)
        views = re.findall(VIEW, text)
        if len(views)!=6 or text.count("GAZE_LOOP_VIEW ")!=6:
            raise ValueError("Incomplete views "+role)
        for i, (stage, v, angle, distance, side) in enumerate(views):
            near = fovs[i]!=90
            if (stage!=str(i) or v!=first[i] or abs(float(angle)-fovs[i])>.1 or
                    (not 0<float(distance)<100 if near else
                     not (150<float(distance)<600 and abs(float(side)-shoulder)<2.01))):
                raise ValueError(f"Inconsistent {role} view at {i}")
        mark = f"GAZE_LOOP PASS role={role} stage=5 detail=restored"
        if (text.count(mark)!=1 or text.count("Log file closed,")!=1 or not
                text.index("GAZE_LOOP_JOIN ") < text.index("GAZE_LOOP_VIEW ") <= text.rindex("GAZE_LOOP_VIEW ")
                < text.index(mark) < text.index("Log file closed,")):
            raise ValueError("Missing final restoration "+role)
    digest, revision, world = worlds[0]
    matched, = re.findall(r"GENESIS_JOIN matched revision=(\d+) digest=([a-f0-9]{8})", host)
    if (worlds[0]!=worlds[1] or not uuid.UUID(world).int or int(digest,16)==0 or
            matched!=(revision,digest) or "GENESIS_JOIN matched " in peer):
        raise ValueError("World or admission mismatch")
    return digest, revision


def authorized(record, pid, parent, now):
    return (record.get("outcome")=="running" and record.get("owner")=="freegaze"
            and record.get("child")==pid and record.get("pid")==parent
            and record.get("heartbeat",0)<=now<record.get("expires",0))


def admitted(signal):
    # UnrealLease writes the child PID atomically just after Popen returns.
    for _ in range(25):
        if signal.exists():
            return False
        receipt = json.loads(signal.with_suffix(".json").read_text(encoding="utf-8"))
        if authorized(receipt,os.getpid(),os.getppid(),time.time()):
            return True
        if receipt.get("outcome")!="starting":
            return False
        time.sleep(.1)
    return False


def pair_finished(folder, children):
    # Refresh both statuses even when the host has already finished.
    # Short-circuiting poll() left the peer status stale until timeout.
    codes=[child.poll() for child in children]
    if all(code is None for code in codes):
        return False
    if any(codes) or all(code==0 for code in codes):
        return True
    if not all((folder/(name+"-5")).is_file() for name in ("host","peer")):
        return True
    if codes[1]==0 and not (folder/"peer-closed").exists():
        (folder/"peer-closed").touch()
    return False


def shutdown(folder, children):
    try:
        (folder/"stop").touch()
    finally:
        # Do not release the shared lock until both of our own children have exited.
        # Surface a shutdown delay even if a tick never starts or a stop write fails.
        for child in children:
            while True:
                try:
                    child.wait(timeout=20)
                    break
                except subprocess.TimeoutExpired:
                    print(f"GAZE_LOOP shutdown delayed pid={child.pid}, retaining review lease",flush=True)


def run_pair(editor):
    # UnrealLease owns player detection, reserve renewals and release. Never launch
    # either participant outside its child tree. The children yield at their ticks.
    signal = Path(os.environ["UNWRITTEN_REVIEW_YIELD"])
    if signal.suffix!=".yield" or not signal.with_suffix(".json").is_file():
        raise RuntimeError("Needs a live primary review receipt")
    if not admitted(signal):
        return 75
    token = uuid.uuid4().hex
    folder = ROOT / "Local" / "Loopback" / token
    folder.mkdir(parents=True, exist_ok=False)
    print("Loopback session",token,flush=True)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    children = []

    def start(role, url, *args):
        user = folder/role
        user.mkdir()
        command = [str(editor), str(ROOT/"UnwrittenLands.uproject"), url, "-game", "-unattended",
                   "-nosplash", "-nullrhi", "-NoSound", "-NoLiveCoding", "-NoP4", "-NoCrashDialog",
                   "-NoSourceControl", "-NoAutoRecompile", "-NoSaveConfig", "-NoIniChanges",
                   "-ModelContextProtocolPort="+("18152" if role=="host" else "18153"),
                   "-multihome=127.0.0.1", "-SaveToUserDir", "-UserDir="+str(user), "-WaymarkTest", "-FreeGaze", "-GazeLoopback",
                   "-GazeRun="+token, "-ExecCmds=t.MaxFPS 30", "-ABSLOG="+str(folder/(role+".log")), *args]
        children.append(subprocess.Popen(command, cwd=ROOT, creationflags=(
            subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS)))

    deadline = time.monotonic()+165
    try:
        start("host", MAP+"?listen", "-port="+str(port), "-GazeHost")
        while time.monotonic()<deadline and not signal.exists():
            if len(children)==1:
                if children[0].poll() is not None:
                    break
                if (folder/"ready").is_file():
                    if not admitted(signal):
                        return 75
                    start("peer", "127.0.0.1:"+str(port))
            elif pair_finished(folder, children):
                break
            time.sleep(.25)
    finally:
        # Keep the lease through both graceful shutdowns, even on an exception.
        shutdown(folder, children)
    if signal.exists():
        return 75
    if len(children)!=2 or any(child.returncode for child in children):
        raise RuntimeError("Both -game sessions must exit normally")
    digest, revision = verify(*[(folder/(name+".log")).read_text(encoding="utf-8",errors="replace")
                                for name in ("host","peer")], token)
    print(f"GAZE_LOOPBACK PASS digest={digest} revision={revision} views=12 render=NullRHI")
    return 0


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("editor", type=Path)
    raise SystemExit(run_pair(cli.parse_args().editor))
