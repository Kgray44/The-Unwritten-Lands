"""O11.9 synthetic retired meadow metadata replay. No engine payloads or savings.

One immutable byte is one ordered synthetic record ID charged 128 hypothetical
bytes. Only the metadata is stored. These charges exclude live stock, Python
objects, shared assets, uploads and any actual CPU or GPU allocations.
"""
from dataclasses import dataclass
from hashlib import sha256
import json

from . import MeadowForecast as M
from . import MeadowReplay as R
from Tools.Performance.Governor.Pressure import LocalPressure, byte_count


CAP = M.MAX_WARM * M.RESERVE
RECORD = 128
# Illustrative revision IDs for recipe, grid, stone clearance, grass settings,
# asset/material and owner edits. No identity inferred from tile coordinates.
REVISIONS = (5, 1, 1, 1, 1, 1)


@dataclass(frozen=True)
class Payload:
    epoch: int
    key: M.Key
    dependencies: tuple[int, ...]
    ordered: bytes

    def __post_init__(self):
        if (not byte_count(self.epoch) or type(self.key) is not tuple or len(self.key) != 2
                or any(type(x) is not int or not -(1 << 31) <= x < (1 << 31) for x in self.key)
                or type(self.dependencies) is not tuple or len(self.dependencies) != len(REVISIONS)
                or not all(byte_count(x) and x for x in self.dependencies)
                or type(self.ordered) is not bytes or len(self.ordered) > 1024):
            raise ValueError("Incomplete or mutable synthetic payload identity")

    @property
    def size(self):
        return RECORD * len(self.ordered)


class Warm:
    """FIFO of exclusively retired synthetic records, never active representations."""
    def __init__(self, cap=CAP):
        if not byte_count(cap) or cap > CAP:
            raise ValueError("Invalid warm byte ceiling")
        self.cap = cap
        self.pool = {}
        self.epoch = self.now = None
        self.used = self.peak = self.peak_slots = 0
        self.admitted_bytes = self.discarded_bytes = 0
        self.evicted = self.expired = self.invalidated = self.refused = 0
        self.reused = self.fallback = self.reused_bytes = 0
        self.enabled = False

    def _remove(self, key):
        payload, _ = self.pool.pop(key)
        self.used -= payload.size
        return payload

    def begin(self, pose, pressure):
        if (not byte_count(pose.t) or not byte_count(pose.epoch)
                or (self.now is not None and (pose.t <= self.now or pose.epoch < self.epoch))):
            raise ValueError("Require advancing time and nondecreasing world epoch")
        self.enabled = type(pressure) is str and pressure == "normal"
        for key, (_, expiry) in tuple(self.pool.items()):
            if pose.epoch != self.epoch or not self.enabled:
                self.discarded_bytes += self._remove(key).size
                self.invalidated += 1
            elif pose.t > expiry:  # inclusive at the existing Shadow TTL
                self.discarded_bytes += self._remove(key).size
                self.expired += 1
        self.epoch, self.now = pose.epoch, pose.t

    def retain(self, payload):
        """Only for stock retirements. Unavailable metadata cannot earn reuse."""
        if (not self.enabled or type(payload) is not Payload or payload.epoch != self.epoch
                or not 0 < payload.size <= self.cap):
            self.refused += 1
            return
        if payload.key in self.pool:
            raise ValueError("Duplicate retirement")
        while len(self.pool) >= M.MAX_WARM or self.used + payload.size > self.cap:
            self.discarded_bytes += self._remove(next(iter(self.pool))).size
            self.evicted += 1
        self.pool[payload.key] = (payload, self.now + M.TTL)
        self.used += payload.size
        self.admitted_bytes += payload.size
        self.peak = max(self.peak, self.used)
        self.peak_slots = max(self.peak_slots, len(self.pool))

    def demand(self, key, expected):
        # One result per stock addition. Unknown/mismatched metadata always
        # consumes the old candidate and leaves the original addition intact.
        prior = self._remove(key) if key in self.pool else None
        if prior is not None and type(expected) is Payload and prior == expected:
            self.reused += 1
            self.reused_bytes += prior.size
        else:
            if prior is not None:
                self.invalidated += 1
                self.discarded_bytes += prior.size
            self.fallback += 1


