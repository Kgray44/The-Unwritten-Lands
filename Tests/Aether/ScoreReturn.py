"""Two real terminal journals, opt-in teaching and independent revisions (Linux)."""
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
    author=Path(folder)/"author"
    reader=Path(folder)/"reader"
    endpoint=str(Path(folder)/"lesson.sock")

    def play(journal,*commands):
        entry="resume" if journal.exists() else "millbank" if journal==author else "cascade"
        seq=[entry,*commands,"save","quit",""]
        out=subprocess.run([exe,journal,"--shore"],text=True,input="\n".join(seq),
                           capture_output=True,timeout=45,check=True).stdout
        assert "Saved" in out,out[-1000:]
        return out

    start="inspect|sketch|recover|gather 101|assemble|inscribe Wick 1 1|equip|light|aim|cast|steer|bind|advance 1|stow".split("|")
    score=["score Lanternfall","cue 0 lamp 5 4","cue 0 ring 12 4 1","cue 4 still 3","cue 7 lamp 3 5"]
    play(author,*start,"note Private mill inscription",*score)
    page=play(author,"engineering","seal score","share score")
    assert "score1 Lanternfall 0 lamp 5 4 0 ring 12 4 1 4 still 3 7 lamp 3 5" in page
    play(reader,*start)
    pristine=reader.read_bytes()
    signed=author.read_bytes()
    preview=play(author,"rehearse 2","rehearse 4","rehearse 12")
    for token in ("Rehearsal Lanternfall","2.96667 -0.966667","0 J left","still"):
        assert token in preview,preview[-700:]
    assert author.read_bytes()==signed
    def pilot(cmd,expected="ok "):
        host.stdin.write(cmd+"\n")
        host.stdin.flush()
        reply=host.stdout.readline()
        assert reply.startswith(expected),(cmd,reply)

    with subprocess.Popen([crew,endpoint,author,"--shore"],stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE,text=True) as host:
        try:
            assert host.stdout.readline().startswith("ready")
            with socket.socket(socket.AF_UNIX,socket.SOCK_SEQPACKET) as probe:
                probe.settimeout(5)
                probe.connect(endpoint)
                assert probe.recv(512)==b"connected"
                pilot("offer score")
                invite=probe.recv(512).decode().split()
                assert len(invite)==3 and invite[0]=="lesson" and invite[2]=="Lanternfall"
                for bad in ("2 copy","1 perform","1 save","1 end score","1 advance 1"):
                    probe.sendall((invite[1]+" "+bad).encode())
                    assert probe.recv(512).startswith(b"refused")
                pilot("dismiss")
                probe.sendall((invite[1]+" 1 copy").encode())
                assert probe.recv(512).startswith(b"refused")
            assert host.stdout.readline().startswith("disconnect")
            for answer in ("decline","copy"):
                with subprocess.Popen([exe,reader,"--shore"],text=True,stdin=subprocess.PIPE,
                                      stdout=subprocess.PIPE) as guest:
                    guest.stdin.write(f"resume\nvisit score {endpoint}\n")
                    guest.stdin.flush()
                    while True:
                        line=guest.stdout.readline()
                        assert line,line
                        if "Connected." in line:
                            break
                    pilot("offer score")
                    pilot("offer score","refused")
                    out,_=guest.communicate(f"{answer}\nscores\nsave\nquit\n",timeout=30)
                    assert guest.returncode==0 and "Saved" in out and "Private" not in out
                    assert ("Copied." in out)==(answer=="copy") and "599 J at #900" in out,out[-500:]
                    if answer=="decline":
                        assert reader.read_bytes()==pristine
                assert host.stdout.readline().startswith("disconnect")
            pilot("save")
            assert author.read_bytes()==signed
        finally:
            host.stdin.write("quit\n")
            host.stdin.flush()
    assert host.returncode==0
    second=play(author,"revise score 1","replace cue 2 0 ring 12 4 -1",
                "seal score","equip","perform","advance 2","sample","stow")
    assert "2.96667 0.966667" in second,second[-800:]
    first=play(reader,"perform","select score 1","simple","advanced","engineering",
               "equip","perform","advance 2","sample","stow")
    for part in ("Select a sealed","clockwise","front at +2 s 6 m","2.96667 -0.966667",
                 "494 J at #900","75 J reserved","Lanternfall (copy)"):
        assert part in first,(part,first[-900:])
    frozen=reader.read_bytes()
    play(reader,"natural","learn score1 Loop 0 loop 3","unbind","perform","scores")
    assert reader.read_bytes()==frozen
    end=play(reader,"advance 3","sample","end score","end score","scores")
    for part in ("still 2 s","529 J at #900","Recovered 35 J","Refused"):
        assert part in end,(part,end[-700:])
    assert "494 J at #900" in play(author,"advance 10","scores")
    print("PASS declined, dismissed, malformed and duplicate invitations. Private author notes excluded.")
    print("PASS two journals, opposite spin at 6 m, 105 J committed, 70 J delivered and 35 J returned.")
