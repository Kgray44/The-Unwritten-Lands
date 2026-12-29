"""Linux process test. Local Unix packets only. No engine, network or personal profiles."""
import pathlib
import socket
import subprocess
import sys
import tempfile


def test(exe):
    with tempfile.TemporaryDirectory() as tmp:
        root = pathlib.Path(tmp)
        endpoint = str(root / "cabin")
        journal = root / "only.ae"

        mode = []

        def start():
            return subprocess.Popen([exe, endpoint, journal, *mode], stdout=subprocess.PIPE,
                                    stdin=subprocess.PIPE, text=True)

        def connect():
            sock = socket.socket(socket.AF_UNIX, socket.SOCK_SEQPACKET)
            sock.settimeout(4)
            sock.connect(endpoint)
            assert sock.recv(512) == b"connected"
            return sock

        def pilot(c, expected="ok "):
            host.stdin.write(c+"\n")
            host.stdin.flush()
            response = host.stdout.readline().strip()
            assert response.startswith(expected), (c, response)
            return response

        def reply(c, expected="ok "):
            guest.sendall(f"{grant} {c}".encode())
            result = guest.recv(512).decode()
            assert result.startswith(expected), (c, result)
            return result

        with start() as host:
            try:
                assert host.stdout.readline().startswith("ready")
                with connect() as guest:
                    for cmd in ("awakening", "prepared", "rig deck", "equip", "fairwind 0",
                                "stow", "board deck 80", "invite aboard"):
                        pilot(cmd)
                    grant = guest.recv(512).decode().split()[1]
                    pilot("launch ship", "refused")
                    pilot("sera accept deck", "refused")
                    assert "deck (" not in reply("1 look", "refused")
                    reply("1 release")
                    pilot("invite aboard")
                    grant = guest.recv(512).decode().split()[1]
                    reply("1 accept deck")
                    reply("1 accept deck", "refused")
                    reply("2 launch ship", "refused")
                    reply("2 walk aft", "refused")  # occupied
                    pilot("launch ship")
                    pilot("spread sail")
                    pilot("turn port")
                    pilot("advance 6")
                    assert "flying" in reply("2 look")
                    pilot("save", "refused")
                    assert not journal.exists()
                    assert "passenger 60 kg (1,1)" in reply("2 walk right")
                    reply("2 walk right", "refused")
                    reply("3 walk aft")
                    pilot("walk fore")
                    before = pilot("advance 4")
                    print("shared", before)
                    assert "flying" in before and "net wind" in before
                after = host.stdout.readline().strip()
                assert "landed" in after and "passenger" not in after
                assert before.split("rig ")[1].split(",")[0] == after.split("rig ")[1].split(",")[0]
                with connect() as guest:
                    assert "deck (" not in reply("4 look", "refused")
                    reply("4 walk left", "refused")
                    pilot("walk aft")
                    pilot("invite aboard")
                    fresh = guest.recv(512).decode().split()[1]
                    assert fresh != grant
                    reply("1 accept deck", "refused")
                    grant = fresh
                    reply("1 accept deck")
                    reply("2 release")
                    reply("3 release", "refused")
                    pilot("leave deck")
                    final = pilot("save")[3:]
                    print("released", final)
                assert host.stdout.readline().startswith("disconnect")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode == 0,host.returncode
        for _ in range(2):
            with start() as host:
                try:
                    assert host.stdout.readline().strip() == "ready "+final
                    pilot("launch ship", "refused")
                    pilot("save")
                finally:
                    host.stdin.write("quit\n")
                    host.stdin.flush()
            assert host.returncode == 0,host.returncode
        print("PASS separate pilot host and passenger process, disconnect, regrant and two cold reads")


        journal = root / "ridge.ae"
        with start() as host:
            try:
                assert host.stdout.readline().startswith("ready")
                with connect() as guest:
                    for command in ("awakening", "prepared", "rig ridge", "board deck 80", "invite aboard"):
                        pilot(command)
                    grant = guest.recv(512).decode().split()[1]
                    reply("1 accept deck")
                    pilot("launch ship")
                    pilot("spread sail")
                    for action in ("bank right", "nose up", "trim level", "climb", "approach", "save", "breeze 900 0"):
                        reply("2 "+action, "refused")
                    pilot("nose down")
                    pilot("bank right")
                    flying = pilot("advance 2")
                    assert "pitch -2 bank 2" in flying and "Coast ground" in flying
                    assert reply("2 look") == flying
                    reply("2 walk right")
                    pilot("save", "refused")
                lost = host.stdout.readline().strip()
                assert "landed" in lost and "passenger" not in lost and "pitch 0 bank 0" in lost
                pilot("leave deck")
                parked = pilot("save")[3:]
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode == 0
        with start() as host:
            try:
                assert host.stdout.readline().strip() == "ready "+parked
                with connect() as guest:
                    reply("3 look", "refused")
                    pilot("bank right", "refused")
                    pilot("board deck 80")
                    pilot("invite aboard")
                    new = guest.recv(512).decode().split()[1]
                    reply("1 accept deck", "refused")
                    grant = new
                    reply("1 accept deck")
                    reply("2 release")
                    pilot("leave deck")
                assert host.stdout.readline().startswith("disconnect")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode == 0
        print("PASS pilot-only ridge controls, cold regrant and level catch", parked)

        journal = root / "built.ae"
        with start() as host:
            try:
                assert host.stdout.readline().startswith("ready")
                for action in ("awakening","bank","inspect","sketch","recover","gather 101","assemble",
                               "loft log","clamp blank","turn form","turn form","clamp blank","turn form","turn form",
                               "wind port","wind starboard","lace sail","prove coils",
                               "sling log","land log","saw billet","carve light","shape rudder",
                               "ridge hull","board deck 80"):
                    pilot(action)
                with connect() as guest:
                    pilot("invite aboard")
                    grant = guest.recv(512).decode().split()[1]
                    reply("1 pack hull", "refused")
                    reply("1 retire kit","refused")
                    reply("1 accept deck")
                    pilot("launch ship")
                    pilot("spread sail")
                    pilot("bank right","refused")  # insufficient margin until passenger moves
                    reply("2 walk right")
                    reply("3 walk aft")
                    pilot("bank right")
                    pilot("nose down")
                    state = pilot("advance 2")
                    assert "107.676 kg" in state and "flying" in state
                    assert "#805 ready" in state and "590 J" in state
                    reply("4 haul home","refused")
                caught = host.stdout.readline().strip()
                assert "landed" in caught and "reset catches" in caught, caught
                pilot("launch ship","refused")
                pilot("leave deck")
                cold = pilot("save")[3:]
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode == 0
        with start() as host:
            try:
                assert host.stdout.readline().strip()=="ready "+cold
                with connect() as guest:
                    reply("4 walk right","refused")
                    pilot("board deck 80","refused")
                    pilot("reset catches")
                    pilot("haul home")
                    pilot("pack hull")
                    assert "rack remnants 1955515 g" in pilot("save")
                assert host.stdout.readline().startswith("disconnect")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode == 0
        print("PASS two-process built hull, load shift, loss, recovery and cold grant rejection", cold)

        mode.append("--shore")
        journal = root / "cargo.ae"
        with start() as host:
            try:
                assert host.stdout.readline().startswith("ready")
                for action in ("inspect","sketch","recover","gather 101","assemble","fit wheel",
                               "equip","feed","advance 14","stow","gather 102","mount courier 102",
                               "sling parcel","cross span","advance 3"):
                    pilot(action)
                with connect() as guest:
                    pilot("offer parcel")
                    grant = guest.recv(512).decode().split()[1]
                    reply("1 unlash", "refused")
                    reply("1 cross span", "refused")
                    reply("1 save", "refused")
                assert host.stdout.readline().startswith("disconnect")
                with connect() as guest:
                    reply("1 receive parcel", "refused")
                    pilot("offer parcel")
                    grant = guest.recv(512).decode().split()[1]
                    reply("2 receive parcel", "refused")
                    reply("1 receive parcel")
                    reply("1 receive parcel", "refused")
                    pilot("receive parcel", "refused")
                    state = pilot("save")[3:]
                    assert "far empty" in state
                assert host.stdout.readline().startswith("disconnect")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode == 0
        with start() as host:
            try:
                assert host.stdout.readline().strip()=="ready "+state
                with connect() as guest:
                    reply("1 receive parcel", "refused")
                    pilot("sling parcel")
                    pilot("offer parcel")
                    grant = guest.recv(512).decode().split()[1]
                    pilot("cross span")
                    reply("1 receive parcel", "refused")
                assert host.stdout.readline().startswith("disconnect")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode == 0
        print("PASS one guest unload, reconnect, stale ticket and cold far pad", state)
        journal = root / "thread.ae"
        with start() as host:
            try:
                assert host.stdout.readline().startswith("ready")
                for cmd in ("inspect","sketch","recover","gather 101","assemble","fit wheel",
                            "equip","feed","advance 14","stow","gather 102","mount courier 102",
                            "detach core","sling core","cross span","advance 3"):
                    pilot(cmd)
                with connect() as guest:
                    pilot("offer core")
                    grant=guest.recv(512).decode().split()[1]
                    reply("1 receive parcel","refused")
                    reply("1 release")
                    reply("1 dock core","refused")
                    pilot("offer core")
                    grant=guest.recv(512).decode().split()[1]
                    reply("2 dock core","refused")
                    reply("1 dock core")
                    reply("1 dock core","refused")
                    for cmd in ("crank","sling core","cross span","advance 3","dock core","seat core","unlash","enable jet"):
                        pilot(cmd)
                    before=pilot("save")[3:]
                    for block in ("stern shallow","stern blocked"):
                        pilot("offer stern")
                        grant=guest.recv(512).decode().split()[1]
                        reply("1 accept stern")
                        pilot(block,"refused")
                        assert pilot("save")[3:]==before
                    pilot("offer stern")
                    grant=guest.recv(512).decode().split()[1]
                    pilot("stern second","refused")
                    reply("1 accept stern")
                    reply("2 stern second","refused")
                    run=pilot("stern second")
                    print(run)
                    assert "10 J," in run and "1 paid s" in run and "402 J at #900" in run
                    assert .023 < float(run.split("10 J, ")[1].split()[0]) < .024
                    reply("2 release")
                    pilot("stern second","refused")
                    pilot("offer stern")
                    grant=guest.recv(512).decode().split()[1]
                    reply("1 accept stern")
                assert host.stdout.readline().startswith("disconnect")
                pilot("stern second","refused")
                state=pilot("save")[3:]
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        with start() as host:
            try:
                assert host.stdout.readline().strip()=="ready "+state
                with connect() as guest:
                    reply("1 accept stern","refused")
                    pilot("stern second","refused")
                    assert pilot("save")[3:]==state
                assert host.stdout.readline().startswith("disconnect")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        print("PASS guest crystal delivery and two-seat tow tank, release, obstruction, disconnect and cold restart")

        journal = root / "bend.ae"
        with start() as host:
            try:
                assert host.stdout.readline().startswith("ready")
                with connect() as guest:
                    pilot("prepared", "refused")
                    for cmd in ("inspect", "sketch", "recover", "gather 101", "assemble",
                                "equip", "light", "aim", "cast", "invite"):
                        pilot(cmd)
                    grant = guest.recv(512).decode().split()[1]
                    reply("1 bind", "refused")
                    reply("1 release")
                    pilot("invite")
                    grant = guest.recv(512).decode().split()[1]
                    reply("1 accept light")
                    assert reply("2 look") == "ok light circling"
                    reply("1 accept light", "refused")
                    pilot("save", "refused")
                    pilot("advance 2")
                assert host.stdout.readline().startswith("disconnect")
                with connect() as guest:
                    reply("2 look", "refused")
                    pilot("invite")
                    replacement = guest.recv(512).decode().split()[1]
                    reply("1 accept light", "refused")
                    grant = replacement
                    reply("1 accept light")
                    reply("2 release")
                    pilot("steer")
                    pilot("bind")
                    pilot("bind", "refused")
                    pilot("advance 20")
                    pilot("stow")
                    state = pilot("save")[3:]
                    assert "290 J at #900" in state and "200 J (" in state, state
                assert host.stdout.readline().startswith("disconnect")
            finally:
                host.stdin.write("quit\n")
                host.stdin.flush()
        assert host.returncode == 0,host.returncode
        for _ in range(2):
            with start() as host:
                try:
                    assert host.stdout.readline().strip() == "ready "+state
                    with connect() as guest:
                        reply("3 look", "refused")
                        pilot("invite", "refused")
                        pilot("save")
                    assert host.stdout.readline().startswith("disconnect")
                finally:
                    host.stdin.write("quit\n")
                    host.stdin.flush()
            assert host.returncode == 0,host.returncode
        print("PASS two-process shore consent, decline, lost contact, revoke, one binding and cold reads", state)


if __name__ == "__main__":
    test(sys.argv[1])
