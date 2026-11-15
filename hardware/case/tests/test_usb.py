import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from build123d import Compound, Cylinder, Pos, Rot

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

    def test_round_strain_relief_passes_through_the_back_stop(self):
        x0, x1, y, _, z, _ = case.volume_usb_passacavo_femmina()
        d = case.USB_PASSACAVO[1]
        relief = Pos((x0 + x1) / 2, case.USB_PORTA_Y, case.USB_PORTA_Z) * Rot(0, 90, 0) * Cylinder(d / 2, x1 - x0)
        for name in ("posteriore", "provino_usb"):
            with self.subTest(part=name):
                self.assertLess(case._vol(relief, self.parts[name]), 0.01)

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

    def test_cable_route_matches_the_cable_length(self):
        route = case.percorso_usb()
        self.assertAlmostEqual(route.length, case.USB_CAVO_LUNGHEZZA, delta=2)
        self.assertGreaterEqual(case.raggio_minimo(route), 0.85 * case.USB_CURVA_RAGGIO)
        start, end = route @ 0, route @ 1
        self.assertAlmostEqual(start.X, case.volume_usb_passacavo_maschio()[1], places=3)
        self.assertAlmostEqual(end.X, case.volume_usb_passacavo_femmina()[0], places=3)

    def test_thicker_cable_is_rejected_when_it_hits_the_console(self):
        with patch.object(case, "USB_CAVO_DIAMETRO", 8.5):
            results = case.controlla(self.parts)
        cable = [r for r in results if r.nome.startswith("Cavo USB libero")]
        self.assertEqual(len(cable), 1)
        self.assertFalse(cable[0].ok)

if __name__ == "__main__":
    unittest.main()
