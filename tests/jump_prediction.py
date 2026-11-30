"""Verify the shared jump cap with a modeled remote client. Requires Python 3 and cl or c++."""
from pathlib import Path
import shutil
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "src/game/shared/cstrike/cs_gamemovement.cpp"
source = src.read_text(encoding="latin-1")
decl = next(line for line in source.splitlines() if line.startswith("static ConVar sv_enablebunnyhopping("))
start = source.index("if ( !sv_enablebunnyhopping.GetBool()", source.index("bool CCSGameMovement::CheckJumpButton"))
cap = source[start:source.index("// In the air now.", start)]

# Sign-on and subsequent server updates only deliver replicated ConVars.
program = r'''
#include <cmath>
#include <cstdio>
enum { FCVAR_NONE = 0, FCVAR_REPLICATED = 1 };
struct ConVar {
    int flags;
    bool value;
    ConVar(const char *, const char *s, int f, const char *) : flags(f), value(*s != '0') {}
    bool GetBool() const { return value; }
};
DECLARATION
struct Velocity { float x,y,z; float Length() const { return std::sqrt(x*x + y*y + z*z); } };
struct Move { Velocity m_vecVelocity; };
struct Player { float MaxSpeed() const { return 250.0f; } };
static float jump(bool setting, float speed) {
    Player owner, *player = &owner;
    Move move = {{speed, 0, 0}}, *mv = &move;
    sv_enablebunnyhopping.value = setting;
    CAP
    return move.m_vecVelocity.x;
}
int main() {
    bool client = sv_enablebunnyhopping.GetBool();
    bool ok = true;
    for (int setting : {0, 1, 0}) {
        if (sv_enablebunnyhopping.flags & FCVAR_REPLICATED) client = setting != 0;
        for (float speed : {200.0f, 400.0f}) {
            float serverSpeed = jump(setting != 0, speed);
            float clientSpeed = jump(client, speed);
            if (serverSpeed != clientSpeed) {
                std::fprintf(stderr, "setting %d, input %.0f: server %.0f, client %.0f\n",
                             setting, speed, serverSpeed, clientSpeed);
                ok = false;
            }
        }
    }
    return !ok;
}
'''.replace("DECLARATION", decl).replace("CAP", cap)
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work / "jump.cpp").write_text("#include <initializer_list>\n" + program, encoding="latin-1")
    cmd = (["cl", "/nologo", "/EHsc", "jump.cpp", "/Fe:test.exe"] if shutil.which("cl")
           else ["c++", "-std=c++11", "jump.cpp", "-o", "test.exe"])
    subprocess.run(cmd, cwd=work, check=True)
    raise SystemExit(subprocess.run([str(work / "test.exe")], cwd=work).returncode)
