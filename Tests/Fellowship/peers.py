"""Private two-process transport fixture. No game, service or existing profiles."""
import argparse
from contextlib import contextmanager
import json
from multiprocessing import Process
import os
from pathlib import Path
import socket
import subprocess
import sys
import time
from tempfile import TemporaryDirectory


def check(condition, detail):
    if not condition:
        raise RuntimeError(detail)


def guest(sock, steps, lose_last):
    # The guest receives no path to the host's files and reads only public replies.
    sock.settimeout(12)  # Restore blocking semantics on the duplicated Windows handle.
    with sock, sock.makefile("rwb", buffering=0) as wire:
        for verb, expected in steps:
            wire.write((verb + "\n").encode("ascii"))
            if expected is None:
                break  # Original command sent. The host will close before acknowledgement.
            observed = wire.readline(256).decode("ascii").strip()
            check(observed == expected, ("guest", verb, observed, expected))
        if lose_last:
            check(wire.readline(256) == b"", "received an acknowledgement after the cut")


class Host:
    def __init__(self, child, epoch, role, trace):
        self.child, self.epoch, self.role, self.trace = child, epoch, role, trace
        self.serial = 0
        self.guest_pid = None
        self.generation = epoch
        self.started = time.time_ns()

    def command(self, endpoint, verb, expected):
        start_ns = time.perf_counter_ns()
        self.child.stdin.write(f"{endpoint} {verb}\n")
        self.child.stdin.flush()
        reply = self.child.stdout.readline(256).strip()
        check(reply == expected, (self.role, self.epoch, endpoint, verb, reply, expected, self.child.poll()))
        if reply == "delivered":
            self.generation = 2
        if reply == "installed":
            self.generation = 3
        transfer = verb in ("offer", "late", "accept", "delivery-retry")
        fit = verb in ("reserve", "rival", "install", "early", "revoke", "expire", "damage", "fit-retry")
        row = dict(host_ready_ns=self.started, elapsed_ns=time.perf_counter_ns()-start_ns,
                   expected=expected, role=self.role, epoch=self.epoch, host_pid=self.child.pid, guest_pid=self.guest_pid,
                   visit=self.serial, peer=endpoint, actor=7 if endpoint == "guest" else 8,
                   phase=verb, operation=779 if transfer else 780 if fit else None,
                   generation=self.generation, outcome=reply)
        self.trace.append(row)
        return reply

    def connection(self, steps, lose_last=False):
        self.serial += 1
        server, client = socket.socketpair()
        server.settimeout(12)
        actions = [(verb, None if lose_last and i == len(steps)-1 else outcome)
                   for i, (who, verb, outcome) in enumerate(steps) if who == "guest"]
        peer = Process(target=guest, args=(client, actions, lose_last))
        peer.start()
        self.guest_pid = peer.pid
        client.close()
        try:
            with server, server.makefile("rwb", buffering=0) as wire:
                for i, (who, verb, expected) in enumerate(steps):
                    if who == "guest":
                        request = wire.readline(64).decode("ascii").strip()
                        check(request == verb, ("unexpected request", request, verb))
                    result = self.command(who, verb, expected)
                    if lose_last and i == len(steps)-1:
                        self.trace[-1]["ack"] = "lost"
                        server.shutdown(socket.SHUT_WR)
                    elif who == "guest":
                        wire.write((result + "\n").encode("ascii"))
                check(wire.readline(64) == b"", "missing guest EOF")
            if steps[-1][1] not in ("cancel", "digest", "rights"):
                self.command("guest", "leave", "left")
        finally:
            peer.join(12)
            if peer.is_alive():
                peer.terminate()
                peer.join()
            self.guest_pid = None
        check(peer.exitcode == 0, ("guest failed", peer.exitcode))


@contextmanager
def start(exe, folder, role, epoch, trace):
    with subprocess.Popen([exe, role, str(epoch)], cwd=folder, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, text=True) as proc:
        try:
            yield Host(proc, epoch, role, trace)
        finally:
            proc.stdin.close()
            try:
                proc.wait(timeout=12)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
                raise
        check(proc.returncode == 0, ("host failed", proc.returncode))


