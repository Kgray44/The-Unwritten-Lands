"""Offline 070 weather wake fixture. No replication, tick or world changes.

Times are seconds on one monotone authority clock. Events are trusted,
resolved weather commands. A receiver must obtain its identity, completed
sequence and wake time from authority, independently of the delivered batch.
"""
from dataclasses import dataclass, replace
import math

from Tools.Performance.Motion.RunupClock import f32


# Nominal scripts, not timestamps read from a CSV or a local camera.
HOST = ((0., "tempest", 3), (4.8, "wind", 0.), (7.8, "wind", 2.8))
SKY = tuple((t, "rain", v) for t, v in
            ((2., .52), (5.8, 1.), (12.3, 0.), (12.8, .52), (13.4, 1.), (17.4, 0.)))
MAX_BATCH = 32


def require(ok):
    if not ok:
        raise ValueError("Unusable wake history or interest. Require a fresh authority snapshot.")


def valid_time(value):
    return type(value) in (float, int) and 0 <= value <= 1e12


def smooth(x):
    t = min(1., max(0., x))
    return t*t*(3.-2.*t)


def integral(x):
    # WindRamp.h / SmoothIntegral
    if x <= 0.:
        return 0.
    return x-.5 if x >= 1. else x**3*(1.-.5*x)


@dataclass(frozen=True)
class Ramp:
    start: float
    target: float
    epoch: float = 0.
    seconds: float = 1.

    def at(self, time):
        return self.start + (self.target-self.start)*smooth((time-self.epoch)/self.seconds)

    def rain(self, elapsed):
        age = f32(elapsed/self.seconds)
        blend = smooth((age-.27)/(.94-.27)) if self.target > self.start else smooth(age/.63)
        return f32(self.start + (self.target-self.start)*blend)

    def wet(self, initial, time):
        # CoastRain.h / SurfaceWater. During the front the quadrature grid
        # stays anchored at the command, never at the previous camera sample.
        def advance(wet, intensity, dt):
            supply = intensity/8.
            rate = supply+(1.-intensity)/45.
            balance = supply/rate
            return balance + math.exp(-dt*rate)*(wet-balance)

        age = time-self.epoch
        if age <= 0.:
            return initial
        if self.start == self.target:
            return advance(initial, self.target, age)
        width = self.seconds/64.
        front = min(age, self.seconds)
        wet = initial
        for i in range(64):
            dt = min(width, front-i*width)
            if dt <= 0:
                break
            wet = advance(wet, self.rain(i*width+dt*.5), dt)
        return advance(wet, self.target, age-front)


@dataclass(frozen=True)
class Sample:
    wind: float
    travel: float
    swell: float
    rain: float
    wet: float


@dataclass(frozen=True)
class Weather:
    """Subset of FCoastTransition for the two nominal scripts only."""
    wind: Ramp = Ramp(1., 1.)
    travel: float = 0.
    swell: Ramp = Ramp(1., 1.)
    rain: Ramp = Ramp(0., 0.)
    initial_wet: float = 0.
    end_wet: float = 0.
    face: bool = False

    def at(self, time):
        require(valid_time(time) and time >= max(self.wind.epoch, self.swell.epoch, self.rain.epoch))
        age = time-self.wind.epoch
        travel = (self.travel + age*self.wind.start + (self.wind.target-self.wind.start)
                  * self.wind.seconds * integral(age/self.wind.seconds))
        end = self.rain.epoch+self.rain.seconds
        if time < end:
            wet = self.rain.wet(self.initial_wet, time)
        else:
            wet = Ramp(self.rain.target, self.rain.target, end).wet(self.end_wet, time)
        return Sample(self.wind.at(time), travel, self.swell.at(time),
                      self.rain.rain(time-self.rain.epoch), f32(wet))

    def command(self, time, kind, target):
        s = self.at(time)
        require(valid_time(target))
        if kind == "wind":
            require(self.face and target <= 4.)
            return replace(self, wind=Ramp(s.wind, target, time, 2.), travel=s.travel)
        if kind == "rain":
            require(target <= 1.)
            rain = Ramp(s.rain, f32(target), time, 3.)
        else:
            require(kind == "tempest" and target == 3)
            rain = Ramp(s.rain, 1., time, 8.)
        updated = replace(self, rain=rain, initial_wet=s.wet, end_wet=rain.wet(s.wet, time+rain.seconds))
        if kind == "rain":
            return updated
        return replace(updated, wind=Ramp(s.wind, 2.8, time, .55*8.), travel=s.travel,
                       swell=Ramp(s.swell, 1.88, time, 1.8*8.), face=True)


@dataclass(frozen=True)
class Session:
    epoch: int       # authority world lifetime, changes even for same-seed travel
    slot: int        # authority-assigned connection bit
    generation: int  # changes on reconnect

    def __post_init__(self):
        require(all(type(n) is int for n in (self.epoch, self.slot, self.generation)))
        require(self.epoch > 0 and 0 <= self.slot < 32 and self.generation > 0)


@dataclass(frozen=True)
class Event:
    session: Session
    serial: int
    time: float
    kind: str
    target: float


@dataclass(frozen=True)
class Snapshot:
    session: Session
    through: int = 0
    time: float = 0.
    weather: Weather = Weather()


def wake(snapshot, session, through, time, arrivals):
    """Atomically reconcile a bounded interval or require authoritative repair.

    Duplicate deliveries are idempotent. The caller retains the original
    snapshot on failure and must not release physical work on missing data.
    """
    require(isinstance(session, Session) and snapshot.session == session)
    require(type(through) is int and type(snapshot.through) is int and 0 <= snapshot.through <= through)
    require(through-snapshot.through <= MAX_BATCH and valid_time(time) and valid_time(snapshot.time)
            and time >= snapshot.time)
    events = {}
    for count, e in enumerate(arrivals, 1):
        require(count <= MAX_BATCH and isinstance(e, Event) and e.session == session)
        require(type(e.serial) is int and 0 < e.serial <= through and valid_time(e.time) and e.time <= time)
        require(e.kind in ("wind", "rain", "tempest") and valid_time(e.target))
        if e.serial <= snapshot.through:
            require(e.time <= snapshot.time)
            continue  # committed history is immutable
        require(e.serial not in events or events[e.serial] == e)
        events[e.serial] = e
    require(len(events) == through-snapshot.through)  # detects a lost tail too
    weather = snapshot.weather
    last = snapshot.time
    for serial in range(snapshot.through+1, through+1):
        event = events[serial]
        require(event.time >= last)
        weather = weather.command(event.time, event.kind, event.target)
        last = event.time
    return Snapshot(session, through, time, weather)


def interest(epoch, connections, causal=()):
    """Convert authority-supplied touched region sets to Channels.h masks.

    Inputs are already classified by the server's physical/interaction tests.
    A zero connection mask on a causal region still requires authority.
    """
    require(type(epoch) is int and epoch > 0)
    masks = {}
    used = set()

    def include(regions, mask):
        for index, region in enumerate(regions):
            require(index < 256 and type(region) is tuple and len(region) == 2
                    and all(type(n) is int for n in region))
            masks[region] = masks.get(region, 0) | mask

    include(causal, 0)
    for session, regions in connections:
        require(isinstance(session, Session) and session.epoch == epoch and session.slot not in used)
        used.add(session.slot)
        include(regions, 1 << session.slot)
    return masks
