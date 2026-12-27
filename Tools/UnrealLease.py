"""One bounded foreground operation on the same Windows lock as packaging."""

import argparse
import contextlib
import os
import subprocess as sp
import time

import psutil
import Package as host
from Performance.Governor.Handoff import wait_for_phase


def reserve(c, d):
    sp.run(["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass",
            "-File", str(host.GUARD), "-EstimatedCBytes", str(c),
            "-EstimatedDBytes", str(d)], check=True)


def gaming_requested():
    """Owner's existing explicit gate. Unreadable inventory is not admission."""
    try:
        (host.ROOT / "gaming-mode.gate").lstat()
        return True
    except FileNotFoundError:
        return False
    except OSError:
        return True


def busy(*, profiling=False):
    if gaming_requested():
        return True
    if host.playing() or host.ACTIVE.exists() or (host.PENDING.exists() and not host.review_during_deferral()):
        return True
    for process in psutil.process_iter(["name"]):
        name = (process.info["name"] or "").lower()
        if name in {"unrealeditor-cmd.exe", "shadercompileworker.exe",
                    "unrealbuildtool.exe", "automationtool.exe"}:
            return True
        if profiling and name in {"unrealeditor.exe", "cl.exe", "link.exe",
                                  "clang-cl.exe", "msbuild.exe"}:
            return True
        if name == "dotnet.exe":
            try:
                if any(arg.lower().endswith(("unrealbuildtool.dll", "automationtool.dll"))
                       for arg in process.cmdline()):
                    return True
            except psutil.NoSuchProcess:
                continue
    return False


def run(role, job, c, d, command, wait=0, extra_owner=None):
    def owner_contended():
        if gaming_requested():
            return True
        if extra_owner is None:
            return False
        try:
            return bool(extra_owner())
        except (OSError, psutil.Error):
            return True
    if owner_contended():
        return 75
    reserve(c, d)
    revision = sp.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    with contextlib.ExitStack() as locks:
        try:
            # Optional bounded wait for a short editor window. Hold nothing
            # while another owner is working. Always recheck admission below.
            until = time.monotonic() + min(180, max(0, wait))
            while True:
                try:
                    locks.enter_context(host.lock("worker"))
                    break
                except PermissionError:
                    if time.monotonic() >= until or host.PENDING.exists() or host.ACTIVE.exists():
                        return 75
                    time.sleep(.25)
            if wait:
                reserve(c, d)
            registry = locks.enter_context(contextlib.ExitStack())
            registry.enter_context(host.lock("registry"))
            if owner_contended() or busy(profiling=role == "optimization"):
                return 75
        except (PermissionError, psutil.AccessDenied):
            return 75
        now = time.time()
        receipt = host.LOG / f"window-{role}-{time.time_ns()}.json"
        record = dict(owner=role, job=job, revision=revision, pid=os.getpid(),
                      started=now, resource="Unreal heavy / GPU", outcome="starting")

        def stamp():
            record.update(heartbeat=time.time(), expires=time.time()+150)
            host.write(receipt, record)

        # A gate may arrive after the earlier reservation. No command starts
        # without a final admission check under the same held locks.
        if owner_contended():
            record.update(finished=time.time(), outcome="deferred", code=75,
                          gamingRequested=gaming_requested())
            stamp()
            return 75
        stamp()
        signal = receipt.with_suffix(".yield")
        env = {**os.environ, "UNWRITTEN_REVIEW_ROOT": str(host.ROOT),
               "UNWRITTEN_REVIEW_YIELD": str(signal)}
        if owner_contended():
            record.update(finished=time.time(), outcome="deferred", code=75,
                          gamingRequested=gaming_requested())
            stamp()
            return 75
        with sp.Popen(command, env=env,
                      creationflags=sp.CREATE_NO_WINDOW |
                      sp.BELOW_NORMAL_PRIORITY_CLASS) as child:
            registry.close()
            record.update(child=child.pid, outcome="running")
            stamp()
            def renew():
                reserve(c, d)
                stamp()

            gaming_seen = False

            def contended_owner():
                nonlocal gaming_seen
                gaming_seen = gaming_seen or gaming_requested()
                return gaming_seen or owner_contended() or host.playing(review_pid=child.pid)

            # Signal the exact owned child, retain the lease while it exits.
            # An opaque compile phase may finish safely in place; never kill
            # arbitrary processes or mark its contested receipt accepted.
            code, contended = wait_for_phase(
                child, contended_owner,
                lambda: host.write(signal, {"yieldRequested": True,
                                            "gamingRequested": gaming_seen}), renew)
            record["gamingRequested"] = gaming_seen
            record.update(finished=time.time(), outcome="released", code=code,
                          childCode=child.returncode, contended=contended)
            stamp()
            return code


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wait", type=int, default=0, help="Wait up to 180 seconds for another short window")
    parser.add_argument("role", choices=["core", "embodiment", "wayfinder", "optimization",
                                        "fieldcamera", "freegaze", "landscape", "journey",
                                        "identity", "wildlife", "homestead", "ingenuity", "driftwood",
                                        "terra", "arbor", "biosphere", "aesthetica"])
    parser.add_argument("job")
    parser.add_argument("c_bytes", type=int)
    parser.add_argument("d_bytes", type=int)
    parser.add_argument("command", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    if args.c_bytes < 0 or args.d_bytes < 1048576 or not args.command:
        parser.error("supply peak bytes including at least 1 MiB for D receipts, then a command")
    code = run(args.role, args.job, args.c_bytes, args.d_bytes, args.command, args.wait)
    if code == 75:
        print("Deferred. Preserve the active session or package and continue source work.")
    raise SystemExit(code)
