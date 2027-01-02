"""Build with Python 3.10+ and JPEXS FFDec 18.5.0 (Java 8).

    python -B Source/Interface/build_hud.py path/to/ffdec.jar [--check]

Only required for HUD development. The game loads the checked-in SWF.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from artwork import template

SOURCE = Path(__file__).resolve().parent
ROOT = SOURCE.parents[1]
OUTPUT = ROOT / "Interface/Exported/Widgets/DeviousMechanics/EscapeHUD.swf"


def compile_hud(jar):
    scratch = ROOT / "out/swf"
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=scratch) as directory:
        work = Path(directory)
        (work / "art.swf").write_bytes(template())
        frame = work / "scripts/DefineSprite_1/frame_1"
        frame.mkdir(parents=True)
        shutil.copyfile(SOURCE / "EscapeHUD.as", frame / "DoAction.as")
        subprocess.run(
            ["java", "-Djava.awt.headless=true", "-Duser.home=" + str(work),
             "-jar", jar.resolve(), "-importScript", "art.swf", "result.swf", "scripts"],
            env={**os.environ, "APPDATA": str(work)}, cwd=work, check=True,
        )
        result = (work / "result.swf").read_bytes()
        for token in (b"FWS\x08", b"widget\0", b"setEscape\0", b"setModes\0", b"curveTo\0"):
            if token not in result:
                raise RuntimeError("Incomplete HUD compilation, missing " + repr(token))
        return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("jar", type=Path)
    parser.add_argument("--check", action="store_true", help="verify without replacing the SWF")
    args = parser.parse_args()
    data = compile_hud(args.jar)
    if args.check:
        if OUTPUT.read_bytes() != data:
            raise SystemExit("Rebuilt HUD differs from " + str(OUTPUT))
    else:
        OUTPUT.parent.mkdir(parents=True, exist_ok=True)
        OUTPUT.write_bytes(data)
    print(f"{OUTPUT} ({len(data)} bytes)")
