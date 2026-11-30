"""Offline command-replay regression test. Requires Python 3 and cl or c++."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

tests = Path(__file__).resolve().parent
src = tests.parents[1] / "src/game"
shared = src / "shared/cstrike"


def table(source, name):
    start = source.index("BEGIN_PREDICTION_DATA( " + name + " )")
    end = source.index("END_PREDICTION_DATA()", start)
    return source[start:end] + "END_PREDICTION_DATA()\n"


with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    sections = []
    for name in ("M3", "XM1014"):
        weapon = "CWeapon" + name
        source = (shared / ("weapon_" + name.lower() + ".cpp")).read_text(encoding="latin-1")
        sections.append(table(source, weapon))
        method = re.search(r"^bool " + weapon + r"::Reload\(\).*?^\}", source, re.M | re.S)
        if not method:
            raise RuntimeError("Missing Reload method for " + weapon)
        sections.append(method.group())

    (work / "production.inc").write_text("\n".join(sections), encoding="latin-1")
    fixture = str(tests / "replay.cpp")
    if shutil.which("cl"):
        cmd = ["cl", "/nologo", "/EHsc", "/I.", fixture, "/Fe:test.exe"]
    else:
        cmd = ["c++", "-std=c++11", "-I.", fixture, "-o", "test.exe"]
    subprocess.run(cmd, cwd=work, check=True)
    raise SystemExit(subprocess.run([str(work / "test.exe")], cwd=work).returncode)
