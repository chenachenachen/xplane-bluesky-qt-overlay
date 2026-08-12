#!/usr/bin/env python3
"""Send display-mode commands to the local Qt overlay."""

import socket

QT_ADDRESS = ("127.0.0.1", 8888)
MODE_LABELS = {
    "1": "hidden baseline",
    "2": "symbols without tunnel",
    "3": "glow tunnel",
    "4": "ribbed tunnel",
}


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    print("Overlay controller: choose 1-4, or q to quit.")
    for mode, label in MODE_LABELS.items():
        print("  {}: {}".format(mode, label))

    while True:
        command = input("> ").strip().lower()
        if command == "q":
            break
        if command not in MODE_LABELS:
            print("Enter 1, 2, 3, 4, or q.")
            continue
        message = "SYS_MODE:{}".format(command).encode("utf-8")
        sock.sendto(message, QT_ADDRESS)
        print("Mode {}: {}".format(command, MODE_LABELS[command]))


if __name__ == "__main__":
    main()

