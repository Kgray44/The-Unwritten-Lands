"""Solo and two-process guest drawing on generated falls, with cold delivery."""
from pathlib import Path
import argparse
import shutil
import subprocess
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("--sanitize", action="store_true")
args = parser.parse_args()
root = Path(__file__).resolve().parents[2]
src = root / "Source/UnwrittenLands"
compiler = shutil.which("g++") or shutil.which("clang++")
if not compiler:
    raise SystemExit("Install a C++20 compiler.")
with tempfile.TemporaryDirectory() as folder:
    exe = Path(folder) / "terminal"
    flags = ["-std=c++20", "-Wall", "-Wextra", "-Werror", "-DTUL_PORTABLE_HYDROLOGY=1"]
    if args.sanitize:
        flags.extend(["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"])
    import socket
    model=Path(folder)/"model.o"
    crew=Path(folder)/"crew"
    subprocess.run([compiler,*flags,"-I",src,"-c",src/"Aether/FirstLight.cpp","-o",model],check=True)
    for program,name in ((exe,"Walk"),(crew,"Crew")):
        subprocess.run([compiler,*flags,"-I",src,model,root/f"Tests/Aether/{name}.cpp","-o",program],check=True)
    journal=Path(folder)/"study"
    endpoint=str(Path(folder)/"study.sock")

    entry="millbank"
    def run(*commands):
        seq=["resume" if journal.exists() else entry,*commands,"save","quit",""]
        result=subprocess.run([exe,journal,"--shore"],text=True,input="\n".join(seq),
                              capture_output=True,check=True)
        assert "Saved" in result.stdout,result.stdout
        return result.stdout

    def pilot(cmd,expected="ok "):
        host.stdin.write(cmd+"\n")
        host.stdin.flush()
        response=host.stdout.readline()
        assert response.startswith(expected),(cmd,response)
        return response

    def invite():
        pilot("offer wing")
        msg=peer.recv(512).decode().split()
        assert msg[0]=="invite" and msg[2:]==["stars1","s2468"],msg
        return msg[1]

    def reply(token,choice,expect="refused",seq=1):
        peer.sendall(f"{token} {seq} {choice}".encode())
        response=peer.recv(512).decode()
        assert response.startswith(expect),response

    prep="inspect|sketch|recover|gather 101|assemble|fit wheel|fill header|advance 1|equip|pulse slow|advance 1|pulse even|advance 1|pulse quick|sketch even|advance 1|light|aim|cast|steer|bind|advance 20".split("|")
    steps=["north","east","east"]*3
    marks=(steps[:3]+["mark path"])*3
    study=["advance 1","sound pool","stars1 s2468","advance 1"]
    run(*prep,*marks,*study,"stow")
    before=journal.read_bytes()
    for trial in range(2):
        with subprocess.Popen([crew,endpoint,journal,"--shore"],text=True,
                stdin=subprocess.PIPE,stdout=subprocess.PIPE) as host:
            try:
                assert host.stdout.readline().startswith("ready")
                with socket.socket(socket.AF_UNIX,socket.SOCK_SEQPACKET) as peer:
                    peer.settimeout(5)
                    peer.connect(endpoint)
                    assert peer.recv(512)==b"connected"
                    token=invite()
                    if not trial:
                        reply(token,"release","ok released")
                        reply(token,"wing 125")
                        token=invite()
                        reply(token,"wing 125","ok wing offered")
                        reply(token,"release","ok released",2)
                        pilot("keep wing","refused")
                        token=invite()
                        pilot("dismiss")
                        reply(token,"wing 125")
                        old=invite()
                        reply(old,"wing 125","ok wing offered")
                        pilot("save")
                        assert journal.read_bytes()==before
                    else:
                        reply(old,"wing 125")
                        for bad in ("light pool","send twins","save","keep wing","wing 222","wing 246","wing 9999999999"):
                            reply(token,bad)
                        reply(token,"wing 125",seq=2)
                        pilot("keep wing","refused")
                        reply(token,"wing 125","ok wing offered")
                        reply(token,"wing 125")
                        pilot("review wing","ok wing 125")
                        pilot("keep wing")
                        pilot("keep wing","refused")
                        reply(token,"release",seq=2)
                        pilot("save")
                assert host.stdout.readline().startswith("disconnect")
                pilot("keep wing","refused")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert not host.returncode

    launch=run("book",*steps,"equip","light pool","map","send twins","stow","advance 2","map")
    assert "Guest wing 125" in launch and "2/8 s" in launch and "74 J" in launch,launch[-900:]
    assert "W twins" in launch and "8 s to lantern" in launch and "12 s to lantern" in launch
    frozen=journal.read_bytes()
    run("partner1 wing 135","sky1 send twins 251","natural","unbind","book")
    assert journal.read_bytes()==frozen
    end=run("advance 6","book")
    assert "delivered 56 J" in end and "24 J emitted" in end and "116 J (23.2 s)" in end,end[-700:]
    assert "111 J (22.2 s)" in run("advance 1")
    print("PASS two processes, invitation, decline, revoke, disconnect, stale grant, accepted drawing, cold 24 + 56 J")

    # Return after the lamp goes dark. A packet that would arrive
    # empty must stay at the bank, available for a single recall.
    short=run("advance 23",*steps,"equip","light pool","advance 14","send twins",
              "fold pool","fold pool","stow")
    assert "Check petals" in short and "No light to recover" in short and "146 J at #900" in short,short[-800:]
    again=run(*steps,"equip","light pool","advance 1","send twins","stow","advance 1","book")
    assert "due 52 J" in again and "66 J at #900" in again and "Guest wing 125" in again,again[-900:]
    arrived=run("advance 7","book")
    assert "binding 24 52 J" in arrived and "28 J emitted" in arrived,arrived[-900:]
    assert "binding 24 2 J" in run("advance 10")
    assert "binding 24 0 J" in run("advance 1")
    print("PASS retained drawing, empty arrival refused, 24 J recalled, dark binding relit for 52 J")

    entry="cascade"
    journal=Path(folder)/entry
    prep[prep.index("sketch even")]="sketch slow"
    other="north east north".split()+["mark path","east","east","mark path","north","east","east","mark path"]
    launch=run(*prep,*other,*study,"light pool","send swallow","stow","advance 1")
    assert "79 J" in launch and "solo" in launch,launch[-800:]
    end=run("advance 20","book")
    assert "delivered 68 J" in end and "12 J emitted" in end and "0 J held" in end,end[-800:]
    print("PASS solo cascade",end.split("delivered ")[-1][:12])
