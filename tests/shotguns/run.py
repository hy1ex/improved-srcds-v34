"""Run offline with Python 3 and MSVC cl or c++ on PATH."""
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

tests = Path(__file__).resolve().parent
source = tests.parents[1] / "src/game/shared/cstrike"
with tempfile.TemporaryDirectory() as temp:
    work = Path(temp)
    # Compile the complete shotgun sources against small engine-service stand-ins.
    for name in ("weapon_m3.cpp", "weapon_xm1014.cpp"):
        shutil.copyfile(source / name, work / name)
    for name in ("cbase.h", "weapon_csbase.h", "fx_cs_shared.h", "c_cs_player.h",
                 "cs_player.h", "te_shotgun_shot.h"):
        (work / name).touch()
    base = (source / "weapon_csbase.cpp").read_text(encoding="latin-1")
    frame = re.search(r"^void CWeaponCSBase::ItemPostFrame\(\).*?^\}", base, re.M | re.S)
    if not frame:
        raise RuntimeError("Cannot locate the CS weapon input handler")
    (work / "frame.inc").write_text(frame.group(), encoding="latin-1")
    failed = False
    for side in ("CLIENT_DLL", "GAME_DLL"):
        test = str(tests / "sequences.cpp")
        if shutil.which("cl"):
            cmd = ["cl", "/nologo", "/EHsc", "/I.", "/D" + side, test, "/Fe:test.exe"]
        else:
            cmd = ["c++", "-std=c++11", "-I.", "-D" + side, test, "-o", "test.exe"]
        subprocess.run(cmd, cwd=work, check=True)
        print(side, flush=True)
        if subprocess.run([str(work / "test.exe")], cwd=work).returncode:
            failed = True
    raise SystemExit(int(failed))
