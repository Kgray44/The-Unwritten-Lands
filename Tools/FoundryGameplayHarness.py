"""Foundry internal gameplay mailbox v1; host-only, no process launch or input injection.

The operator's existing private lease supplies an independently reviewed PID and
per-process start token. This module cannot attest an actual game process merely
because files look valid. Portable and native receipt-review modes stay distinct.
"""

from pathlib import Path
import hashlib, json, math, os, re, struct, zlib, stat

PLAN_SCHEMA = "foundry-gameplay-harness/v1"
RECEIPT_SCHEMA = "foundry-gameplay-receipt/v1"
HEX32 = re.compile("[0-9a-f]{32}")
HEX40 = re.compile("[0-9a-f]{40}")
HEX64 = re.compile("[0-9a-f]{64}")
SLUG = re.compile("[a-z][a-z0-9_-]{0,47}")
MENU_TARGETS = frozenset(
    ("explore", "first_valley", "hanami", "confirm", "return_to_windward", "leave")
)
KEYS = frozenset(("Escape", "F10", "Enter", "Space", "W", "A", "S", "D"))
WORLDS = frozenset(
    ("title", "windward", "first_valley", "hanami", "wildwood", "lantern_hollow", "other")
)
MENUS = frozenset(("none", "title", "destination", "pause", "settings", "other"))
SETTINGS = frozenset(("hardware_gi", "hardware_rt", "fog_shadows", "raytraced_sunlight"))
KINDS = frozenset(
    ("wait_ready", "menu_select", "press", "move", "look", "read_state", "screenshot", "exit")
)
STATUS = frozenset(("pass", "fail", "interrupted"))
MODES = frozenset(("portable", "native_receipt_review"))
from Foundry import ROOT as QUEUE

NATIVE_ROOT = QUEUE.parent.parent
MAX_ACTIONS = 64
MAX_PLAN_MS = 300000
MAX_PNG = 16 << 20


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def exact(obj, keys, why):
    require(type(obj) is dict and set(obj) == set(keys), why)


def match(value, pattern):
    return type(value) is str and pattern.fullmatch(value) is not None


def integer(v, lo, hi):
    return type(v) is int and lo <= v <= hi


def number(v, lo, hi):
    return type(v) in (int, float) and math.isfinite(v) and lo <= v <= hi


def canonical(obj):
    return json.dumps(
        obj, sort_keys=True, separators=(",", ":"), ensure_ascii=True, allow_nan=False
    ).encode("utf8")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def no_duplicates(pairs):
    result = {}
    for k, v in pairs:
        require(k not in result, "duplicate JSON key")
        result[k] = v
    return result


def parse(data):
    try:
        return json.loads(
            data.decode("utf8"),
            object_pairs_hook=no_duplicates,
            parse_constant=lambda _: (_ for _ in ()).throw(ValueError("nonfinite JSON")),
        )
    except (UnicodeError, json.JSONDecodeError) as e:
        raise ValueError("invalid exact UTF8 JSON") from e


def normal_path(path, kind):
    # Reparse checks on every existing path segment. A profile or evidence
    # path may not redirect into Owner/production or an unrelated workspace.
    require(path.is_absolute() and path.resolve() == path, "exact nonredirected local path")
    for q in (path, *path.parents):
        if q.exists():
            meta = q.lstat()
            require(
                not q.is_symlink()
                and not getattr(meta, "st_file_attributes", 0)
                & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0),
                "reparse path rejected",
            )
    require(path.is_dir() if kind == "dir" else path.is_file(), "missing exact local " + kind)
    return path


def file_bytes(path, limit):
    normal_path(path, "file")
    require(0 < path.stat().st_size <= limit, "file outside reviewed size bound")
    with path.open("rb") as f:
        data = f.read(limit + 1)
    require(0 < len(data) <= limit, "file outside reviewed size bound")
    return data


def profile_for(root, run_id, mode):
    require(type(root) is Path or isinstance(root, Path), "Path root required")
    require(type(mode) is str and mode in MODES and match(run_id, HEX32), "typed run identity/mode")
    normal_path(root, "dir")
    normal_path(root / "Tests", "dir")
    if mode == "native_receipt_review":
        require(
            os.name == "nt" and root == NATIVE_ROOT,
            "native evidence requires the configured host root",
        )
    return root / "Tests" / ("WayfinderTest-Foundry-Backend-" + run_id)


