"""Cold Coast study, private socket partner and actual Artisan receiving plot."""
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

    page=run("inspect","sketch","recover","gather 101","assemble","fit wheel","fill header",
             "advance 1","equip","pulse quick","pulse even","stow","book")
    assert "598 J at #900" in page and "561 mJ" in page and "unmeasured" in page,page
    readings=run("equip","advance 1","pulse even","advance 1","pulse slow","stow","book")
    for token in ("594 J at #900","106 mJ","1590 mJ","561 mJ","13501 mL"):
        assert token in readings,readings
    before=journal.read_bytes()
    run("book","book","sketch far","dew stitch")
    assert journal.read_bytes()==before

    def pilot(cmd,expected="ok "):
        host.stdin.write(cmd+"\n")
        host.stdin.flush()
        response=host.stdout.readline()
        assert response.startswith(expected),(cmd,response)
        return response

    def invite():
        pilot("offer study")
        msg=peer.recv(512).decode().split()
        assert msg[2:]==["mJ","slow/even/quick","106","1590","561"],msg
        return msg[1]

    def reply(token,choice,expect,sequence=1):
        peer.sendall(f"{token} {sequence} {choice}".encode())
        response=peer.recv(512).decode()
        assert response.startswith(expect),response

    old=None
    for trial in range(2):
        with subprocess.Popen([crew,endpoint,journal,"--shore"],text=True,
                stdin=subprocess.PIPE,stdout=subprocess.PIPE) as host:
            try:
                assert host.stdout.readline().startswith("ready")
                with socket.socket(socket.AF_UNIX,socket.SOCK_SEQPACKET) as peer:
                    peer.settimeout(5)
                    peer.connect(endpoint)
                    assert peer.recv(512)==b"connected"
                    grant=invite()
                    reply(grant,"dew stitch","refused")
                    for valve in ("fan spray","spire spray","stop spray","sound pool","light pool","fold pool","stars1 r2468","ring cup","return spray"):
                        reply(grant,valve,"refused")
                    reply(grant,"sketch even","refused",2)
                    if not trial:
                        reply(grant,"release","ok released")
                        reply(grant,"sketch even","refused")
                        dismissed=invite()
                        pilot("dismiss")
                        reply(dismissed,"sketch even","refused")
                        old=invite()
                    else:
                        reply(old,"sketch even","refused")
                        reply(grant,"sketch slow","ok hypothesis crossed out")
                        reply(grant,"sketch even","refused")
                        reply(invite(),"sketch even","ok pattern learned")
                        pilot("offer study","refused")
                assert host.stdout.readline().startswith("disconnect")
                assert "594 J at #900" in pilot("save")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode==0
        if not trial:
            assert journal.read_bytes()==before

    plant=run("book","advance 1","equip","dew stitch","dew stitch","stow","book")
    assert "ruled out" in plant and "12 cm³" in plant and "13401 mL" in plant and "590 J at #900" in plant,plant
    dry=run("advance 1","equip","dew stitch","advance 1","dew stitch","stow","book")
    for token in ("586 J at #900","13301 mL","roots 200 mL","14 cm³","nutrients 0","heat 14.2048"):
        assert token in dry,dry
    lit=run("equip","light","aim","cast","steer","bind","stow","advance 20")
    assert "200 J (40 s)" in lit and "286 J at #900" in lit,lit
    back=run("book","advance 40","unbind","natural")
    assert "14 cm³" in back and "Dew Stitch I" in back and "Natural" in back,back
    print("PASS separate grant, three pulses 106/1590/561 mJ, two 100 mL doses, 14 cm3, 286 J staff, persistent lamp")
    entry="cascade"
    journal=Path(folder)/"upper"
    steep=run("inspect","sketch","recover","gather 101","assemble","fit wheel","fill high","fill header",
              "advance 1","equip","pulse quick","advance 1","pulse even","advance 1","pulse slow",
              "advance 1","sketch even","sketch slow","dew stitch","stow","book")
    for token in ("Only the local inlet","4041 mm","192 mJ","36 mJ","26 mJ","Dew Stitch I   ·   slow",
                  "973 mL","12 cm³","590 J at #900"):
        assert token in steep,steep
    assert "973 mL" in run("book")
    print("PASS second site chose slow, 1073 mL stored, 973 mL remaining, 100 mL accepted, remote intake refused")
