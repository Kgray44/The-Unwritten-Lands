"""070 offline meadow admission replay and speculative preparation ledger.

No placement, engine calls, assets or writes. The ledger never feeds the stock
scheduler. Distances are centimetres, angles radians, time integer microseconds.
"""
from dataclasses import dataclass
from math import atan2, ceil, cos, floor, hypot, isfinite, sin, sqrt

TILE = 1200
MAX_LIVE = 176  # TileBudget.h bound for the largest legal retention disk
HORIZON = 600_000
TTL = 6_500_000
RESERVE = 64 * 1024  # hypothetical payload slot, not measured allocation
MAX_COLD, MAX_WARM = 8, 24
MAX_FRAMES = 3600
Key = tuple[int, int]


@dataclass(frozen=True)
class Pose:
    t: int
    x: float
    y: float
    yaw: float
    cut: bool = False
    epoch: int = 0

    def __post_init__(self):
        if (type(self.t) is not int or self.t < 0 or type(self.epoch) is not int or
                self.epoch < 0 or not all(isfinite(a) and abs(a) <= 1e9 for a in (self.x, self.y, self.yaw))):
            raise ValueError("Invalid meadow sample")

    def relative(self, key):
        x, y = (key[0]+.5)*TILE-self.x, (key[1]+.5)*TILE-self.y
        return sqrt(x*x+y*y), x*cos(self.yaw)+y*sin(self.yaw)


def keys(pose, distance):
    i, j = floor(pose.x/TILE), floor(pose.y/TILE)
    n = ceil(distance/TILE)
    for y in range(j-n, j+n+1):
        for x in range(i-n, i+n+1):
            yield x, y


def desired(pose, radius):
    """Meadow.cpp admission and priority. Match MeadowReplay.h's XY tie break."""
    result = []
    for key in keys(pose, radius+900):
        d, ahead = pose.relative(key)
        if d <= radius+900 and (d <= 2750 or ahead >= -.15*d):
            result.append((d-.46*ahead, key))
    return [key for _, key in sorted(result)]


@dataclass(frozen=True)
class Delta:
    added: tuple[Key, ...] = ()
    retired: tuple[Key, ...] = ()
    waiting: tuple[Key, ...] = ()
    elapsed: int = 0


class Stock:
    """Measured clock replaced by O02's fixed scan/add/retire assumptions."""

    def __init__(self, initial, radius, costs):
        if not 2000 <= radius <= 6200 or len(costs) != 3 or any(type(c) is not int or c < 0 for c in costs):
            raise ValueError("Invalid range or costs")
        self.radius, self.costs = radius, costs
        self.checked = initial
        self.live = set(desired(initial, radius))  # start fully settled
        self.settled = True

    def tick(self, pose):
        prev = self.checked
        if pose.epoch != prev.epoch:
            raise ValueError("New world requires fresh stock")
        if (self.settled and (pose.x-prev.x)**2+(pose.y-prev.y)**2 < 10000 and
                (cos(pose.yaw)-cos(prev.yaw))**2+(sin(pose.yaw)-sin(prev.yaw))**2 < .008):
            return Delta()
        self.checked = pose
        leaving = []
        for key in sorted(self.live):
            d, ahead = pose.relative(key)
            if d > self.radius+1900 or (d >= 3700 and ahead <= -.58*d):
                leaving.append(key)
        self.live.difference_update(leaving)
        pending = [k for k in desired(pose, self.radius) if k not in self.live]
        scan, add, retire = self.costs
        elapsed = scan+retire*len(leaving)
        count = 0
        for key in pending:
            self.live.add(key)
            count += 1
            elapsed += add
            if count >= 4 or elapsed > 1500:  # after work, including the first
                break
        self.settled = count == len(pending)
        if len(self.live) > MAX_LIVE:
            raise RuntimeError("Stock retention bound broken")
        return Delta(tuple(pending[:count]), tuple(leaving), tuple(pending[count:]), elapsed)


