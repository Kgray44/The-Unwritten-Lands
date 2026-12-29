"""Generated Coast walking journals and one-shot Linux lookout votes."""
import argparse
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("--sanitize", action="store_true")
args = parser.parse_args()
root = Path(__file__).resolve().parents[2]
src = root/"Source/UnwrittenLands"
tests = root/"Tests/Aether"
compiler = shutil.which("g++") or shutil.which("clang++")
if not compiler:
    raise SystemExit("Install a C++20 compiler.")
with tempfile.TemporaryDirectory() as folder:
    directory = Path(folder)
    exe = directory/"walk"
    journal = directory/"walker"
    endpoint = str(directory/"lookout.sock")
    flags = ["-std=c++20","-Wall","-Wextra","-Werror","-DTUL_PORTABLE_HYDROLOGY=1"]
    if args.sanitize:
        flags += ["-fsanitize=address,undefined","-fno-sanitize-recover=all","-no-pie"]
    subprocess.run([compiler,*flags,"-I",src,src/"Aether/FirstLight.cpp",tests/"Walk.cpp","-o",exe],check=True)
    command = [exe,journal,"--shore"]
    start = (tests/"Wayfold.txt").read_text().splitlines()

    def play(*steps):
        lines = ["resume"] if journal.exists() else []
        result = subprocess.run(command,text=True,input="\n".join([*lines,*steps,"save","quit",""]),
                                capture_output=True,check=True,timeout=45)
        assert "Saved" in result.stdout,result.stdout[-500:]
        return result.stdout

    uphill = play(*(x.replace("west","east") for x in start),"weave arch","stow")
    assert "Short of charge" in uphill and "585 J at #900" in uphill,uphill[-800:]
    journal.unlink()
    before = play(*start,"weave arch","advance 5","stow")
    assert "30 s to open, 520 J held" in before and "60 J at #900" in before,before[-700:]
    partial = journal.read_bytes()
    assert partial.startswith(b"FEET1 -600 0 83 ")
    journal.write_bytes(partial.replace(b"-600",b"-200",1))
    invalid = journal.read_bytes()
    assert subprocess.run(command,text=True,input="resume\n",capture_output=True).returncode!=0
    assert journal.read_bytes()==invalid
    journal.write_bytes(partial)
    cancelled = play("fold arch","fold arch")
    assert "580 J at #900" in cancelled and "520 J returned" in cancelled
    journal.write_bytes(partial)
    ready = play("map","equip","advance 29","step through","advance 1","stow")
    assert "Wait for the arch" in ready and "-6 m east" in ready and "490 J held" in ready,ready[-800:]
    original = journal.read_bytes()

    def vote(mode):
        with subprocess.Popen(command,text=True,stdin=subprocess.PIPE,stdout=subprocess.PIPE) as traveller:
            traveller.stdin.write(f"resume\nequip\npaired step {endpoint}\n")
            traveller.stdin.flush()
            def until(marker):
                while True:
                    line = traveller.stdout.readline()
                    assert line,marker
                    if marker in line:
                        return
            until("Lookout invited.")
            if mode in ("disconnect","forged"):
                with socket.socket(socket.AF_UNIX,socket.SOCK_SEQPACKET) as peer:
                    peer.settimeout(10)
                    peer.connect(endpoint)
                    terms = peer.recv(256).decode().split()
                    assert len(terms)==5 and terms[0]=="watch" and terms[2:]==["-44","26","464"]
                    if mode=="forged":
                        peer.sendall((terms[1]+" step through").encode())
                        assert peer.recv(256)==b""
            else:
                with subprocess.Popen([sys.executable,tests/"Lookout.py",endpoint],text=True,
                                      stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE) as watcher:
                    if mode!="decline":
                        watcher.stdin.write("accept\n")
                        watcher.stdin.flush()
                        until("Lookout ready.")
                        traveller.stdin.write("cancel\n" if mode=="cancel" else "confirm\n")
                        traveller.stdin.flush()
                    response,err=watcher.communicate(mode+"\n",timeout=45)
                    assert ("Vote sent" in response)==(mode=="clear"),(response,err)
            out,_=traveller.communicate("stow\nsave\nquit\n",timeout=45)
            assert traveller.returncode==0 and "Saved" in out and not Path(endpoint).exists(),out[-600:]
            if mode!="clear":
                assert "cancelled" in out and "490 J held" in out and "1 passages" not in out,out[-550:]
                journal.write_bytes(original)  # replay the same pre-vote footing

    for choice in ("disconnect","forged","decline","cancel","revoke","clear"):
        vote(choice)
    arrived = journal.read_bytes()
    assert arrived.startswith(b"FEET1 -200 0 39 ")
    settle = play("fold arch","fold arch")
    assert "524 J at #900" in settle and "464 J returned" in settle
    journal.write_bytes(arrived)
    back = play("map","equip","step through","step through","stow")
    assert "-2 m east" in back and "525 J spent" in back and "60 J at #900" in back,back[-650:]
    last = play("map","book")
    assert "-6 m east" in last and "2 passages" in last and "heat 525 J" in last
    print("PASS 44 cm descent, two terminal processes, five refusals and one vote, 26 + 464 + 35 J")
