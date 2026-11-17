import contextlib
import io
import sys
import tempfile
import unittest
import zipfile
from collections import Counter
from pathlib import Path
from unittest.mock import patch
from xml.etree import ElementTree

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from build123d import Box, Cylinder, Pos, Vector, import_step

import case
import tasti


class ExportTests(unittest.TestCase):
    def test_ear_insert_step_preserves_both_solids_and_their_volume(self):
        inserts = case.parti_colori()["orecchie_interno"]
        parts = {
            "frontale": Box(20, 20, 2),
            "posteriore": Pos(0, 0, -10) * Box(20, 20, 2),
            "orecchie_interno": inserts,
        }
        with tempfile.TemporaryDirectory() as directory:
            out = Path(directory)
            with (
                patch.object(case, "OUT", out),
                patch.object(case, "costruisci", return_value=parts),
                patch.object(case, "controlla", return_value=[]),
                patch.object(case, "carica_scheda", return_value=None),
                patch.object(tasti, "controlla", return_value=[]),
                contextlib.redirect_stdout(io.StringIO()),
            ):
                self.assertEqual(case.main([]), 0)
            loaded = import_step(out / "orecchie_interno.step")
            self.assertEqual(len(loaded.solids()), 2)
            self.assertTrue(loaded.is_valid)
            self.assertAlmostEqual(loaded.volume, inserts.volume, delta=1e-5)
            a, b = inserts.bounding_box(), loaded.bounding_box()
            for point_a, point_b in ((a.min, b.min), (a.max, b.max)):
                for axis in ("X", "Y", "Z"):
                    self.assertAlmostEqual(getattr(point_a, axis), getattr(point_b, axis), delta=1e-5)

    def test_multicolor_3mf_is_one_object_with_a_part_per_color(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "frontale_multicolore.3mf"
            case.scrivi_3mf(path, {"frontale": Box(20, 20, 2), "frontale_orecchie": Pos(0, 0, 1.5) * Box(5, 5, 1)})
            with zipfile.ZipFile(path) as z:
                root = ElementTree.fromstring(z.read("3D/3dmodel.model"))
        ns = {"m": "http://schemas.microsoft.com/3dmanufacturing/core/2015/02"}
        items = root.findall("m:build/m:item", ns)
        self.assertEqual(len(items), 1)
        objects = {o.get("id"): o for o in root.findall("m:resources/m:object", ns)}
        whole = objects[items[0].get("objectid")]
        parts = [objects[c.get("objectid")].get("name") for c in whole.findall("m:components/m:component", ns)]
        self.assertEqual(parts, ["frontale", "frontale_orecchie"])

    def test_multicolor_3mf_parts_are_closed_meshes(self):
        # Lo slicer conta "non-manifold edges" ogni spigolo che non sta su esattamente due triangoli:
        # le facce devono condividere i vertici dei bordi, anche fra più solidi e superfici curve.
        parts = {"tasti": Box(20, 20, 2) + Pos(0, 0, 3) * Cylinder(3, 4), "tasti_legende": Pos(0, 0, 1.5) * Box(5, 5, 1)}
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "tasti_multicolore.3mf"
            case.scrivi_3mf(path, parts)
            with zipfile.ZipFile(path) as z:
                root = ElementTree.fromstring(z.read("3D/3dmodel.model"))
        ns = {"m": "http://schemas.microsoft.com/3dmanufacturing/core/2015/02"}
        for mesh in root.findall("m:resources/m:object/m:mesh", ns):
            edges = Counter()
            for t in mesh.findall("m:triangles/m:triangle", ns):
                a, b, c = (int(t.get(k)) for k in ("v1", "v2", "v3"))
                self.assertEqual(len({a, b, c}), 3)
                for u, v in ((a, b), (b, c), (c, a)):
                    edges[(min(u, v), max(u, v))] += 1
            self.assertTrue(edges)
            self.assertEqual([e for e, n in edges.items() if n != 2], [])

    def test_back_shell_prints_without_flat_ceilings_along_the_lip(self):
        back = case.per_stampa("posteriore", case.guscio_posteriore())
        z_lip = case.PROFONDITA + case.Z_DIVISIONE
        flat = [
            f
            for f in back.faces()
            if f.normal_at(f.center()).Z < -0.99 and z_lip - 4 < f.center().Z < z_lip and f.area > 50
        ]
        self.assertEqual(flat, [])

    def test_screw_counterbores_step_up_through_bridges_without_a_floating_ring(self):
        back = case.guscio_posteriore()
        z = -case.PROFONDITA + case.TESTA_M3[1]
        layer = case.STRATO_PONTE
        for x, y in case.COLONNINE:
            with self.subTest(colonnina=(x, y)):
                # primo strato: la fessura taglia l'anello, che resta appoggiato ai due lati
                self.assertFalse(back.is_inside(Vector(x + 2.5, y, z + layer / 2)))
                self.assertTrue(back.is_inside(Vector(x, y + 2.5, z + layer / 2)))
                # secondo strato: ponti sopra la fessura, foro quadrato al centro
                self.assertTrue(back.is_inside(Vector(x + 2.5, y, z + 1.5 * layer)))
                self.assertFalse(back.is_inside(Vector(x + 1.5, y + 1.5, z + 1.5 * layer)))

    def test_indeterminate_board_intersections_are_not_reported_as_clear(self):
        parts = {"frontale": Box(20, 20, 2), "posteriore": Pos(0, 0, -10) * Box(20, 20, 2)}
        with patch.object(case, "_vol", return_value=float("nan")) as volume:
            results = case.controlla(parts, Box(200, 200, 50))
        board = [result for result in results if result.nome.startswith("STEP scheda /")]
        self.assertEqual(len(board), 4)
        self.assertGreater(volume.call_count, 0)
        self.assertTrue(all(not result.ok for result in board))

    def test_export_rejects_a_file_with_missing_geometry(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "partial.step"
            real_export = case.export_step

            def incomplete_export(shape, destination):
                return real_export(Box(1, 1, 1), destination)

            with (
                patch.object(case, "export_step", side_effect=incomplete_export),
                self.assertRaisesRegex(RuntimeError, "partial.step"),
            ):
                case.scrivi_step(Box(2, 2, 2), path)


if __name__ == "__main__":
    unittest.main()
