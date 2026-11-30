"""Run from an x86 MSVC Developer Command Prompt with Python 3 and cl on PATH."""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    source = (ROOT / "src/mathlib/mathlib_base.cpp").read_text(encoding="latin-1")
    # Link just the projection routines so this test needs no tier0 DLL or game install.
    functions = []
    for suffix in ("", "2D"):
        for result, name in (("float", "CalcClosestPointToLineT"),
                             ("void", "CalcClosestPointOnLineSegment")):
            signature = "^" + result + " " + name + suffix + r"\("
            match = re.search(signature + r".*?^\}", source, re.MULTILINE | re.DOTALL)
            if match is None:
                raise RuntimeError("Missing definition for " + name + suffix)
            functions.append(match.group())
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)
        unit = path / "projection.cpp"
        unit.write_text('#include "mathlib.h"\n' + "\n\n".join(functions), encoding="latin-1")
        subprocess.run(["cl", "/nologo", "/O2", "/DWIN32", "/DNDEBUG", "/DCOMPILER_MSVC",
                        "/I" + str(ROOT / "src/public"), str(unit),
                        str(ROOT / "tests/line_projection.cpp"), "/Fe:projection_test.exe"],
                       cwd=path, check=True)
        return subprocess.run([str(path / "projection_test.exe")], cwd=path).returncode


if __name__ == "__main__":
    raise SystemExit(main())
