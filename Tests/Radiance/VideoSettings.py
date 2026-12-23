"""Real Slate actions and a cold restart. Never accepts an existing profile."""
import argparse
import re
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools"))
import Package
import UnrealLease


def check(key,traced,eye,forest=False,roundtrip=False,exe=None):
    eye=eye or forest
    assert not (traced and eye)
    if not re.fullmatch("Output[A-Za-z0-9]+", key):
        raise ValueError(key)
    folder = Package.ROOT / "Tests" / ("WayfinderTest-" + key)
    if folder.exists():
        raise FileExistsError(folder)
    for phase in (("apply", "restart", "off_restart") if roundtrip else ("apply", "restart")):
        job = key + phase
        log = Package.LOG / (job + ".log")
        if log.exists():
            raise FileExistsError(log)
        command = [Package.UE / "Engine/Binaries/Win64/UnrealEditor.exe", Path("UnwrittenLands.uproject").resolve(),
                   "/Game/UnwrittenLands/Worlds/Maps/L_Windward", "-game", "-unattended", "-RenderOffscreen",
                   "-NoSplash", "-NoSound", "-WaymarkTest", "-WayfinderReview", "-RadianceSettings",
                   "-NoLiveCoding", "-NoP4", "-NoAutoRecompile", "-Windowed", "-ForceRes",
                   "-ResX=1600", "-ResY=900", "-SaveToUserDir", "-UserDir=" + folder.as_posix(),
                   "-abslog=" + log.as_posix(), "-NoThrottle", "-ExecCmds=DisableAllScreenMessages"]
        if exe:
            command[:2] = [Path(exe).resolve(strict=True)]
            command.remove("-game")
        if roundtrip:
            command.append("-RadianceRoundtrip")
        if phase == "off_restart":
            command.append("-RadianceOffRestart")
        if eye:
            command.append("-RadianceForestEye" if forest else "-RadianceEyePreset")
        if traced:
            command.append("-RadianceSunPreset")
        if phase == "restart":
            command.append("-RadianceRestart")
        code = UnrealLease.run("core", job, 24 << 30, 4 << 30, list(map(str, command)), wait=160)
        if code:
            raise SystemExit(code)
        text = log.read_text(errors="replace")
        if ("RADIANCE_SETTINGS " + phase + " PASS" not in text or "LogExit: Exiting" not in text
                or re.search("Ensure condition failed|Fatal error|: Error:", text)):
            raise RuntimeError(job)
        if phase=="restart":
            if roundtrip and not all("RADIANCE_SETTINGS "+stage+" PASS" in text
                                    for stage in ("live_lumen_off", "live_lumen_sun_mist")):
                raise RuntimeError("Live toggle readback failed")
            wanted=int(traced)
            device=f"RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun={wanted} lumen=1 lighting=0 fog={wanted} safe=0"
            if device not in text:
                raise RuntimeError("Startup diverged from the saved setting")
            sunlight=re.findall(r"RADIANCE_SUN requested=(\d) actual=(\d) samples=(-?\d+) fog=(\d)",text)
            # Roundtrip toggles the sun after proving the saved cold-start state.
            records = [tuple(map(int, entry)) for entry in sunlight]
            if not records or not any(ask==wanted and active==wanted and fog==wanted and (not traced or count==1)
                                      for ask,active,count,fog in (records if roundtrip else records[-1:])):
                raise RuntimeError("Directional light did not accept the preset")
        print(job, "PASS")
    tags=["Scene","Light","Output","Rollback","Atmosphere","Image"]
    if roundtrip:
        tags.extend(("HardwareOn", "HardwareLumenOff", "HardwareLumenSunMistToggled"))
    if eye:
        tags.append("EyeMode")
    if traced:
        tags.append("SunPreset")
    for tag in tags:
        if not (folder / "Saved/Screenshots" / (tag + ".png")).is_file():
            raise FileNotFoundError(tag)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("key")
    parser.add_argument("--sun",action="store_true")
    parser.add_argument("--eye",action="store_true")
    parser.add_argument("--forest",action="store_true")
    parser.add_argument("--roundtrip", action="store_true", help="Check saved on, live Lumen/sun/mist toggles, saved off and second cold restart")
    parser.add_argument("--exe", type=Path, help="Exact packaged Win64 executable; omit for editor game")
    args=parser.parse_args()
    check(args.key,args.sun,args.eye,args.forest,args.roundtrip,args.exe)
