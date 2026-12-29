"""A consenting second reader for the local Wayfold terminal exercise."""
import socket
import sys

with socket.socket(socket.AF_UNIX, socket.SOCK_SEQPACKET) as peer:
    peer.settimeout(30)
    peer.connect(sys.argv[1])
    kind, grant, rise, cost, remaining = peer.recv(128).decode("ascii").split()
    if kind != "watch" or not grant.isdecimal():
        raise SystemExit("Invalid invitation")
    print(f"Rise {int(rise)} cm, passage {int(cost)} J, {int(remaining)} J reserved after arrival.")
    if input("Type accept to watch or decline to leave. ") != "accept":
        raise SystemExit("Declined")
    peer.sendall(f"{grant} accept".encode())
    request = peer.recv(128)
    if not request:
        raise SystemExit("Traveller cancelled")
    kind, confirmation = request.decode("ascii").split()
    if kind != "ready" or not confirmation.isdecimal():
        raise SystemExit("Invalid request")
    if input("Type clear to agree or revoke to stop. ") != "clear":
        raise SystemExit("Revoked")
    peer.sendall(f"{confirmation} clear".encode())
    peer.recv(1)  # Keep the session open until the host consumes this one vote.
    print("Vote sent. Check the traveller's journal for the actual result.")
