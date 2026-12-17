"""Validate the optional fixed-camera 066 observer against stock wet-contact logs."""
import math

from .RainFrames import stats


ARMS = ("zero", "hidden", "visible")
FIELDS = ("Arm", "Due", "Issued", "Probes", "Hits", "Slots", "Before", "Expired", "Evicted",
          "After", "Eligible", "Submitted", "Rate", "LoopMs")
PREFIX = "GenesisSurface"
COLUMNS = tuple(PREFIX+k for k in FIELDS)


def require(ok):
    if not ok:
        raise ValueError("Inconsistent water demand evidence")


def observations(header, rows, arm):
    require(arm in ARMS and 10 < len(rows) <= 3000)
    require(sorted(k for k in header if k.lower().startswith(PREFIX.lower())) == sorted(COLUMNS))
    require(header.count("GenesisRainPrepareMs") == 1)
    indices = [header.index(k) for k in (*COLUMNS, "GenesisRainPrepareMs")]
    previous = None
    for row in rows:
        require(len(row) > max(indices))
        values = [float(row[i]) for i in indices]
        require(all(math.isfinite(v) and 0 <= v < 1e8 for v in values))
        require(all(v.is_integer() for v in values[:-2]))
        mode, due, issued, probes, hits, slots, before, expired, evicted, after, eligible, drawn, rate = (
            int(v) for v in values[:-2])
        loop, prep = values[-2:]
        require(prep > 0 and loop <= prep+.00011)
        require(mode == ARMS.index(arm)+1 and rate == (0 if arm == "zero" else 108))
        # 108 * .25 plus a fractional credit can round up to 28 in float32.
        require(due <= 28 and issued == min(4, due) and hits <= probes <= issued)
        require(max(before, slots) <= 32 and (previous is None or before == previous))
        spawned = before+2*hits
        if probes:
            require(before+2 <= slots and spawned <= slots)
        if probes < issued:
            require(spawned+2 > slots)
        # The reverse pass evicts beyond the prefix unless already expired.
        # A new fragment cannot expire in its birth update (age <= .025).
        require(expired+evicted <= before and evicted <= max(0, before-slots))
        require(after == spawned-expired-evicted and eligible <= after <= slots)
        require(drawn == (eligible if arm == "visible" else 0))
        require(arm != "zero" or due == before == 0)
        previous = after
        yield dict(due=due, issued=issued, cap_loss=due-issued, slot_loss=issued-probes,
                   probes=probes, hits=hits, rejected=probes-hits, slots=slots,
                   spawned_peak=spawned, expired=expired, evicted=evicted, after=after,
                   eligible=eligible, submitted=drawn, loop_ms=loop)


def analyze(header, rows, arm, water):
    """Parent has checked route, log closure, capture ID, role and cumulative report sequence."""
    require(water and set(water) == {"standalone"})
    samples = list(observations(header, rows, arm))
    anchors = water["standalone"]["checkpoints"]
    require(len(anchors) >= 2)
    for a in anchors:
        require(0 <= a["raw"] < len(samples) and samples[a["raw"]]["spawned_peak"] <= a["peak_beads"])
        require(arm != "zero" or a["probes"] == 0)
    for left, right in zip(anchors, anchors[1:]):
        # A cumulative sample includes its own update. Exclude the left edge.
        enclosed = samples[left["raw"]+1:right["raw"]+1]
        require(len(enclosed) == right["frames"]-left["frames"] > 0)
        require(sum(v["probes"] for v in enclosed) == right["probes"]-left["probes"])
        require(sum(v["hits"] for v in enclosed) == sum(right[k]-left[k] for k in ("creek", "ocean")))
        require(max(left["peak_beads"], max(v["spawned_peak"] for v in enclosed)) == right["peak_beads"])
    keep = samples[5:-5]
    totals = {k: sum(v[k] for v in keep) for k in (
        "due", "issued", "cap_loss", "slot_loss", "probes", "hits", "rejected", "expired",
        "evicted", "eligible", "submitted")}
    return dict(arm=arm, retained=len(keep), totals=totals, checked_intervals=len(anchors)-1,
                capped_updates=sum(v["cap_loss"] > 0 for v in keep),
                slot_blocked_updates=sum(v["slot_loss"] > 0 for v in keep),
                per_update={k: stats([v[k] for v in keep]) for k in (
                    "slots", "after", "probes", "eligible", "submitted", "loop_ms")})
