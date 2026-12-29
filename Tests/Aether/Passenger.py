"""Local Linux passenger. Connect only to your private test directory."""
import socket
import sys

with socket.socket(socket.AF_UNIX, socket.SOCK_SEQPACKET) as client:
    client.connect(sys.argv[1])
    if client.recv(512) != b"connected":
        raise SystemExit("Seat unavailable")
    print("Waiting for the pilot to invite aboard.")
    while True:
        offer = client.recv(512).decode()
        if not offer.startswith("invite "):
            break
        ticket = int(offer.split()[1])
        serial = 1
        print("receive parcel (pad), accept light (shore) or accept deck (airship), look, walk fore/aft/left/right, release or quit")
        while True:
            action = input("passenger> ")
            if action == "quit":
                raise SystemExit()
            client.sendall(f"{ticket} {serial} {action}".encode())
            status = client.recv(512).decode()
            if not status:
                raise SystemExit("Pilot disconnected.")
            print(status)
            if status.startswith("ok ") and action != "look":
                serial += 1
                if action in ("release", "receive parcel"):
                    break
