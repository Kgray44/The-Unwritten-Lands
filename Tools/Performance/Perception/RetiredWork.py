"""Offline model of preserving original populated TArray payloads, once per tile.

Keep the original allocation (including slack) at creation or forgo that
generation. HISM data cannot recover the original ordered transforms. Stock
always runs. The model charges active and retired payloads against one cap,
excluding metadata, transient generation, engine/HISM allocations and GPU
memory. Placement times belong to observations, never modeled savings.
"""
from .MeadowForecast import MAX_LIVE, MAX_WARM, RESERVE, TTL

CAP = MAX_WARM * RESERVE
BUDGETS = (CAP, CAP//2, 0)


def require(condition):
    if not condition:
        raise ValueError("Invalid retired meadow observation")


def integer(value, low, high):
    require(type(value) is int and low <= value <= high)
    return value


class _Payloads:
    """The only payload representation in this simulation is (population, capacity)."""

    def __init__(self, budget):
        self.limit = budget
        self.active, self.retired = {}, {}
        self.current = self.waiting = 0
        self.s = dict(budget_bytes=budget, candidate_hits=0, candidate_plants=0, candidate_placement_ns=0,
                      expired=0, expired_bytes=0, evicted_for_slots=0, evicted_for_budget=0, evicted_bytes=0,
                      mismatched=0, invalidated_bytes=0, refused=0, refused_bytes=0, admitted_bytes=0,
                      peak_active_bytes=0, peak_retired_bytes=0, peak_combined_bytes=0, peak_retired=0)

    def peak(self):
        used = self.current+self.waiting
        require(0 <= self.current <= used <= self.limit and len(self.retired) <= MAX_WARM)
        s = self.s
        s["peak_active_bytes"] = max(s["peak_active_bytes"], self.current)
        s["peak_retired_bytes"] = max(s["peak_retired_bytes"], self.waiting)
        s["peak_combined_bytes"] = max(s["peak_combined_bytes"], used)
        s["peak_retired"] = max(s["peak_retired"], len(self.retired))

    def discard(self, reason):
        # Dict insertion order is the observed retirement order, including ties.
        (count, size), _ = self.retired.pop(next(iter(self.retired)))
        self.waiting -= size
        self.s[reason] += 1
        self.s["expired_bytes" if reason == "expired" else "evicted_bytes"] += size

    def advance(self, now):
        # TTL includes the endpoint. Only observed wall time drives expiry.
        while self.retired and next(iter(self.retired.values()))[1] < now:
            self.discard("expired")

    def retire(self, key, now):
        value = self.active.pop(key, None)
        if value is None:  # bare or could not preserve the original array
            return
        if len(self.retired) == MAX_WARM:
            self.discard("evicted_for_slots")
        self.current -= value[1]
        self.waiting += value[1]
        self.retired[key] = value, now+TTL
        self.peak()

    def arrive(self, key, count, size, ns, measured):
        prior = self.retired.pop(key, None)
        s = self.s
        if prior:
            value, _ = prior
            self.waiting -= value[1]
            if value == (count, size):
                s["candidate_hits"] += 1
                s["candidate_plants"] += count
                s["candidate_placement_ns"] += ns
            else:
                s["mismatched"] += 1
                s["invalidated_bytes"] += value[1]
        if not count:
            return  # bare arrays, including any reserved capacity, are never kept
        if self.current+size > self.limit:
            # Evicting even the whole retired pool could not make this fit.
            if measured:
                s["refused"] += 1
                s["refused_bytes"] += size
            return
        while self.current+self.waiting+size > self.limit:
            self.discard("evicted_for_budget")
        if measured and (not prior or prior[0] != (count, size)):
            s["admitted_bytes"] += size
        self.active[key] = count, size
        self.current += size
        self.peak()

    def finish(self, populated):
        s = self.s
        s.update(fallback=populated-s["candidate_hits"], final_active_bytes=self.current,
                 final_retired_bytes=self.waiting)
        require(s["opening_active_bytes"]+s["admitted_bytes"] ==
                self.current+self.waiting+s["expired_bytes"]+s["evicted_bytes"]+s["invalidated_bytes"])
        return s


def replay(updates, start_tick):
    """Consume normalized verified work, including a removal-free warmup.

    Measure start_tick < tick <= start_tick+1440. Warmup affects opening
    occupancy but earns no arrivals, hits or charged placement time. All
    removals precede additions within the same update. Expiry is evaluated
    at observed updates only, never extrapolated from simulation ticks.
    """
    integer(start_tick, 1, 2**31-1)
    require(type(updates) is list and 1 <= len(updates) <= 320)
    ledgers = [_Payloads(cap) for cap in BUDGETS]
    live, last = {}, {}
    ticks = wall = measured_updates = 0
    bare = populated = placement = removed = returns = mismatches = 0
    requested = peak_required = peak_live = 0
    for row in updates:
        require(type(row) is dict)
        tick = integer(row.get("tick"), ticks+1, start_tick+1440)
        now = integer(row.get("elapsed_us"), wall, 2**63-1)
        if not ticks:
            require(tick <= min(start_tick, 7) and now == 0)
        ticks, wall = tick, now
        leaving, arriving = row.get("removed"), row.get("added")
        require(type(leaving) is tuple and len(leaving) <= MAX_LIVE
                and type(arriving) is tuple and len(arriving) <= 4)
        measured = tick > start_tick
        if measured:
            if not measured_updates:
                for ledger in ledgers:
                    ledger.s.update(opening_active_bytes=ledger.current, opening_preserved=len(ledger.active))
            measured_updates += 1
        else:
            require(not leaving)
        for ledger in ledgers:
            ledger.advance(now)
        for key in leaving:
            integer(key, 1, 10201)
            require(key in live)
            count, size = live.pop(key)
            requested -= size if count else 0
            removed += 1
            for ledger in ledgers:
                ledger.retire(key, now)
        for item in arriving:
            require(type(item) is tuple and len(item) == 4)
            key, count, size, ns = item
            integer(key, 1, 10201)
            integer(count, 0, 1440)
            integer(size, count, 1 << 20)
            integer(ns, 0, 2**63-1)
            require(key not in live and len(live) < MAX_LIVE)
            if measured:
                bare += not count
                if count:
                    populated += 1
                    placement += ns
                    returns += key in last
                mismatches += key in last and last[key] != (count, size)
            last[key] = live[key] = count, size
            requested += size if count else 0
            peak_required = max(peak_required, requested)
            peak_live = max(peak_live, len(live))
            for ledger in ledgers:
                ledger.arrive(key, count, size, ns, measured)
    require(measured_updates > 0)
    return dict(scope="Model only. Same key, population and capacity are candidate matches only.",
                ttl_wall_us=TTL, retired_cap=MAX_WARM, measured_updates=measured_updates,
                populated_arrivals=populated, bare_arrivals=bare, removed=removed, populated_returns=returns,
                shape_changes=mismatches, populated_placement_ns=placement, peak_live=peak_live,
                peak_required_active_bytes=peak_required, models=[ledger.finish(populated) for ledger in ledgers])
