import sys
import tempfile
import unittest
from contextlib import ExitStack
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from build123d import Box

import case
import render
import tasti


class RenderTests(unittest.TestCase):
    def test_explicit_output_keeps_the_repository_previews_untouched(self):
        with tempfile.TemporaryDirectory() as directory, ExitStack() as patches:
            root = Path(directory)
            repo = root / "case"
            repo.mkdir()
            preview = repo / "preview"
            preview.mkdir()
            sentinel = preview / "fronte.png"
            sentinel.write_bytes(b"anteprima esistente")
            output = root / "external"
            parts = {name: Box(20, 20, 2) for name in ("frontale", "posteriore", "supporto")}
            patches.enter_context(patch.object(case, "QUI", repo))
            patches.enter_context(patch.object(case, "costruisci", return_value=parts))
            patches.enter_context(patch.object(case, "carica_scheda", return_value=None))
            for function in ("keycaps", "orecchie_interno", "scheda_parti", "interni"):
                patches.enter_context(patch.object(render, function, return_value=[]))
            patches.enter_context(patch.object(tasti, "piatto_pezzi", return_value=[]))

            def draw(objects, view, up, path, title):
                path.write_bytes(b"nuova anteprima")

            patches.enter_context(patch.object(render, "disegna", side_effect=draw))
            self.assertEqual(render.main(["--out", str(output)]), 0)
            self.assertEqual(
                {path.name for path in output.glob("*.png")},
                {
                    "retro.png", "isometrica.png", "interno_frontale.png", "interno_posteriore.png",
                    "supporto.png", "esplosa.png", "tasti_piatto.png",
                },
            )
            self.assertEqual(list(preview.iterdir()), [sentinel])
            self.assertEqual(sentinel.read_bytes(), b"anteprima esistente")


if __name__ == "__main__":
    unittest.main()
