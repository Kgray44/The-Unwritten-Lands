from contextlib import contextmanager, ExitStack
import time

REQUEST_LOCK = "owner-preview-priority"
WAIT_SECONDS = 900
POLL_SECONDS = 2
REPORT_SECONDS = 15


class OwnerPriorityYield(PermissionError):
    """A background admission stopped before spawning a new child."""


def requested(raw_lock):
    # A held OS byte lock, not a file-existence marker. Windows releases it
    # when the owning launcher process exits, including failure/Ctrl+C.
    # Any non-contention I/O error propagates; never assume an unsafe idle.
    try:
        with ExitStack() as held:
            held.enter_context(raw_lock(REQUEST_LOCK))
    except PermissionError:
        return True
    return False


def background_checkpoint(raw_lock, canonical_pending):
    # An already reserved canonical package remains protected. Its durable
    # ACTIVE/PENDING receipt must resolve before the owner can launch.
    if not canonical_pending() and requested(raw_lock):
        raise OwnerPriorityYield(
            "Hanami owner launch queued; background stopped at safe admission boundary. "
            "No active child was interrupted.")


@contextmanager
def wait_for_worker(raw_lock, owner_worker, blocker, *, emit=print,
                    now=time.monotonic, sleep=time.sleep):
    # Owner request serializes concurrent launch clicks. The original worker
    # byte lock is still the sole native exclusion lock, held through game exit.
    with ExitStack() as request:
        # A background probe may briefly hold the request byte while checking
        # admission. Give that benign race one second before declaring a
        # duplicate owner; never bypass a persistent owner's reservation.
        for attempt in range(5):
            try:
                request.enter_context(raw_lock(REQUEST_LOCK))
                break
            except PermissionError as exc:
                if attempt == 4:
                    raise RuntimeError("Hanami is already queued or open; use that launcher window.") from exc
                sleep(.25)
        start = now()
        next_report = start
        while True:
            current = now()
            if current - start >= WAIT_SECONDS:
                raise RuntimeError("Hanami launch waited 15 minutes. Background work was not stopped. "
                                   "Close this window or launch again when ready.")
            with ExitStack() as worker:
                try:
                    worker.enter_context(owner_worker())
                except PermissionError:
                    reason = "waiting for the current development phase to finish safely"
                else:
                    reason = blocker()
                    if reason is None:
                        emit("Hanami: development slot ready; checking the reviewed build and opening the game.")
                        yield
                        return
                # Do not hold worker while waiting for an existing canonical
                # package or other player to finish: their current guards win.
            if current >= next_report:
                emit(f"Hanami queued ({int(current-start)}s): {reason}. "
                     "You can close this window to cancel; no game or compiler is killed.")
                next_report = current + REPORT_SECONDS
            sleep(min(POLL_SECONDS, WAIT_SECONDS - (current-start)))
