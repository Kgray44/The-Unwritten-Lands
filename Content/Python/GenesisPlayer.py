"""Yield automated PIE at the next safe tick if a managed game starts."""
from pathlib import Path
import os
import time

ROOT = Path("D:/UnwrittenLands")
_next_check = 0.
_signal = os.getenv("UNWRITTEN_REVIEW_YIELD")


def player_launched():
    global _next_check
    now = time.monotonic()
    if now < _next_check:
        return False
    _next_check = now + 1.
    # The launcher's handle owns the lease. Observe it without taking a
    # registry lock or opening anything in the player's slot or save path.
    return any(ROOT.glob("lease-*")) or bool(_signal and Path(_signal).is_file())