def forecast(prev, now, radius):
    """Return ranked possible future admissions, or None if history is unusable.

    Planar analogue of FForecast::Predict using yaw's shortest arc. Use the
    forecast only for optional positive requests, never for culling. A full
    matrix, terrain and deformation bounds are a separate live requirement.
    """
    dt = (now.t-prev.t)*1e-6
    if dt <= 0:
        raise ValueError("Samples must advance")
    if now.cut or prev.epoch != now.epoch or not .0001 <= dt <= .25:
        return None
    angle = atan2(sin(now.yaw-prev.yaw), cos(now.yaw-prev.yaw))
    vx, vy = (now.x-prev.x)/dt, (now.y-prev.y)/dt
    seconds = HORIZON*1e-6
    sweep = abs(angle)/dt*seconds+.035
    travel = (hypot(vx, vy)+.5*400*seconds)*seconds+50
    if abs(angle) > 1.57 or sweep > 1.57 or travel > 25600:
        return None
    # Rank a few times along the signed sweep. The translation envelope
    # bounds possible demand. No look ahead into later input samples.
    ranked = {}
    for us in (200_000, 400_000, HORIZON):
        t = us*1e-6
        q = Pose(now.t+us, now.x+vx*t, now.y+vy*t, now.yaw+angle*t/dt)
        for key in desired(q, radius):
            if now.relative(key)[0] <= radius+900+travel:
                ranked.setdefault(key, us)
    return ranked


@dataclass
class Job:
    issued: int
    ready: int
    cancelled: bool = False


class Shadow:
    """Separate pools for immutable retired payloads and speculative jobs.

    Slots simulate an upper reservation. A real implementation must validate
    actual payload bytes, references and upload readiness independently.
    """

    def __init__(self, latency, warm=True, predict=True):
        if type(latency) is not int or not 0 < latency <= 5_000_000:
            raise ValueError("Invalid assumed readiness latency")
        self.latency = latency
        self.warm = warm
        self.predict = predict
        self.pool = {}
        self.jobs = {}
        self.credits = 0
        self.hits = self.reused = self.issued = self.late = self.cancelled = 0
        self.invalid = self.expired = self.evicted = self.peak = self.peak_jobs = 0

    def update(self, prev, now, stock, delta):
        if now.t <= prev.t:
            raise ValueError("Samples must advance")
        candidates = forecast(prev, now, stock.radius) if self.predict else {}
        if candidates is None:
            self.invalid += 1
        if now.epoch != prev.epoch:
            self.pool.clear()
        for key, expiry in tuple(self.pool.items()):
            if now.t > expiry:
                del self.pool[key]
                self.expired += 1
        for key, job in tuple(self.jobs.items()):
            if not job.cancelled and (candidates is None or now.t-job.issued > HORIZON):
                self.cancelled += 1
                job.cancelled = True
            # Even invalidated work occupies its slot until completion.
            if job.cancelled and job.ready <= now.t:
                del self.jobs[key]

        # The deadline is the stock AddMeadowTile call, not a rendered frame.
        # On a miss, original synchronous work proceeds with no dependency.
        for key in delta.added:
            if self.pool.pop(key, None) is not None:
                self.reused += 1
            job = self.jobs.get(key)
            if job and not job.cancelled:
                if job.ready <= now.t:
                    self.hits += 1
                    del self.jobs[key]
                else:
                    self.late += 1
                    job.cancelled = True
        if self.warm and now.epoch == prev.epoch:
            for key in delta.retired:
                if len(self.pool) == MAX_WARM:
                    del self.pool[next(iter(self.pool))]  # oldest retirement
                    self.evicted += 1
                self.pool[key] = now.t+TTL

        self.credits = min(100_000, self.credits+now.t-prev.t)
        if candidates is not None:
            for key in candidates:
                if len(self.jobs) >= MAX_COLD or self.credits < 50_000:
                    break
                if key in stock.live or key in delta.waiting or key in self.pool or key in self.jobs:
                    continue
                self.jobs[key] = Job(now.t, now.t+self.latency)
                self.issued += 1
                self.credits -= 50_000
        self.peak_jobs = max(self.peak_jobs, len(self.jobs))
        self.peak = max(self.peak, len(self.pool)+len(self.jobs))
