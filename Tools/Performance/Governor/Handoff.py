"""Optional adapter for Core's existing worker, invoked only inside a held lease."""

import time
from subprocess import TimeoutExpired

import psutil


def wait_for_phase(child, player, signal, renew):
    """Return (phase code, contamination). Never stop a process or release a lock.

    The callback excludes the individual offscreen editor from the player
    check. A review may voluntarily exit. Other phases finish in place.
    """
    contaminated = False
    deadline = time.monotonic() + 60

    def check_player():
        try:
            return player()
        except (OSError, psutil.Error):
            return True  # incomplete inventory cannot establish a quiet run

    while child.poll() is None:
        try:
            child.wait(timeout=1)
        except TimeoutExpired:
            if time.monotonic() >= deadline:
                renew()
                deadline = time.monotonic() + 60
            if not contaminated and check_player():
                contaminated = True
                try:
                    signal()
                except OSError:
                    # Still wait for child completion. A failed signal is
                    # never authority to terminate or accept the phase.
                    pass

    contaminated = contaminated or check_player()
    code = 75 if contaminated and child.returncode == 0 else child.returncode
    return code, contaminated
