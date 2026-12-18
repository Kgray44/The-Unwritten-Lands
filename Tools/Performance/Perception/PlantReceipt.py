"""Join ordered placement comparisons with their trimmed stage and key totals."""
import re

from . import StageReceipt

TAG = "GENESIS_TILE_PLANTS"
LINE = re.compile(TAG+r" role=(host|peer) n=(\d{1,4}) exact=(\d{1,5}) changed=(\d{1,5}) "
                  r"missing=(\d{1,5}) oversize=(\d{1,5})")


def require(ok):
    if not ok:
        raise ValueError("Invalid or incomplete paired placement diagnostic")


def verify(text, enabled, bounds, result):
    records = list(re.finditer(TAG+r"[^\r\n]*", text, re.I))
    if not enabled:
        require(not records)
        return
    stages = list(re.finditer(StageReceipt.TAG+r"[^\r\n]*", text, re.I))
    require(len(records) == len(stages) == len(bounds) == 2)
    start = text.index("Capture Stop requested")
    for role, entry, stage, bound in zip(("host", "peer"), records, stages, bounds, strict=True):
        require(start < entry.start() < stage.start() < bound.start())
        start = bound.end()
        m = LINE.fullmatch(entry.group().strip())
        require(m and m[1] == role)
        n, exact, changed, missing, oversize = map(int, m.groups()[1:])
        keys = result[role]["keys"]
        small = exact+changed+missing
        require(n == keys["n"] and small+oversize == keys["same_populated"])
        require(small+161*oversize <= keys["matched_plants"] <= 160*small+1440*oversize)
        count_changed = keys["returned"]-keys["same"]
        # Unknown coverage must survive even alongside a positive comparison.
        state = ("mismatch" if count_changed or changed else
                 "unavailable" if not exact else "partial" if missing or oversize else "observed")
        result[role]["plants"] = dict(exact=exact, changed=changed, missing=missing, oversize=oversize,
                                      bare=keys["same_bare"], count_changed=count_changed, state=state,
                                      reusable=None, visible_equivalence=None, saved_us=None)
