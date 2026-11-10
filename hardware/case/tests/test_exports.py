import contextlib
import io
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from build123d import Box, Pos, import_step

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

    def test_indeterminate_board_intersections_are_not_reported_as_clear(self):
        out = Path(__file__).resolve().parents[1] / "out"
        parts = {name: import_step(out / f"{name}.step") for name in ("frontale", "posteriore")}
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

            with patch.object(case, "export_step", side_effect=incomplete_export):
                with self.assertRaisesRegex(RuntimeError, "partial.step"):
                    case.scrivi_step(Box(2, 2, 2), path)


if __name__ == "__main__":
    unittest.main()
