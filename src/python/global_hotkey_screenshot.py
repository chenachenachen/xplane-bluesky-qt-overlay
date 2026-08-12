#!/usr/bin/env python3
"""Trigger the overlay's screenshot burst from a global keyboard shortcut."""

import socket

from pynput import keyboard

QT_ADDRESS = ("127.0.0.1", 8888)


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    def on_press(key):
        if key == keyboard.Key.space:
            sock.sendto(b"SYS_SHOT", QT_ADDRESS)
            print("Screenshot command sent.")
        try:
            if key.char == "q":
                return False
        except AttributeError:
            pass
        return None

    print("Press Space to capture a burst; press q to quit.")
    with keyboard.Listener(on_press=on_press) as listener:
        listener.join()


if __name__ == "__main__":
    main()

