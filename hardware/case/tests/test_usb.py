import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from build123d import Compound, Pos

import case


class UsbTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.parts = {
            "frontale": case.guscio_frontale(),
            "posteriore": case.guscio_posteriore(),
            "fermo_usb": case.fermo_usb(),
            "provino_usb": case.provino_usb(),
        }

    def test_usb_assembly_and_reserved_cable_space_clear_the_console(self):
        results = case.controlla(self.parts)
        failures = [f"{r.nome}: {r.dettaglio}" for r in results if not r.ok]
        self.assertEqual(failures, [])

    def test_coupon_and_shell_hold_the_socket_behind_the_front_lip(self):
        socket = case.scatola(*case.volume_usb_femmina())
        for name in ("posteriore", "provino_usb"):
            with self.subTest(part=name):
                part = self.parts[name]
                self.assertTrue(part.is_valid)
                self.assertEqual(len(part.solids()), 1)
                self.assertLess(case._vol(socket, part), 0.01)
                self.assertGreater(case._vol(Pos(0.5, 0, 0) * socket, part), 1.0)
                self.assertGreater(case._vol(Pos(-0.5, 0, 0) * socket, part), 1.0)

    def test_charger_plug_can_reach_the_recessed_socket(self):
        x = case.volume_usb_femmina()[1]
        y, z = case.USB_PORTA_Y, case.USB_PORTA_Z
        metal = case.scatola(x - 6, x + 8, y - 4.5, y + 4.5, z - 1.6, z + 1.6)
        grip = case.scatola(x + case.USB_BATTUTA + 0.2, x + 20, y - 6.5, y + 6.5, z - 3.5, z + 3.5)
        shell = Compound([self.parts["frontale"], self.parts["posteriore"]])
        self.assertLess(case._vol(Compound([metal, grip]), shell), 0.01)

    def test_clamp_screws_allow_socket_heights_from_six_to_seven_point_five(self):
        for height in (6.0, case.USB_FEMMINA[2]):
            with self.subTest(height=height):
                head = case.USB_PORTA_Z + height / 2 + case.USB_FERMO_SPESSORE
                tip = head - case.USB_VITE
                self.assertGreaterEqual(tip, -21.0 - 1e-6)
                self.assertGreaterEqual(case.USB_BOSS_CIMA - tip, 3.5)
                delta = (height - case.USB_FEMMINA[2]) / 2
                clamp = Pos(0, 0, delta) * self.parts["fermo_usb"]
                self.assertLess(case._vol(clamp, self.parts["posteriore"]), 0.01)

    def test_larger_cable_is_rejected_when_it_hits_the_case(self):
        with patch.object(case, "USB_CAVO_DIAMETRO", 6.0):
            collection = case.raccolta_usb()
        self.assertGreater(case._vol(collection, self.parts["posteriore"]), 1.0)


if __name__ == "__main__":
    unittest.main()
