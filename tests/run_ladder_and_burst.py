"""Run with Python 3 and either MSVC cl or a C++11 compiler named c++."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

tests = Path(__file__).resolve().parent
shared = tests.parent / "src/game/shared/cstrike"
methods = []
for filename, signature in (
    ("cs_player_shared.cpp", "bool CCSPlayer::CanGrabLadder("),
    ("weapon_glock.cpp", "void CWeaponGlock::FireRemaining("),
    ("weapon_glock.cpp", "void CWeaponGlock::ItemPostFrame("),
):
    source = (shared / filename).read_text(encoding="latin-1")
    match = re.search("^" + re.escape(signature) + r".*?^\}", source, re.M | re.S)
    if not match:
        raise RuntimeError("Missing method: " + signature)
    methods.append(match.group())

with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work / "gameplay_methods.inc").write_text("\n".join(methods), encoding="latin-1")
    test = str(tests / "ladder_and_burst.cpp")
    if shutil.which("cl"):
        command = ["cl", "/nologo", "/EHsc", "/I.", test, "/Fe:test.exe"]
    else:
        command = ["c++", "-std=c++11", "-I.", test, "-o", "test.exe"]
    subprocess.run(command, cwd=work, check=True)
    raise SystemExit(subprocess.run([str(work / "test.exe")], cwd=work).returncode)
