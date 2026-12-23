"""Bind GT work and array capacities to an independent 60 Hz TurnTrack census.

Never infer a resident GPU allocation, HISM tree completion or avoided work
from GT durations and array sizes. The optional trial runs stock placement.
"""
from hashlib import sha256
from math import ceil
import struct

from . import RetiredWork
from .TurnSurvey import LEG, TOTAL


DURATIONS = ("update", "retire", "place", "setup", "reg", "submit")
FIELDS = set("seq frame game wall_us stride instance scan live destroyed added removed".split()) | set(DURATIONS)


def require(ok):
    if not ok:
        raise ValueError("Missing or inconsistent native sprint work")


def integer(value, low, high):
    require(type(value) is int and low <= value <= high)
    return value


def tick_at(seconds):
    require(type(seconds) in (int, float) and 0 < seconds < 60)
    t = seconds*60
    require(abs(t-round(t)) < .02)
    return round(t)


def decode(record, live):
    additions, removals = record["added"], record["removed"]
    require(type(additions) is list and len(additions) <= 4 and type(removals) is list and len(removals) <= 176)
    stride = integer(record["stride"], 1, 256)
    instance = integer(record["instance"], 1, 256)
    require(stride == 96 and instance == 128)  # reviewed Win64 Development Editor ABI
    for k in DURATIONS:
        integer(record[k], 0, 60_000_000_000)
    require(sum(record[k] for k in DURATIONS[1:]) <= record["update"]+3)
    scan = integer(record["scan"], 0, 1)
    require(scan or not (additions or removals))
    removed = tuple(integer(v, 1, 10201) for v in removals)
    require(len(set(removed)) == len(removed) and all(k in live for k in removed))
    require((removed or record["retire"] == 0)
            and integer(record["destroyed"], 0, len(removed)) == sum(bool(live[k][0]) for k in removed))
    delta = [-k for k in removed if live.pop(k)[0]]
    added = []
    for entry in additions:
        require(type(entry) is list and len(entry) == 6)
        key, count, capacity, charge, destination, place = entry
        require(integer(key, 1, 10201) not in live and key not in removed)
        integer(count, 0, 1440)
        integer(capacity, max(144, count), 4096)
        require(integer(charge, 1, 1 << 20) == capacity*stride)
        integer(destination, count*instance, 4096*instance if count else 0)
        require(destination % instance == 0)
        integer(place, 0, record["update"])
        added.append((key, count, charge, place))
        if count:
            delta.append(key)
        live[key] = (count, destination)
    require(abs(sum(item[3] for item in added)-record["place"]) <= len(added)
            and (added or record["place"] == 0)
            and (any(v > 0 for v in delta) or record["setup"] == record["reg"] == record["submit"] == 0)
            and integer(record["live"], 0, 176) == len(live))
    return removed, tuple(added), sorted(delta)


def stats(series):
    return dict(sum_ns=sum(series), peak_ns=max(series), p95_ns=sorted(series)[ceil(.95*len(series))-1])


class PlacementProof:
    """Verify the coverage and order of native comparisons without exporting transforms."""

    def __init__(self):
        self.first = {}
        self.stored = self.exact = self.bare = self.plants = 0

    def check(self, codes, added, measured):
        require(type(codes) is list and len(codes) == len(added))
        for pair, (key, count, _, _) in zip(codes, added):
            require(type(pair) is list and len(pair) == 2 and integer(pair[0], 1, 10201) == key)
            # FTurnProof reports first=1, exact=2. A change, invalid sample or
            # storage exhaustion makes this entire receipt ineligible.
            code = integer(pair[1], 1, 2)
            if key not in self.first:
                require(code == 1 and self.stored+count <= 65536)
                self.stored += count
                self.first[key] = count
            else:
                require(code == 2 and self.first[key] == count)
                if measured:
                    self.exact += bool(count)
                    self.bare += not count
                    self.plants += count

    def summary(self, census):
        require(self.exact == census["returns"] > 0 and self.plants == census["return_plants"])
        return dict(reference="first local submission for each key in this walk", exact_returns=self.exact,
                    exact_plants=self.plants, bare_returns=self.bare, same_seed_and_order=True,
                    same_translation_rotation_scale_bits=True, performance_comparison=False)


