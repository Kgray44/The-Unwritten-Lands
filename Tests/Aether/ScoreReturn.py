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
    def teach(name):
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
                    assert len(invite)==3 and invite[0]=="lesson" and invite[2]==name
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
    teach("Lanternfall")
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

    # A copied hydraulic score has no right to the teacher's workshop.
    author=Path(folder)/"lower"
    reader=Path(folder)/"upper"
    design=(root/"Tests/Aether/Rainwright.txt").read_text().splitlines()[1:]
    page=play(author,*design,"note Private wheel setting","stow")
    assert "score2 Rainwright" in page and "bell 1 s" in page
    play(reader,*start)
    pristine=reader.read_bytes()
    signed=author.read_bytes()
    teach("Rainwright")
    bare=play(reader,"select score 1","equip","perform","stow","scores")
    assert "Fit the wheel" in bare and "599 J at #900" in bare,bare[-1000:]
    local=play(reader,"fit wheel","fill header","advance 1","equip","pulse slow","advance 1",
               "pulse even","advance 1","pulse quick","sketch slow","advance 1","stow")
    assert "593 J at #900" in local,local[-700:]
    for journal,ml,pump,bell in ((reader,1073,48,4),(author,13501,4,1)):
        before=journal.read_bytes()
        preview=play(journal,"rehearse 9")
        assert journal.read_bytes()==before and f"Header {ml-800} mL" in preview,preview[-850:]
        mid=play(journal,"equip","perform","advance 4","stow")
        assert "31 J reserved" in mid and "548 J at #900" in mid and "basin 400 mL" in mid,mid[-700:]
        frozen=journal.read_bytes()
        play(journal,"natural","return spray","unbind","perform","learn score2 Bad 0 fan 99")
        assert frozen==journal.read_bytes()
        ring=play(journal,"advance 5","scores")
        assert "19 J reserved" in ring and "basin 800 mL" in ring and f"bell {bell} s   ·   struck {bell} J" in ring,ring[-1000:]
        end=play(journal,"advance 1","advance 3","scores")
        assert f"Header {ml-900} mL" in end and "roots 100 mL" in end and "Shoot 12" in end,end[-1000:]
        if journal==reader:
            refused=play(journal,"equip","perform","stow")
            assert "Refused" in refused and "548 J at #900" in refused,refused[-600:]
        out=play(journal,"equip",*(["return spray","advance 1"]*4),"return spray","stow","scores")
        assert f"Header {ml-100} mL" in out and f"{548-pump} J at #900" in out,out[-900:]
        if journal==author:
            blocked=play(journal,"revise score 1","replace cue 1 0 fan 8","seal score","equip","perform","stow","scores")
            assert "Cup needs 1 J" in blocked and "544 J at #900" in blocked and "Header 13401 mL" in blocked
            # Shorten the fan and undo the bell by replacing it with light.
            used=play(journal,"revise score 2","replace cue 1 0 fan 4","replace cue 3 8 lamp 1 1",
                      "seal score","equip","perform","advance 10","end score","stow","scores")
            assert "513 J at #900" in used and "roots 200 mL" in used and "Shoot 14" in used,used[-800:]
            assert "Recovered 15 J" in used and "Header 12501 mL" in used
            exhausted=play(journal,"equip","perform","stow","scores")
            assert "Dew needs" in exhausted and "513 J at #900" in exhausted and "Header 12501 mL" in exhausted
        print(next(x for x in ring.splitlines() if "struck" in x))
        print(f"PASS Rainwright local header {ml} mL, 45 J committed, roots 100 mL, return 800 mL for {pump} J")

    # Teach exposure timing only. Depths, print, lens, charge and notes
    # remain with the local journal, including after a refused import.
    author=Path(folder)/"atlas"
    reader=Path(folder)/"student"
    steps=(root/"Tests/Aether/Sunprint.txt").read_text().splitlines()[1:]
    opening=play(author,*steps,"expose","advance 4")
    assert "3849 mJ on leaf" in opening and "578 J at #900" in opening
    active=author.read_bytes()
    play(author,"unbind","equip","remove focus","natural","expose","clear pool","scores")
    assert author.read_bytes()==active
    stop=play(author,"end score","end score","scores")
    assert "587 J at #900" in stop and "Interrupted" in stop and "Recovered 9 J" in stop
    closed=play(author,"equip","expose","advance 8","scores","note Private site")
    assert "Filed" in closed and "7836 mJ on leaf" in closed and "569 J at #900" in closed
    signed=author.read_bytes()
    play(reader,*start)
    pristine=reader.read_bytes()
    teach("Amber")
    local=play(reader,"select score 1","equip","expose","stow","scores")
    assert "Sound a local pool" in local and "599 J at #900" in local and "7836 mJ" not in local
    first=play(reader,"equip","north","sound pool","south","scores","expose","advance 4")
    assert "8028 mJ on leaf" in first and "lens #42 at workshop" in first,first[-800:]
    final=play(reader,"advance 4","scores","equip","north","clear pool","south","stow","unbind","natural")
    assert "Filed" in final and "578 J at #900" in final and "Ordinary play" in final,final[-850:]
    leaf=play(reader,"awakening","scores")
    assert "8028 mJ on leaf" in leaf and "7836 mJ" not in leaf and "Dry proof" not in leaf
    assert author.read_bytes()==signed
    print("PASS Sunprint local teaching, two distinct private studies 7836 and 8028 mJ, cold lens recovery")
    metered=play(author,"meter Umber","scores","seal score","share score")
    assert "Draft proof" in metered and "9 clear" in metered and "569 J at #900" in metered
    code=metered.split("> score1 Umber ")[-1].splitlines()[0]
    assert code=="0 lamp 7 1 2 lamp 7 1 4 lamp 6 1",code
    filed=play(author,"equip","expose","advance 5","scores")
    assert "549 J at #900" in filed and "edition 2" in filed and "edition 1" in filed
    print("PASS meter chose 7, 7, 6 J and retained the earlier leaf")
