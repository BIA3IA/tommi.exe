import shutil
import subprocess
from collections.abc import Callable
from pathlib import Path

import pytest


@pytest.fixture
def syntax_check() -> Callable[..., None]:
    """Compila con g++ -fsyntax-only; salta il test solo al momento della compilazione, se g++ manca."""

    def check(source: Path, *flags: str) -> None:
        compiler = shutil.which("g++")
        if compiler is None:
            pytest.skip("g++ non disponibile")
        command = [compiler, "-std=c++17", "-fsyntax-only", *flags, str(source)]
        result = subprocess.run(command, capture_output=True, text=True, check=False)
        assert result.returncode == 0, result.stderr

    return check