def action_args(kind, args):
    require(type(args) is dict, "typed action args")
    if kind in ("wait_ready", "read_state", "exit"):
        exact(args, (), kind + " takes no args")
    elif kind == "menu_select":
        exact(args, ("target",), "typed menu target")
        require(
            type(args["target"]) is str and args["target"] in MENU_TARGETS, "unmapped menu target"
        )
    elif kind == "press":
        exact(args, ("key",), "typed key")
        require(type(args["key"]) is str and args["key"] in KEYS, "unmapped game key")
    elif kind == "move":
        exact(args, ("forward", "right", "duration_ms"), "typed axes")
        require(
            number(args["forward"], -1.0, 1.0)
            and number(args["right"], -1.0, 1.0)
            and (args["forward"] != 0 or args["right"] != 0)
            and integer(args["duration_ms"], 1, 5000),
            "bounded finite move axes/duration",
        )
    elif kind == "look":
        exact(args, ("yaw_deg", "pitch_deg"), "typed look delta")
        require(
            number(args["yaw_deg"], -180.0, 180.0) and number(args["pitch_deg"], -89.0, 89.0),
            "bounded finite look",
        )
    elif kind == "screenshot":
        exact(args, ("name",), "typed screenshot slug")
        require(
            match(args["name"], SLUG)
            and args["name"] not in ("con", "prn", "aux", "nul")
            and not re.fullmatch(r"(?:com|lpt)[1-9]", args["name"]),
            "unsafe screenshot name",
        )


def validate_plan(plan, profile, run_id, source, dll):
    exact(
        plan,
        ("schema", "run_id", "source", "dll_sha256", "profile", "max_duration_ms", "actions"),
        "exact plan fields",
    )
    require(
        plan["schema"] == PLAN_SCHEMA
        and plan["run_id"] == run_id
        and plan["source"] == source
        and plan["dll_sha256"] == dll
        and plan["profile"] == profile.as_posix()
        and match(source, HEX40)
        and match(dll, HEX64),
        "exact plan identity",
    )
    actions = plan["actions"]
    require(
        type(actions) is list
        and 2 <= len(actions) <= MAX_ACTIONS
        and integer(plan["max_duration_ms"], 100, MAX_PLAN_MS),
        "bounded plan",
    )
    total = 0
    names = set()
    for i, a in enumerate(actions, 1):
        exact(a, ("id", "kind", "timeout_ms", "args"), "exact action fields")
        kind = a["kind"]
        require(
            a["id"] == f"a{i:04d}" and type(kind) is str and kind in KINDS,
            "strict sequential typed action IDs",
        )
        require(
            integer(a["timeout_ms"], 100, 120000 if kind == "wait_ready" else 30000),
            "bounded action timeout",
        )
        action_args(kind, a["args"])
        total += a["timeout_ms"]
        if kind == "move":
            require(a["args"]["duration_ms"] <= a["timeout_ms"], "move exceeds action timeout")
        if kind == "exit":
            require(i == len(actions), "exit must terminate plan")
        if kind == "screenshot":
            slug = a["args"]["name"]
            require(slug not in names, "duplicate screenshot slug")
            names.add(slug)
    require(
        actions[0]["kind"] == "wait_ready"
        and actions[-1]["kind"] == "exit"
        and total <= plan["max_duration_ms"],
        "ready/exit and total plan time bound",
    )
    return actions