def exercise(root, role, trace, synthetic):
    giver, fitter = ("guest", "host") if role == "forward" else ("host", "guest")
    begin = ("guest", "begin", "waiting")
    join = [begin, ("guest", "join", "joined")]
    approach = [("guest", "behind-wall", "hidden"), ("guest", "at-bend", "visible")]
    delivered = "view 2 500 11 12 779 0 100 95 1001 1003 0 8 4 0"
    installed = "view 3 500 11 12 779 780 100 95 1001 1003 1004 9 5 43"
    reserve = (fitter, "reserve", "reserved")
    rival = (giver, "rival", "contested")
    replay = [("guest", "fit-retry", installed), ("guest", "delivery-retry", installed),
              ("guest", "negative", "protected"), ("host", "observe", installed),
              ("guest", "observe", installed)]
    with TemporaryDirectory(dir=root) as private:
        folder = Path(private)
        (folder / "legacy.sav").write_bytes(synthetic())
        (folder / "cut.bin").write_bytes((root / "cut.bin").read_bytes())
        with start(root / "Host.exe", folder, role, 1, trace) as h:
            for rejection in ("cancel", "digest", "rights"):
                h.connection([begin, ("guest", rejection, "refused")])
            h.connection(join + approach + [(giver, "offer", "offered"), ("guest", "pair", "temporary")])
            h.command("host", "observe", "recoverable-before")
            h.connection([begin], lose_last=True)
            h.connection(join + [(fitter, "late", "denied"), (giver, "offer", "offered"),
                                 (fitter, "accept", "delivered")],
                         lose_last=True)
            prior = (folder / "2.visible").read_bytes()
            h.connection(join + [("guest", "delivery-retry", delivered), (fitter, "early", "stale"),
                                 reserve, rival, ("guest", "observe", delivered)])
            # A host-owned reservation survives its partner leaving until the
            # host cancels or loses rights. A departing fitter releases it at EOF.
            if fitter == "host":
                h.command("host", "revoke", "released")
            h.command("host", "observe", delivered)
        check((folder / "2.visible").read_bytes() == prior and not (folder / "3.visible").exists(),
              "reservation mutated published custody")
        with start(root / "Host.exe", folder, role, 2, trace) as recovered:
            check(recovered.child.pid != h.child.pid, "host process identity reused")
            recovered.command("host", "observe", delivered)
            recovered.connection(join + approach + [("guest", "observe", delivered), (fitter, "early", "stale"),
                                 reserve, (fitter, "expire", "expired"), reserve,
                                 (fitter, "revoke", "released"), reserve,
                                 (fitter, "damage", "discarded"), ("guest", "observe", delivered),
                                 reserve, (fitter, "install", "installed")],
                         lose_last=True)
            recovered.connection([begin], lose_last=True)
            recovered.connection(join + replay)
            check((folder / "2.visible").read_bytes() == prior, "earlier generation changed")
        before = {p.name: p.read_bytes() for p in folder.iterdir()}
        with start(root / "Host.exe", folder, role, 3, trace) as cold:
            check(cold.child.pid not in (h.child.pid, recovered.child.pid), "host process identity reused")
            cold.connection(join + approach + replay)
            cold.command("host", "observe", installed)
        check(before == {p.name: p.read_bytes() for p in folder.iterdir()}, "rejoin wrote to the profile")
        check(len(list(folder.glob("*.visible"))) == 2, "unexpected generation")
        print(f"PASS {role} host {h.child.pid} -> {recovered.child.pid} -> {cold.child.pid} {len(prior)} -> {len(before['3.visible'])} bytes")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scratch", type=Path)
    args = parser.parse_args()
    root = args.scratch.resolve(strict=True)
    check(not root.is_relative_to(Path(__file__).resolve().parents[2]), "use private scratch")
    sys.path.insert(0, str(root / "Union/Tests/Continuum"))
    from cold_return import synthetic
    trace = []
    for role in ("forward", "reverse"):
        exercise(root, role, trace, synthetic)
    for direction in ("forward", "reverse"):
        rows = [r for r in trace if r["role"] == direction]
        for epoch in (1, 2, 3):
            check([r["outcome"] for r in rows if r["epoch"] == epoch and
                   r["phase"] in ("behind-wall", "at-bend")] == ["hidden", "visible"],
                  "guest sightline did not require both samples after arrival")
        check([r["generation"] for r in rows if r["outcome"] in ("delivered", "installed")] == [2, 3],
              "unexpected publication count or order")
        check([r["operation"] for r in rows if r.get("ack") == "lost" and r["operation"]] == [779, 780],
              "missing lost original acknowledgement")
    path = root / f"portable-{os.getpid()}.jsonl"
    with path.open("x", encoding="utf8") as output:
        for row in trace:
            output.write(json.dumps(row) + "\n")
    print(f"PASS {len(trace)} phases, {len({r['guest_pid'] for r in trace} - {None})} guest processes, {path}")


if __name__ == "__main__":
    main()
