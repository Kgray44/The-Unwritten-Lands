"""Advisory only. Core still owns all admission, launch and safe handoff."""

from dataclasses import dataclass
from math import isfinite


def byte_count(value):
    return type(value) is int and 0 <= value < (1 << 64)


class LocalPressure:
    """One stream per process lifetime, adapter LUID and physical node."""

    def __init__(self, warning=.75, critical=.90, margin=.05, recovery_s=10):
        if not (0 < margin < warning < critical <= 1 and
                0 < recovery_s and isfinite(recovery_s)):
            raise ValueError("invalid thresholds")
        self.warning, self.critical = warning, critical
        self.margin, self.recovery_s = margin, recovery_s
        self._level, self._last, self._since = "normal", None, None

    def sample(self, now, used, budget):
        """Use monotonic seconds. A missing sample breaks a recovery streak."""
        if not isfinite(now) or (self._last is not None and now < self._last):
            raise ValueError("expected a monotonic timestamp")
        if self._last is not None and now - self._last > self.recovery_s:
            self._since = None
        self._last = now
        if not byte_count(used) or not byte_count(budget) or not budget:
            self._since = None
            return "unknown"

        fraction = used / budget
        if fraction >= self.critical:
            self._level, self._since = "critical", None
        elif self._level != "critical" and fraction >= self.warning:
            self._level, self._since = "warning", None
        elif self._level != "normal":
            threshold = self.critical if self._level == "critical" else self.warning
            if fraction >= threshold - self.margin:
                self._since = None
            elif self._since is None:
                self._since = now
            elif now - self._since >= self.recovery_s:
                self._level = "warning" if self._level == "critical" else "normal"
                self._since = None
        return self._level


@dataclass(frozen=True)
class Window:
    # Facts about contenders only. The running review must exclude its own
    # process and lease by proven identity, never just by executable name.
    reserve_ok: bool
    lease_busy: bool
    renderers: int
    builds: int
    workers: int
    commit_available: int
    commit_peak: int

    def advise(self, *, running=False, pressure=None):
        reasons = []
        if self.reserve_ok is not True:
            reasons.append("storage")
        if self.lease_busy is not False:
            reasons.append("player, handoff, package or Core busy")
        for count, label in ((self.renderers, "renderer"), (self.builds, "build"),
                             (self.workers, "lease or package worker")):
            if not byte_count(count) or count:
                reasons.append(label)
        if not (byte_count(self.commit_available) and byte_count(self.commit_peak)
                and self.commit_peak < self.commit_available):
            reasons.append("commit headroom")
        # An unstarted process cannot have a measured GPU budget.
        if (running or pressure is not None) and pressure != "normal":
            reasons.append("GPU pressure or unknown")
        action = ("yield-at-boundary" if running else "defer") if reasons else "recheck-with-core"
        return {"advisory": action, "reasons": reasons}