def fixture(epoch, key, variable):
    """Seven illustrative size classes, 16..112 KiB in 16 KiB increments.

    Mirror keys across the B05 travel axis receive complementary sizes.
    This keeps total retired bytes equal on that symmetric route without
    looking ahead at which keys the stock path will admit or reuse.
    """
    x, y = key
    seed = (x * 73856093) ^ (max(y, -1-y) * 19349663)
    deviation = 16384 * (seed % 7 - 3) if variable else 0
    size = M.RESERVE + (deviation if y >= 0 else -deviation)
    order = bytes((seed + i) % 256 for i in range(256))
    return Payload(epoch, key, REVISIONS, (order * 4)[:size // RECORD])


def switchbacks(*, variable=True, cap=CAP, pressure="unknown"):
    """Same fixed-cost Stock and B05 poses as MeadowReplay, no prediction."""
    warm = Warm(cap)
    poses = iter(R.b05())
    first = next(poses)
    stock = M.Stock(first, 4800, R.COSTS)
    warm.begin(first, pressure)
    # Mirror only the baseline audit serialization. The observer receives the
    # delta after Stock.tick and never influences the stock queue or live set.
    audit = sha256(repr((first, sorted(stock.live))).encode("ascii"))
    added = retired = 0
    for frame, pose in enumerate(poses, 1):
        if frame >= M.MAX_FRAMES:
            raise ValueError("Split long replays")
        delta = stock.tick(pose)
        audit.update(repr((pose, delta, sorted(stock.live))).encode("ascii"))
        warm.begin(pose, pressure)
        for key in delta.added:
            warm.demand(key, fixture(pose.epoch, key, variable))
        for key in delta.retired:
            warm.retain(fixture(pose.epoch, key, variable))
        added += len(delta.added)
        retired += len(delta.retired)
        if warm.pool.keys() & stock.live or warm.used > cap or len(warm.pool) > M.MAX_WARM:
            raise RuntimeError("Retirement or reservation bound violated")
    return dict(synthetic=True, variable=variable, pressure=pressure, cap_bytes=cap,
                added=added, retired=retired, key_trace=audit.hexdigest(),
                warm_hits=warm.reused, fallback=warm.fallback, reused_bytes=warm.reused_bytes,
                evicted=warm.evicted, expired=warm.expired, invalidated=warm.invalidated,
                refused=warm.refused, remaining=len(warm.pool),
                admitted_bytes=warm.admitted_bytes, discarded_bytes=warm.discarded_bytes,
                remaining_bytes=warm.used,
                peak_bytes=warm.peak, peak_slots=warm.peak_slots)


def compare():
    R.verify_sources()
    baseline = R.replay(R.b05(), radius=4800, predict=False)
    for variable, cap, usage in ((False, CAP, 60), (True, CAP, 60),
                                 (True, CAP//2, 60), (True, CAP, 85)):
        # Independent constant synthetic conditions, never observed device loads.
        pressure = LocalPressure().sample(0, usage, 100)
        result = switchbacks(variable=variable, cap=cap, pressure=pressure)
        fields = ["key_trace", "added", "retired"]
        if not variable:
            fields += ["warm_hits", "fallback", "evicted", "expired", "peak_slots"]
        if any(result[k] != baseline[k] for k in fields):
            raise RuntimeError("Recheck fixed-slot and stock identity")
        if pressure == "normal" and result["admitted_bytes"] != baseline["retired"] * M.RESERVE:
            raise RuntimeError("Comparison requires equal cumulative admitted bytes")
        yield result


if __name__ == "__main__":
    for record in compare():
        print(json.dumps(record, sort_keys=True))
