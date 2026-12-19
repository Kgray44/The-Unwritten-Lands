"""Advisory replay for suppressed scans on the checked Windward route.

Keep the recorded state after every update, including bare keys. Evaluate
each skip independently at both plausible camera phases. These estimates
do not change later scans or establish actual admission, costs or visibility.
"""
from math import cos, radians
from . import MeadowForecast as F
from .TurnForecast import decode, require

CAPACITY = 16
RADIUS = 4800


def watch(pose,live,radius=RADIUS):
    """Conservative one-skip envelope. Call only after a settled scan."""
    candidates = set()
    for key in F.keys(pose,radius+900):
        if key in live:
            continue
        d,a = pose.relative(key)
        if d <= radius+1000.001 and (d <= 2850.001 or a+.15*d >= -115.001-.09*d):
            candidates.add(key)
    return candidates


def pose_at(samples,t):
    tick,x,y,yaw,_ = samples[t]
    require(t==tick and t>=0)
    return F.Pose(t,x,y,radians(yaw))


def test_skip(previous,now,live):
    # An omitted eligible tile after a *settled* scan rules out this
    # reconstruction. Do not silently count a different phase as a hit.
    if (set(F.desired(previous,RADIUS))-live or
            (now.x-previous.x)**2+(now.y-previous.y)**2 >= 10000 or
            2-2*cos(now.yaw-previous.yaw) >= .008):
        return None
    keys = watch(previous,live)
    due = set(F.desired(now,RADIUS))-live
    require(due <= keys)
    return len(keys),due


def review(samples,schedule,targets):
    """Cover all four previous/current phase choices at each recorded skip."""
    live = set()
    latest = None
    stats = dict(skips=0,unresolved=0,consistent_pairs=0,peak_watch=0,overflow_skips=0,
                 wake_all=0,wake_some=0,wake_none=0)
    windows = []
    for t,scan,removed,added in schedule:
        if scan:
            for key in removed:
                live.remove(decode(key))
            live.update(decode(k) for k,_ in added)
            latest = t
            continue
        require(not added and not removed)
        if t<=0:
            continue
        stats["skips"] += 1
        possible = []
        if latest is not None and latest>0:
            for a in (latest-1,latest):
                for b in (t-1,t):
                    row = test_skip(pose_at(samples,a),pose_at(samples,b),live)
                    if row is not None:
                        possible.append(row)
        if not possible:
            stats["unresolved"] += 1
            continue
        stats["consistent_pairs"] += len(possible)
        peak = max(n for n,_ in possible)
        stats["peak_watch"] = max(stats["peak_watch"],peak)
        stats["overflow_skips"] += peak>CAPACITY
        flags = [bool(due) or n>CAPACITY for n,due in possible]
        stats["wake_all" if all(flags) else "wake_some" if any(flags) else "wake_none"] += 1
        if t in targets:
            wanted = targets[t]
            require(not live.intersection(wanted))
            counts = [len(wanted.intersection(due)) for _,due in possible]
            windows.append(dict(tick=t,paired=len(wanted),plausible=len(possible),
                                eligible_min=min(counts),eligible_max=max(counts)))
    stats["late_skips"] = windows
    stats["unresolved_late"] = len(targets)-len(windows)
    return stats


def simulate(poses,costs,*,edge,radius=RADIUS):
    """Closed-loop sensitivity. Fixed costs, initially settled, no watcher timing."""
    iterator = iter(poses)
    p = next(iterator)
    state = F.Stock(p,radius,costs)
    watched = watch(p,state.live,radius) if edge else set()
    counts = dict(scans=0,wakes=0,added=0,retired=0,peak_live=len(state.live),
                  missing_updates=0,missing_tile_updates=0,overflows=0)
    previous_tick = p.t
    for p in iterator:
        last = state.checked
        require(p.t>previous_tick and p.epoch==last.epoch)
        previous_tick = p.t
        eligible = set(F.desired(p,radius))
        if (edge and state.settled and (p.x-last.x)**2+(p.y-last.y)**2<10000 and
                2-2*cos(p.yaw-last.yaw)<.008):
            # The full set is a test oracle only. Native checks saved keys.
            require(eligible-state.live <= watched)
            if len(watched)>CAPACITY or eligible.intersection(watched):
                counts["overflows"] += len(watched)>CAPACITY
                counts["wakes"] += 1
                state.settled = False
        change = state.tick(p)
        if state.checked is p:
            counts["scans"] += 1
            if edge and state.settled:
                watched = watch(p,state.live,radius)
        missing = eligible-state.live
        counts["added"] += len(change.added)
        counts["retired"] += len(change.retired)
        counts["peak_live"] = max(counts["peak_live"],len(state.live))
        counts["missing_updates"] += bool(missing)
        counts["missing_tile_updates"] += len(missing)
    return counts


def sensitivity(samples,schedule):
    from .MeadowReplay import COSTS
    ticks = [t for t,*_ in schedule if t>0]
    results = []
    for lag in (0,1):
        poses = [pose_at(samples,0)]
        for t in ticks:
            _,x,y,yaw,_ = samples[t-lag]
            poses.append(F.Pose(t,x,y,radians(yaw)))
        for costs in (COSTS,(50,800,120)):
            results.append(dict(lag=lag,costs_us=costs,
                                stock=simulate(poses,costs,edge=False),
                                edge=simulate(poses,costs,edge=True)))
    return results


def paired(runs,schedules):
    """Only after TurnCrossover.sites has verified all late pairs."""
    from .TurnCompare import lifetimes
    histories = [lifetimes(r["samples"]) for r in runs]
    targets = {}
    for key in histories[0]:
        for visit in zip(*(h[key] for h in histories),strict=True):
            a,b,c,d = (t for t,_ in visit)
            if min(b,c)>max(a,d):
                targets.setdefault(max(a,d),set()).add(decode(key))
    snapshots = [review(r["samples"],s,targets if i in (1,2) else {})
                 for i,(r,s) in enumerate(zip(runs,schedules,strict=True))]
    ticks = [tuple(t for t,*_ in s if t>0) for s in schedules]
    require(len(set(ticks))==1)
    return dict(observed_skips=snapshots,models=sensitivity(runs[0]["samples"],schedules[0]))
