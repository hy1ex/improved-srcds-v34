"""Run with Python 3 and a C++11 compiler (c++ or MSVC cl) on PATH."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

tests = Path(__file__).resolve().parent
bot = tests.parent / "src/game/server/cstrike/bot"
definitions = []
for filename, signature in (
    ("cs_bot_manager.cpp", "const CCSBotManager::Zone *CCSBotManager::GetZone( const Vector"),
    ("cs_bot_manager.cpp", "const CCSBotManager::Zone *CCSBotManager::GetClosestZone( const Vector"),
    ("cs_gamestate.cpp", "bool CSGameState::IsAtPlantedBombsite("),
    ("cs_gamestate.cpp", "void CSGameState::UpdatePlantedBomb("),
):
    source = (bot / filename).read_text(encoding="latin-1")
    match = re.search("^" + re.escape(signature) + r".*?^\}", source, re.M | re.S)
    if not match:
        raise ValueError("Missing method: " + signature)
    definitions.append(match.group())

with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work / "bombsite_methods.inc").write_text("\n".join(definitions), encoding="latin-1")
    test = str(tests / "bot_bombsites.cpp")
    if shutil.which("cl"):
        command = ["cl", "/nologo", "/EHsc", "/I.", test, "/Fe:test.exe"]
    else:
        command = ["c++", "-std=c++11", "-I.", test, "-o", "test.exe"]
    subprocess.run(command, cwd=work, check=True)
    raise SystemExit(subprocess.run([str(work / "test.exe")], cwd=work).returncode)
