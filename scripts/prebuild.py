import subprocess
import sys

Import("env")  # noqa: F821

project_dir = env.subst("$PROJECT_DIR")  # noqa: F821
result = subprocess.run(
    ["uv", "run", "--quiet", "--project", "tools", "python", "tools/build_assets.py"],
    cwd=project_dir,
    check=False,
)
if result.returncode != 0:
    sys.stderr.write("Conversione delle risorse fallita: vedi l'errore sopra.\n")
    env.Exit(1)  # noqa: F821
