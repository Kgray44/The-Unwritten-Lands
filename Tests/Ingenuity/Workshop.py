"""Unattended solo editor test of the real pause menu, reticle, leads and player contact."""
import re
from pathlib import Path


def route():
    seq = []

    def key(frame, name):
        seq.append(f"{frame}:Genesis.BookRoute {name}")

    # Fresh profile, starting on the normal front door. Continue is disabled.
    key(250, "Enter")
    key(395, "BenchOpen")
    key(408, "Frame")
    key(418, "Down")
    key(424, "Down")
    key(432, "Enter")
    key(481, "Frame")
    key(492, "Enter")  # Cancel stays selected, no visit or save
    key(506, "Frame")
    key(518, "BenchEnter")
    commands = """Frame Starter Frame TraySwitch Click PlaceSwitch Frame Click
        TrayLamp Click PlaceLamp Frame Click Wire G0 Click S0 Click Frame Confirm
        S1 Click L0 Click Confirm L1 Click G1 Click Frame Confirm Crank Toggle Click"""
    for i, name in enumerate(commands.split()):
        key(550 + 8*i, "Bench" + name)
    key(852, "BenchFrame")
    key(878, "BenchExit")
    seq.extend(["900:Input.+key V", "901:Input.-key V", "914:Shot",
                "925:Input.+key D", "941:Shot", "951:Input.-key D", "966:Shot",
                "982:Input.+key A", "998:Shot", "1008:Input.-key A", "1028:Shot", "1100:Shot"])
    return ",".join(seq)


def check(path):
    text = Path(path).read_text(errors="replace")
    expected = re.findall(r"Genesis.BookRoute (Bench\w+)",route())
    actual = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)",text)
    if actual != [(command,"1") for command in expected]:
        raise ValueError(f"Workshop control path incomplete: {actual}")
    if sorted(re.findall(r"WAYFINDER_VALLEY_PLATE index=(\d+)",text)) != list("123456789"):
        raise ValueError("Missing destination views")
    lamp = re.search(r"INGENUITY WINDWARD lamp_W=([\d.]+) parts=(\d+) leads=3 mechanical_input_J=([\d.]+)",text)
    if not lamp or float(lamp[1]) <= .5 or float(lamp[3]) <= 0:
        raise ValueError("Lamp did not receive power")
    lines = re.findall(r"INGENUITY WINDWARD line=(\d+) peak_cm=([\d.]+) recovery_cm=([\d.]+) player=(\d+) peers=\d+ returned=(\d+)",text)
    if not any(int(body) & int(back) & (1<<int(i)) and float(peak)>4 and float(delta)>2
               for i,peak,delta,body,back in lines):
        raise ValueError("No verified player contact followed by cable recovery")
    print(f"PASS gallery, field controls, three leads, {lamp[1]} W lamp, cable recovery {lines}")


if __name__ == "__main__":
    import sys
    if len(sys.argv)==1:
        print(route())
    else:
        check(sys.argv[1])
