"""Tastiera e pulsanti PC per il firmware esp32_usb, su Linux. Solo libreria standard."""

import argparse
import errno
import fcntl
import os
import struct
import termios
from pathlib import Path

KEYS = {
    "up": 1,
    "w": 1,
    "down": 2,
    "s": 2,
    "left": 4,
    "a": 4,
    "right": 8,
    "d": 8,
    "z": 16,
    "space": 16,
    "x": 32,
    "backspace": 32,
    "return": 64,
    "escape": 64,
}


def packet(mask: int) -> bytes:
    if not 0 <= mask <= 127:
        raise ValueError("La maschera deve contenere solo i sette tasti")
    return bytes((0xA5, mask))


class SerialLink:
    def __init__(self, port: str):
        self.fd: int | None = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        try:
            fcntl.ioctl(self.fd, termios.TIOCEXCL)
            attrs = termios.tcgetattr(self.fd)
            attrs[0] = termios.IGNPAR
            attrs[1] = 0
            attrs[2] = termios.CS8 | termios.CLOCAL | termios.CREAD
            attrs[3] = 0
            attrs[4] = attrs[5] = termios.B115200
            attrs[6][termios.VMIN] = 0
            attrs[6][termios.VTIME] = 0
            termios.tcsetattr(self.fd, termios.TCSANOW, attrs)
            try:
                bits = struct.pack("I", termios.TIOCM_DTR | termios.TIOCM_RTS)
                fcntl.ioctl(self.fd, termios.TIOCMBIC, bits)
            except OSError as error:
                # I terminali virtuali usati dai test non hanno linee DTR/RTS.
                if error.errno != errno.ENOTTY:
                    raise
        except (OSError, termios.error):
            self.close()
            raise

    def send(self, mask: int) -> None:
        data = packet(mask)
        if os.write(self.fd, data) != len(data):
            raise OSError("Scrittura seriale incompleta")

    def read(self) -> bytes:
        try:
            return os.read(self.fd, 4096)
        except BlockingIOError:
            return b""

    def close(self):
        if self.fd is not None:
            os.close(self.fd)
            self.fd = None


class Controller:
    def __init__(self, root, link, port):
        import tkinter as tk
        from tkinter import scrolledtext, ttk

        self.root = root
        self.link = link
        self.port = port
        self.held: dict[str, int] = {}
        self.releases: dict[str, str] = {}
        root.title("TOMMI.exe — comandi USB")
        root.resizable(False, False)
        body = ttk.Frame(root, padding=16)
        body.grid()
        ttk.Label(body, text="Guarda il gioco sul display della scheda.").grid(columnspan=5)
        ttk.Label(body, text="Frecce / WASD · Z = A · X = B · Invio / Esc = MENU").grid(columnspan=5, pady=(4, 12))
        for text, bit, row, col in [
            ("↑", 1, 2, 1),
            ("←", 4, 3, 0),
            ("↓", 2, 3, 1),
            ("→", 8, 3, 2),
            ("A / Z", 16, 2, 4),
            ("B / X", 32, 3, 4),
            ("MENU", 64, 4, 4),
        ]:
            button = ttk.Button(body, text=text, width=9, takefocus=False)
            button.grid(row=row, column=col, padx=3, pady=3)
            button.bind("<ButtonPress-1>", lambda event, value=bit: self.press(f"mouse:{value}", value))
        self.status = tk.StringVar(value=f"Collegato: {port}")
        ttk.Label(body, textvariable=self.status).grid(row=5, columnspan=5, pady=(12, 4))
        self.logs = scrolledtext.ScrolledText(body, width=60, height=6, state="disabled")
        self.logs.grid(row=6, columnspan=5)
        self.logs.bind("<Button-1>", self.focus_keyboard)
        root.bind("<KeyPress>", self.key_down)
        root.bind("<KeyRelease>", self.key_up)
        root.bind("<ButtonRelease-1>", self.mouse_up)
        root.bind("<FocusOut>", lambda event: self.release_all())
        root.bind("<Control-q>", lambda event: self.close())
        root.protocol("WM_DELETE_WINDOW", self.close)
        root.after(50, self.update)
        root.focus_set()

    def focus_keyboard(self, event) -> str:
        self.root.focus_set()
        return "break"

    def press(self, key: str, bit: int) -> None:
        if self.link.fd is None:
            return
        if key in self.releases:
            self.root.after_cancel(self.releases.pop(key))
        self.held[key] = bit
        self.send()

    def key_down(self, event):
        key = event.keysym.lower()
        if key in KEYS:
            self.press(key, KEYS[key])

    def key_up(self, event):
        key = event.keysym.lower()
        if key not in self.held or key in self.releases:
            return
        self.releases[key] = self.root.after_idle(lambda: self.release(key))

    def release(self, key):
        self.releases.pop(key, None)
        self.held.pop(key, None)
        self.send()

    def mouse_up(self, event):
        self.held = {key: value for key, value in self.held.items() if not key.startswith("mouse:")}
        self.send()

    def release_all(self):
        for job in self.releases.values():
            self.root.after_cancel(job)
        self.releases.clear()
        self.held.clear()
        self.send()

    def send(self):
        if self.link.fd is None:
            return
        mask = 0
        for bit in self.held.values():
            mask |= bit
        try:
            self.link.send(mask)
        except OSError as error:
            self.disconnect(error)

    def disconnect(self, error):
        self.link.close()
        self.release_all()
        self.status.set(f"USB interrotto: {error}. In attesa della scheda…")

    def update(self):
        if self.link.fd is None:
            try:
                self.link = SerialLink(self.port)
            except (OSError, termios.error):
                self.root.after(1000, self.update)
                return
            self.status.set(f"Collegato: {self.port}")
        self.send()
        data = b""
        if self.link.fd is not None:
            try:
                data = self.link.read()
            except OSError as error:
                self.disconnect(error)
        if data:
            self.logs.configure(state="normal")
            self.logs.insert("end", data.decode("utf-8", errors="replace"))
            if int(self.logs.index("end-1c").split(".")[0]) > 100:
                self.logs.delete("1.0", "end-100l")
            self.logs.see("end")
            self.logs.configure(state="disabled")
        self.root.after(50 if self.link.fd is not None else 1000, self.update)

    def close(self):
        self.release_all()
        self.link.close()
        self.root.destroy()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port", nargs="?", help="es. /dev/ttyUSB0 o /dev/serial/by-id/…")
    args = parser.parse_args()
    if args.port is None:
        ports = sorted(Path("/dev").glob("ttyUSB*")) + sorted(Path("/dev").glob("ttyACM*"))
        if len(ports) != 1:
            parser.error("Collega la scheda e specifica la porta se ce n'è più di una")
        args.port = str(ports[0])
    import tkinter as tk

    root = tk.Tk()
    try:
        link = SerialLink(args.port)
    except (OSError, termios.error) as error:
        root.destroy()
        parser.error(f"Impossibile aprire {args.port}: {error}")
    Controller(root, link, args.port)
    root.mainloop()


if __name__ == "__main__":
    main()
