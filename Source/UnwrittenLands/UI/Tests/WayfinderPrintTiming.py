"""Read-only checks of the isolated native photo timing route, including quit during export."""
import argparse
from pathlib import Path
import re
from statistics import median
from WayfinderAudit import audit, isolated, session
from WayfinderWalkAudit import pixels


def verify(source, profile):
    markers = ("WAYFINDER composition restored after note cancel", "WAYFINDER fresh composition defaults")
    if any(source.count(token) != 1 for token in markers) or source.index(markers[0]) >= source.index(markers[1]):
        raise ValueError("Missing or out-of-order lens composition checks.")
    rows = re.findall(r"WAYFINDER PHOTO bytes=(\d+) readMs=([\d.]+) decodeTextureMs=([\d.]+) matchMs=([\d.]+) totalMs=([\d.]+)$", source, re.M)
    hashes = re.findall(r"WAYFINDER PHOTO hashMs=([\d.]+)$", source, re.M)
    rapid = re.findall(r"WAYFINDER PHOTO cycles=3 elapsedMs=([\d.]+) quitAfterExport=1$", source, re.M)
    if len(rows) != 7 or len(hashes) != 7 or len(rapid) != 1:
        raise ValueError("Expected seven verified selections including three rapid returns.")
    draft, reused = "WAYFINDER photo draft beside focused editor", "WAYFINDER PHOTO reused verified draft"
    if (source.count(draft) != 1 or source.count(reused) != 1
            or source[:source.index(draft)].count("WAYFINDER PHOTO bytes=") != 2
            or source[:source.index(reused)].count("WAYFINDER PHOTO bytes=") != 3
            or [i for i, row in enumerate(rows) if float(row[2]) == 0] != [2]):
        raise ValueError("Only the verified photo note return should skip decoding.")
    opened = re.findall(r"WAYFINDER PHOTO reopen=(.*)$", source, re.M)
    expected = [f"{step} page={page} focus=0 keyboard=1 cursor=1 pause=1" for step, page in enumerate((0, 1, 25), 29)]
    if opened != expected or source.count("WAYFINDER keyboard return verified") != 1:
        raise ValueError("Missing focused F10 return through Home, Journal and Photographs.")
    before, _, after = source.partition("WAYFINDER PHOTO reopen=29 ")
    if ("WAYFINDER keyboard return verified" not in before or before.count("WAYFINDER PHOTO bytes=") != 3
            or after.index("WAYFINDER PHOTO reopen=31 ") > after.index("WAYFINDER PHOTO bytes=")
            or after.rindex("WAYFINDER PHOTO bytes=") > after.index("WAYFINDER PHOTO cycles=")):
        raise ValueError("Reopen and rapid photo selections are out of order.")
    if re.findall(r"WAYFINDER PHOTO exportSaved=(\d+)", source) != ["1"]:
        raise ValueError("Export did not complete on exit.")
    folder = isolated(profile, "Saved/Screenshots/WindowsEditor")
    originals = [isolated(profile, name) for name in sorted(folder.glob("ScreenShot*.png"))]
    exports = [isolated(profile, name) for name in isolated(profile, folder / "Exports").iterdir()]
    if len(originals) != 2 or len(exports) != 1 or exports[0].suffix != ".png":
        raise ValueError("Missing, unexpected or partial export.")
    sizes = [path.stat().st_size for path in originals]
    if [int(row[0]) for row in rows] != [sizes[i] for i in (0, 0, 0, 1, 0, 1, 0)]:
        raise ValueError("Measured input sizes disagree with selection order.")
    if not re.fullmatch(re.escape(originals[0].stem) + r"-[0-9A-Fa-f]{8}\.png", exports[0].name):
        raise ValueError("Wrong selected photograph on exit.")
    pixels(originals[0], exports[0])
    durations = [[float(v) for v in row[1:]] for row in rows]
    for (read, decode, match, total), elapsed in zip(durations, hashes):
        if abs(read + decode + match - total) > .003 or float(elapsed) > match + .001:
            raise ValueError("Inconsistent timing breakdown.")
    full = [values + [float(h)] for i, (values, h) in enumerate(zip(durations, hashes)) if i != 2]
    samples = {name: (median(column), max(column)) for name, column in zip(
        ("read", "decode and texture", "metadata including hash", "total", "hash"), zip(*full))}
    return float(rapid[0]), samples, durations[2][-1]


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("profile", type=Path)
    args = cli.parse_args()
    audit(args.log, args.profile, "optics", "HorizonMode", True)
    text = args.log.read_text(encoding="utf-8", errors="replace")
    if "-wayfinderphototiming" not in session(text, args.profile, "HorizonMode", "UnrealEditor.exe"):
        raise ValueError("Missing timing switch.")
    elapsed, samples, returned = verify(text, args.profile)
    print(f"PASS 6 full opens and one verified return in {returned:.3f} ms, three rapid cycles in {elapsed:.3f} ms, one intact export on exit")
    for label, (middle, peak) in samples.items():
        print(f"{label} median {middle:.3f} ms, maximum {peak:.3f} ms")
