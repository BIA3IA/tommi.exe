import os
import pty
import select
import termios

import pytest

from usb_controls import Controller, KEYS, SerialLink, packet


def test_masks_match_the_seven_game_buttons():
    assert packet(KEYS["up"] | KEYS["z"]) == b"\xa5\x11"
    assert packet(KEYS["return"]) == b"\xa5\x40"
    assert packet(0) == b"\xa5\x00"
    with pytest.raises(ValueError):
        packet(128)


def test_serial_transport_preserves_binary_masks_and_board_logs():
    master, slave = pty.openpty()
    link = None
    try:
        link = SerialLink(os.ttyname(slave))
        assert termios.tcgetattr(link.fd)[4] == termios.B115200
        link.send(127)
        assert select.select([master], [], [], 1)[0]
        assert os.read(master, 16) == b"\xa5\x7f"
        os.write(master, b"TOMMI.exe: USB attivo\r\n")
        assert select.select([link.fd], [], [], 1)[0]
        assert link.read() == b"TOMMI.exe: USB attivo\r\n"
        assert link.read() == b""
        link.send(0)
        assert select.select([master], [], [], 1)[0]
        assert os.read(master, 16) == b"\xa5\x00"
        link.close()
        assert link.fd is None
    finally:
        if link is not None:
            link.close()
        os.close(slave)
        os.close(master)


def test_controller_combines_keys_and_releases_them_when_focus_is_lost():
    from types import SimpleNamespace
    tk = pytest.importorskip("tkinter")
    try:
        root = tk.Tk()
    except tk.TclError as error:
        pytest.skip(f"Display Tk non disponibile: {error}")
    root.withdraw()

    class Link:
        fd = 1
        sent = []

        def send(self, mask):
            self.sent.append(mask)

        def read(self):
            return b""

        def close(self):
            self.fd = None

    link = Link()
    controller = Controller(root, link, "porta di prova")
    try:
        controller.key_down(SimpleNamespace(keysym="Up"))
        controller.key_down(SimpleNamespace(keysym="z"))
        assert link.sent[-1] == 17
        controller.key_up(SimpleNamespace(keysym="z"))
        root.update_idletasks()
        assert link.sent[-1] == 1
        root.event_generate("<FocusOut>")
        root.update()
        assert link.sent[-1] == 0
        controller.key_down(SimpleNamespace(keysym="Return"))
        assert link.sent[-1] == 64
    finally:
        controller.close()
    assert link.fd is None
    assert link.sent[-1] == 0


@pytest.mark.parametrize("failure_method", ["send", "read"])
def test_controller_reconnects_after_usb_loss_without_replaying_held_keys(monkeypatch, failure_method):
    import errno
    import usb_controls

    tk = pytest.importorskip("tkinter")
    try:
        root = tk.Tk()
    except tk.TclError as error:
        pytest.skip(f"Display Tk non disponibile: {error}")
    root.withdraw()
    scheduled = []
    monkeypatch.setattr(root, "after", lambda delay, callback: scheduled.append((delay, callback)))

    class Link:
        def __init__(self, failing=False):
            self.fd = 1
            self.failing = failing
            self.sent = []

        def send(self, mask):
            if self.failing and failure_method == "send":
                raise OSError(errno.EIO, "USB scollegato")
            self.sent.append(mask)

        def read(self):
            if self.failing and failure_method == "read":
                raise OSError(errno.EIO, "USB scollegato")
            return b""

        def close(self):
            self.fd = None

    available = False
    opened = []

    def reconnect(port):
        assert port == "porta-stabile"
        if not available:
            raise OSError(errno.ENOENT, "Scheda assente")
        link = Link()
        opened.append(link)
        return link

    monkeypatch.setattr(usb_controls, "SerialLink", reconnect)
    original = Link(failing=True)
    controller = Controller(root, original, "porta-stabile")
    try:
        controller.press("z", 16)
        controller.update()
        assert original.fd is None
        assert scheduled[-1][0] == 1000
        assert controller.held == {}
        controller.press("up", 1)
        controller.update()
        assert controller.held == {}
        assert not opened

        available = True
        controller.update()
        assert len(opened) == 1
        assert opened[0].sent == [0]
        assert controller.status.get() == "Collegato: porta-stabile"
        assert scheduled[-1][0] == 50
        controller.press("z", 16)
        assert opened[0].sent[-1] == 16
    finally:
        controller.close()
