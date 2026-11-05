from __future__ import annotations

from pathlib import Path

GENERATED_HEADER = "// File generato da tools/build_assets.py: NON MODIFICARE A MANO.\n"


class BuildError(Exception):
    def __init__(self, path: Path | str, line: int | None, message: str):
        self.path = Path(path)
        self.line = line
        self.message = message
        location = f"{self.path}:{line}" if line is not None else f"{self.path}"
        super().__init__(f"{location}: {message}")


def write_if_changed(path: Path, content: str) -> bool:
    # Se il file non cambia, PlatformIO non ricompila.
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists() and path.read_text(encoding="utf-8") == content:
        return False
    path.write_text(content, encoding="utf-8")
    return True


def c_identifier(name: str) -> str:
    out = "".join(ch if ch.isalnum() else "_" for ch in name)
    if not out or out[0].isdigit():
        out = "_" + out
    return out


def c_bytes(data: bytes, per_line: int = 24) -> str:
    lines = []
    for i in range(0, len(data), per_line):
        lines.append("  " + ",".join(str(b) for b in data[i : i + per_line]) + ",")
    return "\n".join(lines)


def c_u16(values: list[int], per_line: int = 16) -> str:
    lines = []
    for i in range(0, len(values), per_line):
        lines.append("  " + ",".join(f"0x{v:04X}" for v in values[i : i + per_line]) + ",")
    return "\n".join(lines)


def c_string(text: str) -> str:
    # Ottale a 3 cifre: a differenza di \x non "mangia" le cifre che seguono.
    out = []
    for b in text.encode("utf-8"):
        ch = chr(b)
        if ch == "\\":
            out.append("\\\\")
        elif ch == '"':
            out.append('\\"')
        elif 0x20 <= b < 0x7F:
            out.append(ch)
        else:
            out.append(f"\\{b:03o}")
    return '"' + "".join(out) + '"'
