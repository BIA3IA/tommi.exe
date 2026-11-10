"""Converte assets/ e story/ in src/generated/. Lo lancia PlatformIO prima di ogni build.

Ogni convertitore espone build(root, out_dir) e solleva BuildError per gli errori nei contenuti.
"""

from __future__ import annotations

import argparse
import importlib
import sys
from pathlib import Path

from common import BuildError

TOOLS_DIR = Path(__file__).resolve().parent
ROOT = TOOLS_DIR.parent
OUT_DIR = ROOT / "src" / "generated"
STAMP = OUT_DIR / ".stamp"

CONVERTERS = ["images", "font", "maps", "storyc", "audio"]
OUTPUTS = (
    "images.h", "images.cpp", "images_check.h", "font_main.h", "font_main.cpp",
    "maps.h", "maps.cpp", "story.h", "story.cpp", "audio.h", "audio.cpp",
)

WATCHED = [ROOT / "assets", ROOT / "story", TOOLS_DIR]
IGNORED = {"__pycache__", ".venv", ".pytest_cache"}


def newest_mtime() -> float:
    newest = 0.0
    for base in WATCHED:
        if not base.exists():
            continue
        # Anche le cartelle, altrimenti cancellare un file non farebbe rigenerare.
        for path in [base, *base.rglob("*")]:
            if IGNORED.isdisjoint(path.parts):
                newest = max(newest, path.stat().st_mtime)
    return newest


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args()

    for name in CONVERTERS:
        if not (TOOLS_DIR / f"{name}.py").is_file():
            print(f"ERRORE: convertitore mancante: {name}.py", file=sys.stderr)
            return 1

    if (
        not args.force and STAMP.exists() and STAMP.stat().st_mtime >= newest_mtime()
        and all((OUT_DIR / name).is_file() for name in OUTPUTS)
    ):
        return 0

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    for name in CONVERTERS:
        module = importlib.import_module(name)
        try:
            module.build(ROOT, OUT_DIR)
        except BuildError as err:
            print(f"ERRORE: {err}", file=sys.stderr)
            return 1

    STAMP.touch()
    print("Risorse generate in src/generated/")
    return 0


if __name__ == "__main__":
    sys.exit(main())
