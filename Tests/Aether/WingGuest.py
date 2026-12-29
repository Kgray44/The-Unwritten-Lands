"""Second terminal for one voluntary drawing in a private local Crew session."""
import argparse
import socket

parser = argparse.ArgumentParser()
parser.add_argument("socket", help="host's local --crew path")
args = parser.parse_args()

with socket.socket(socket.AF_UNIX, socket.SOCK_SEQPACKET) as peer:
    peer.connect(args.socket)
    if peer.recv(512) != b"connected":
        raise SystemExit("No seat. Ask the host to close the previous connection.")
    print("Connected. Ask the host to type offer wing.", flush=True)
    message = peer.recv(512).decode().split()
    if len(message) != 4 or message[0] != "invite" or message[2] != "stars1":
        raise SystemExit("No constellation offered.")
    token, stars = message[1], message[3][1:]
    print("North up. Stars are marked *")
    for start in (1, 4, 7):
        print("   ".join(f"{i}{'*' if str(i) in stars else ' '}" for i in range(start, start+3)))
    print("Pick three cells in order sharing one star. Try wing 125, or release.")
    print("The host may keep your drawing. It gives neither explorer control of the other's staff.")
    sequence = 1
    while True:
        try:
            command = input("> ").strip()
        except EOFError:
            break
        if command == "quit":
            break
        if command != "release" and (sequence != 1 or not command.startswith("wing ")):
            print("Use release to withdraw before acceptance, or quit.")
            continue
        peer.sendall(f"{token} {sequence} {command}".encode())
        response = peer.recv(512).decode()
        if not response:
            break
        print(response, flush=True)
        if response == "ok released":
            break
        if response == "ok wing offered":
            sequence = 2
            print("Stay connected until the host keeps the wing. Withdraw with release.")