def analyze(native, start_seconds, samples, digest, census, release, proof=False, demand=False,
            editor_gaps=None, *, edge=False):
    """Check every recorded transition. No matching at the nearest update."""
    require(type(proof) is bool)
    placement = PlacementProof() if proof else None
    fields = FIELDS | {"proof"} if proof else FIELDS
    require(type(demand) is bool and not (demand and proof))
    require(type(edge) is bool and (not edge or demand))
    if demand:
        from .TurnDemand import Demand
        observer = Demand(edge)
        fields = fields | {"demand"}
    first = tick_at(start_seconds)
    require(len(samples) == TOTAL+1 and 0 < len(native) <= 320)
    live, seen, updates = {}, {}, []
    last_tick = last_frame = last_wall = first_wall = 0
    observed = {}
    opening = None
    peak_destination = peak_input = max_plants = 0
    used = capacity = bare = returned = returned_plants = 0
    for i, (phase, record) in enumerate(native, 1):
        require(set(record) == fields and integer(record["seq"], 1, 320) == i)
        frame = integer(record["frame"], last_frame+1, 2**63-1)
        wall = integer(record["wall_us"], last_wall+1, 2**63-1)
        tick = tick_at(record["game"])
        require(1 <= tick-last_tick <= 7)
        if i == 1:
            first_wall = wall
        else:
            # Engine frames can advance without advancing the standalone PIE world.
            # Only the Core integration reader correlates frame IDs against the
            # engine log prefix. Never infer missing game ticks or shift a key.
            extra = (frame-last_frame)-(tick-last_tick)
            if editor_gaps is not None and extra > 0:
                require(extra <= 3 and sum(editor_gaps)+extra <= 6)
                editor_gaps.append(extra)
            else:
                require(extra == 0)
        require(wall-first_wall <= 120_000_000)
        last_frame, last_wall, last_tick = frame, wall, tick
        t = tick-first
        if t <= 0:
            require(phase == 0)
        elif t <= TOTAL:
            require(phase == 1+(t-1)//LEG)
        else:
            require((phase == 6 and t <= TOTAL+release) or (phase == 7 and TOTAL+release < t <= TOTAL+release+6))

        removed, added, delta = decode(record, live)
        if proof:
            placement.check(record["proof"], added, 0 < t <= TOTAL)
        if demand:
            observer.observe(record, live, removed, added, t, samples)
        if t > TOTAL:
            continue  # validate release updates, never add them to the walk
        normalized = dict(tick=tick, elapsed_us=wall-first_wall, removed=removed, added=added,
                          **{k:record[k] for k in (*DURATIONS, "scan", "destroyed")})
        updates.append(normalized)
        peak_destination = max(peak_destination, sum(value[1] for value in live.values()))
        if t <= 0:
            require(not removed)
            opening = {k:v[0] for k,v in live.items() if v[0]}
        else:
            require(opening and delta == samples[t][-1])
            observed[t] = {k:n for k,n,_,_ in added if n}
        for key, count, charge, ns in added:
            if count:
                max_plants = max(max_plants, count)
            if t > 0:
                peak_input = max(peak_input, charge)
                used += count*record["stride"]
                capacity += charge
                bare += charge if count == 0 else 0
                if count and key in seen:
                    returned += ns
                    returned_plants += count
            if key in seen:
                require(seen[key] == count)
            seen[key] = count

    require(opening and sorted(opening) == samples[0][-1] and updates[-1]["tick"] >= first+TOTAL-6)
    observed[0] = opening
    check = sha256()
    for t, sample in enumerate(samples):
        require(t in observed or not sample[-1])
        for key, count in sorted(observed.get(t, {}).items()):
            check.update(struct.pack("<III", t, key, count))
    require(check.hexdigest() == digest and max_plants == census["max_plants"]
            and returned_plants == census["return_plants"])
    measured = [r for r in updates if r["tick"] > first]
    memory = RetiredWork.replay(updates, first)
    require(memory["populated_arrivals"] == census["added"] and memory["populated_returns"] == census["returns"]
            and sum(r["destroyed"] for r in measured) == census["removed"])
    if proof:
        return placement.summary(census)
    if demand:
        return observer.report()
    return dict(updates=len(measured), scans=sum(r["scan"] for r in measured),
                stages={k:stats([r[k] for r in measured]) for k in DURATIONS},
                largest_removal_burst=max(len(r["removed"]) for r in measured),
                updates_above_1500us=sum(r["update"] > 1_500_000 for r in measured),
                returned_placement_ns=returned, transform_stride_bytes=native[0][1]["stride"],
                instance_stride_bytes=native[0][1]["instance"], cumulative_input_used_bytes=used,
                cumulative_input_capacity_bytes=capacity, cumulative_bare_capacity_bytes=bare,
                peak_single_input_capacity_bytes=peak_input,
                peak_live_instance_array_capacity_at_submission_bytes=peak_destination,
                retention=memory, renderer_ready=None, gpu_bytes=None, avoided_work_ns=None)
