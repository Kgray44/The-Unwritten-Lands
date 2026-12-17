"""Check local per-role camera evidence. Caller binds the paired log and CSV by ID."""
import math
import re

TAG = "GENESIS_VIEW_AUDIT"
ORDINAL = "ULViewOrdinal"
AA = ("None", "FXAA", "TemporalAA", "MSAA", "TSR", "SMAA")
METHOD = ("SpatialUpscale", "TemporalUpscale")
VIEW = re.compile(
    r"GENESIS_VIEW_AUDIT role=(host|peer) n=(\d{1,4}) view=(\d{1,5})x(\d{1,5}) "
    r"output=(\d{1,5})x(\d{1,5})@(\d{1,5}),(\d{1,5}) raster=(\d{1,5})x(\d{1,5})@(\d{1,5}),(\d{1,5}) "
    r"secondary=(\d{1,2}\.\d{9}) primary=([01]) filter=([01]) aa=([0-5]) screen=([01]) "
    r"cuts=(\d{1,4}) changes=(\d{1,4}) unknown=(\d{1,4}) fov=(\d{1,3}\.\d{5}),(\d{1,3}\.\d{5})")


def require(ok):
    if not ok:
        raise ValueError("Missing, mismatched or incomplete paired camera evidence")


def control(command, enabled):
    tokens = [word.strip('"') for word in command.split() if "-viewaudit" in word.lower()]
    require(tokens == (["-ViewAudit"] if enabled else []))
    if enabled:
        require(not re.search(r"-(?:game|renderoffscreen|nullrhi)\b", command, re.I))


def camera(line, role, retained):
    m = VIEW.fullmatch(line)
    require(m and m[1] == role and int(m[2]) == retained)
    vx, vy, width, height, left, top, rx, ry, x, y = map(int, m.groups()[2:12])
    fraction = float(m[13])
    primary, secondary, aa, screen, cuts, changes, unknown = map(int, m.groups()[13:20])
    low, high = float(m[21]), float(m[22])
    require(min(vx, vy, width, height, rx, ry) > 0 and left+width <= vx and top+height <= vy)
    require(0 < fraction and 0 < low <= high < 180 and cuts <= retained and
            changes < retained and unknown <= retained)
    return dict(view=[vx, vy], output=[left, top, width, height], raster=[x, y, rx, ry],
                secondary_fraction=fraction, primary_method=METHOD[primary], secondary_method=secondary,
                aa_method=AA[aa], screen_percentage=bool(screen), camera_cuts=cuts, key_changes=changes,
                missing_keys=unknown, fov_degrees=[low, high])


def verify(text, header, rows, enabled):
    marks = list(re.finditer(TAG+r"[^\r\n]*", text, re.I))
    if not enabled:
        require(not marks and ORDINAL not in header)
        return None
    raw = len(rows)
    n = raw-10
    require(10 < raw <= 4094 and header.count(ORDINAL) == 1 and len(marks) == 4)
    i = header.index(ORDINAL)
    for index, row in enumerate(rows, 1):
        require(i < len(row))
        number = float(row[i])
        require(math.isfinite(number) and number == index)
    stop, = re.finditer(r'CSVEvent "Cmd: CsvProfile STOP" \[Frame (\d+)\]', text)
    require(int(stop[1]) == raw-1)
    require(text.index("Capture started. CSV ID:") < marks[0].start() <
            text.index('CSVEvent "Cmd: Input.-key Four"') < stop.start() <
            text.index("Capture Stop requested") < marks[1].start() and
            marks[3].end() < text.index("Log file closed,"))
    begin, host, peer, end = [m.group().strip() for m in marks]
    require(begin == TAG+" begin roles=2 trim=5" and end == f"{TAG} complete raw={raw} trimmed={n}")
    require(re.findall(r"LogCsvProfiler: Display:\s+Frames : (\d+)", text) == [str(raw)])
    return dict(begin_raw=5, end_exclusive=raw-5, samples_each=n,
                host=camera(host, "host", n), peer=camera(peer, "peer", n),
                display_resolution=None, frame_generation=None, presented_frames=None)