def write_new(path, data):
    # Fresh, owned directory; hard-link publication is atomic and no-replace
    # (NTFS), unlike an overwrite rename. On filesystems lacking hard links,
    # fail closed and leave no published plan.
    tmp = path.with_name(path.name + ".pending")
    with tmp.open("xb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    try:
        os.link(tmp, path)
    finally:
        tmp.unlink()


def prepare(root, run_id, source, dll_sha256, actions, max_duration_ms, *, mode):
    profile = profile_for(root, run_id, mode)
    if mode == "native_receipt_review":
        raise ValueError("Public receipt review never creates a native plan")
    plan = dict(
        schema=PLAN_SCHEMA,
        run_id=run_id,
        source=source,
        dll_sha256=dll_sha256,
        profile=profile.as_posix(),
        max_duration_ms=max_duration_ms,
        actions=actions,
    )
    validate_plan(plan, profile, run_id, source, dll_sha256)
    data = canonical(plan)
    require(len(data) <= 65536, "bounded plan bytes")
    require(not profile.exists(), "fresh exact disposable profile required")
    profile.mkdir()
    backend = profile / "BackendHarness"
    backend.mkdir()
    (backend / "receipts").mkdir()
    (backend / "screenshots").mkdir()
    write_new(backend / "plan.json", data)
    return dict(
        mode=mode,
        profile=profile.as_posix(),
        plan_sha256=digest(data),
        plan_path=(backend / "plan.json").as_posix(),
        native_execution_verified=False,
    )


def valid_state(s):
    exact(
        s,
        (
            "ready",
            "world",
            "menu",
            "position_cm",
            "yaw_deg",
            "pitch_deg",
            "frame",
            "effective_settings",
        ),
        "exact state receipt",
    )
    require(
        type(s["ready"]) is bool
        and type(s["world"]) is str
        and s["world"] in WORLDS
        and type(s["menu"]) is str
        and s["menu"] in MENUS
        and integer(s["frame"], 0, 2**53 - 1),
        "typed game state",
    )
    p = s["position_cm"]
    y = s["yaw_deg"]
    q = s["pitch_deg"]
    require(
        p is None or (type(p) is list and len(p) == 3 and all(number(x, -1.0e9, 1.0e9) for x in p)),
        "finite pawn position",
    )
    require(y is None or number(y, -360.0, 360.0), "finite yaw")
    require(q is None or number(q, -90.0, 90.0), "finite pitch")
    settings = s["effective_settings"]
    exact(settings, SETTINGS, "exact effective settings")
    require(
        all(x is None or type(x) is bool for x in settings.values()),
        "unsupported settings must be null",
    )


def raster_luma(raster, width, height, channels):
    """Invert every native RGB/RGBA PNG scanline using only two row buffers.

    The result matches FoundryCapturePolicy::Raster's FColor luma exactly:
    floor((54R+183G+19B)/256), alpha ignored, live iff luma > 8.
    """
    require(
        type(width) is int
        and 0 < width <= 1280
        and type(height) is int
        and 0 < height <= 720
        and channels in (3, 4),
        "bounded RGB/RGBA rows",
    )
    row_bytes = width * channels
    stride = row_bytes + 1
    require(len(raster) == stride * height, "exact scanline length")
    prior = bytearray(row_bytes)
    live = 0
    minimum = 255
    maximum = 0
    for start in range(0, len(raster), stride):
        filt = raster[start]
        row = bytearray(raster[start + 1 : start + stride])
        require(filt <= 4, "invalid PNG filter")
        if filt == 1:
            for i in range(channels, row_bytes):
                row[i] = (row[i] + row[i - channels]) & 255
        elif filt == 2:
            for i in range(row_bytes):
                row[i] = (row[i] + prior[i]) & 255
        elif filt == 3:
            for i in range(row_bytes):
                left = row[i - channels] if i >= channels else 0
                row[i] = (row[i] + ((left + prior[i]) // 2)) & 255
        elif filt == 4:
            for i in range(row_bytes):
                left = row[i - channels] if i >= channels else 0
                up = prior[i]
                corner = prior[i - channels] if i >= channels else 0
                pred = left + up - corner
                pa, pb, pc = abs(pred - left), abs(pred - up), abs(pred - corner)
                x = left if pa <= pb and pa <= pc else up if pb <= pc else corner
                row[i] = (row[i] + x) & 255
        for red, green, blue in zip(row[0::channels], row[1::channels], row[2::channels]):
            luma = (54 * red + 183 * green + 19 * blue) // 256
            if luma > 8:
                live += 1
            if luma < minimum:
                minimum = luma
            if luma > maximum:
                maximum = luma
        prior = row
    return live, minimum, maximum


def verified_png(path, sha, width=1280, height=720):
    require(match(sha, HEX64), "exact PNG digest")
    data = file_bytes(path, MAX_PNG)
    require(
        digest(data) == sha and data[:8] == bytes.fromhex("89504e470d0a1a0a"),
        "actual PNG bytes or identity mismatch",
    )
    off = 8
    header = False
    palette = False
    transparency = False
    ended = False
    chunks = []
    idat = False
    closed = False
    channels = 0
    count = 0
    while off < len(data):
        count += 1
        require(count <= 4096 and off + 12 <= len(data), "PNG truncated/chunk bound")
        n = struct.unpack_from(">I", data, off)[0]
        kind = data[off + 4 : off + 8]
        end = off + 12 + n
        require(
            end <= len(data) and re.fullmatch(rb"[A-Za-z]{2}[A-Z][A-Za-z]", kind),
            "PNG chunk length/type",
        )
        body = data[off + 8 : off + 8 + n]
        crc = struct.unpack_from(">I", data, off + 8 + n)[0]
        require(
            (zlib.crc32(kind + body) & 0xFFFFFFFF) == crc
            and not ended
            and (header or kind == b"IHDR"),
            "PNG CRC/order",
        )
        if kind == b"IHDR":
            require(not header and n == 13, "PNG unique IHDR")
            w, h, depth, color, c, f, i = struct.unpack(">IIBBBBB", body)
            require(
                (w, h) == (width, height) and depth == 8 and color in (2, 6) and c == f == i == 0,
                "exact native PNG raster",
            )
            channels = 3 if color == 2 else 4
            header = True
        elif kind == b"PLTE":
            require(not idat and not palette and 0 < n <= 768 and n % 3 == 0, "PNG palette")
            palette = True
        elif kind == b"tRNS":
            require(not idat and not transparency and channels == 3 and n == 6, "PNG transparency")
            require(all(v < 256 for v in struct.unpack(">HHH", body)), "PNG transparency samples")
            transparency = True
        elif kind == b"IDAT":
            require(not closed, "nonconsecutive IDAT")
            idat = True
            chunks.append(body)
        elif kind == b"IEND":
            require(idat and n == 0 and end == len(data), "PNG invalid terminal IEND")
            ended = True
        else:
            require(
                kind[0] & 32 and kind not in (b"acTL", b"fcTL", b"fdAT"),
                "PNG critical/animated chunk",
            )
        if idat and kind != b"IDAT":
            closed = True
        off = end
    require(header and idat and ended and any(chunks), "PNG incomplete stream")
    stride = 1 + width * channels
    expected = stride * height
    try:
        z = zlib.decompressobj()
        raster = z.decompress(b"".join(chunks), expected + 1)
    except zlib.error as exc:
        raise ValueError("PNG damaged deflate") from exc
    require(
        len(raster) == expected
        and z.eof
        and not z.unused_data
        and not z.unconsumed_tail
        and all(v <= 4 for v in raster[::stride]),
        "PNG invalid decoded scanline stream",
    )
    live, minimum, maximum = raster_luma(raster, width, height, channels)
    require(
        (width, height) == (1280, 720)
        and live >= width * height // 100
        and maximum > minimum
        and maximum - minimum >= 2,
        "PNG native raster quality hold: black or effectively uniform",
    )
    return len(data)


def inspect(
    root, run_id, source, dll_sha256, plan_sha256, process_id, start_token, *, exit_code=None, mode
):
    profile = profile_for(root, run_id, mode)
    if mode == "native_receipt_review":
        require(not (root / "gaming-mode.gate").exists(), "gaming gate; no native evidence hashing")
    require(
        match(plan_sha256, HEX64)
        and match(start_token, HEX32)
        and integer(process_id, 1, 2**32 - 1)
        and (exit_code is None or type(exit_code) is int),
        "explicit lease process and exit identity",
    )
    normal_path(profile, "dir")
    backend = normal_path(profile / "BackendHarness", "dir")
    receipts = normal_path(backend / "receipts", "dir")
    screens = normal_path(backend / "screenshots", "dir")
    plan_bytes = file_bytes(backend / "plan.json", 65536)
    require(digest(plan_bytes) == plan_sha256, "immutable plan hash mismatch")
    plan = parse(plan_bytes)
    require(canonical(plan) == plan_bytes, "exact canonical plan bytes")
    actions = validate_plan(plan, profile, run_id, source, dll_sha256)
    files = {p.name: p for p in receipts.iterdir()}
    allowed = {a["id"] + ".json" for a in actions}
    extras = set(files) - allowed
    observed = []
    last = -1
    stopped = False
    missing = False
    screen_names = set()
    next_action = None
    require(len(extras) <= 1, "unexpected receipt artifacts")
    for a in actions:
        name = a["id"] + ".json"
        if name not in files:
            missing = True
            if next_action is None:
                next_action = a
            continue
        require(not missing and not stopped, "out-of-order receipt or receipt after termination")
        b = file_bytes(files[name], 65536)
        q = parse(b)
        exact(
            q,
            (
                "schema",
                "run_id",
                "source",
                "dll_sha256",
                "plan_sha256",
                "process_id",
                "start_token",
                "action_id",
                "kind",
                "duration_ms",
                "status",
                "state",
                "screenshot",
            ),
            "exact action receipt fields",
        )
        require(
            q["schema"] == RECEIPT_SCHEMA
            and q["run_id"] == run_id
            and q["source"] == source
            and q["dll_sha256"] == dll_sha256
            and q["plan_sha256"] == plan_sha256
            and type(q["process_id"]) is int
            and q["process_id"] == process_id
            and q["start_token"] == start_token
            and q["action_id"] == a["id"]
            and q["kind"] == a["kind"],
            "receipt identity/action binding",
        )
        status = q["status"]
        require(
            type(status) is str and status in STATUS and integer(q["duration_ms"], 0, MAX_PLAN_MS),
            "receipt status/duration",
        )
        require(
            status != "pass" or q["duration_ms"] <= a["timeout_ms"],
            "successful action exceeded timeout",
        )
        valid_state(q["state"])
        frame = q["state"]["frame"]
        require(frame >= last, "nonmonotonic native frame")
        last = frame
        if a["kind"] == "wait_ready" and status == "pass":
            require(q["state"]["ready"], "ready action claims pass without readiness")
        shot = q["screenshot"]
        if a["kind"] == "screenshot" and status == "pass":
            exact(shot, ("name", "sha256", "width", "height"), "exact screenshot receipt")
            slug = a["args"]["name"]
            require(
                shot["name"] == slug
                and type(shot["width"]) is int
                and shot["width"] == 1280
                and type(shot["height"]) is int
                and shot["height"] == 720,
                "exact screenshot identity/dimensions",
            )
            verified_png(screens / (slug + ".png"), shot["sha256"])
            screen_names.add(slug + ".png")
        else:
            require(shot is None, "unexpected image on non-screenshot/failed action")
        previous = observed[-1]["state"] if observed else None
        delta = None
        if (
            a["kind"] == "move"
            and previous
            and previous["world"] == q["state"]["world"]
            and previous["position_cm"] is not None
            and q["state"]["position_cm"] is not None
        ):
            delta = math.dist(previous["position_cm"], q["state"]["position_cm"])
        observed.append(
            dict(
                action_id=a["id"],
                kind=a["kind"],
                status=status,
                receipt_sha256=digest(b),
                state=q["state"],
                screenshot=shot,
                duration_ms=q["duration_ms"],
                observed_move_delta_cm=delta,
            )
        )
        stopped = status != "pass"
    # Native may atomically publish an image before its corresponding receipt.
    # During a live poll or verified interruption only the next action's pending
    # file/PNG is tolerated, never read or counted as verified evidence.
    if extras:
        require(
            (exit_code is None or exit_code in (75, 124))
            and not stopped
            and next_action is not None
            and extras == {next_action["id"] + ".json.pending"},
            "unexpected/non-atomic receipt artifact",
        )
        normal_path(files[next(iter(extras))], "file")
    present = {p.name: p for p in screens.iterdir()}
    unattested = set(present) - screen_names
    if unattested:
        require(
            (exit_code is None or exit_code in (75, 124))
            and not stopped
            and next_action is not None
            and next_action["kind"] == "screenshot"
            and unattested == {next_action["args"]["name"] + ".png"},
            "unexpected/unattested screenshot artifact",
        )
        normal_path(present[next(iter(unattested))], "file")
    require(screen_names <= set(present), "missing attested screenshot artifact")
    require(
        sum(x["duration_ms"] for x in observed) <= plan["max_duration_ms"],
        "actual actions exceeded run budget",
    )
    if exit_code in (75, 124) or any(x["status"] == "interrupted" for x in observed):
        outcome = "interrupted"
    elif exit_code is None:
        outcome = "pending"
    elif any(x["status"] == "fail" for x in observed) or exit_code != 0:
        outcome = "fail"
    elif len(observed) != len(actions):
        outcome = "incomplete"
    else:
        outcome = "pass"
    return dict(
        schema="foundry-gameplay-host-review/v1",
        mode=mode,
        outcome=outcome,
        run_id=run_id,
        source=source,
        dll_sha256=dll_sha256,
        plan_sha256=plan_sha256,
        process_id=process_id,
        start_token=start_token,
        actual_exit=exit_code,
        receipts=observed,
        native_execution_verified=False,
        visual_acceptance=False,
        publication_authority=False,
    )
