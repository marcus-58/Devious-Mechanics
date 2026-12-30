"""Read external Papyrus imports, writing only project-owned compiled scripts."""
from pathlib import Path
import json
import subprocess

MECHANICS = Path(__file__).resolve().parents[2]
LIBRARY = [MECHANICS / "Source" / name for name in ("Scripts", "Adapters")]


def compile_scripts(config, output, sources, stubs=()):
    cfg = json.loads(config.read_text(encoding="utf-8-sig"))
    compiler, flags = (Path(cfg[k]).resolve(strict=True) for k in ("compiler", "flags"))
    external = [Path(x).resolve(strict=True) for x in cfg["imports"]]
    imports = list(dict.fromkeys([*sources, *LIBRARY, *external, *stubs]))
    dest = output / "mod/Scripts"
    dest.mkdir(exist_ok=True, parents=True)
    for folder in sources:
        subprocess.run([compiler, folder, "-all", "-i=" + ";".join(map(str, imports)),
                        "-f=" + str(flags), "-o=" + str(dest)], check=True, cwd=output)
    expected = {s.stem for folder in sources for s in folder.glob("*.psc")}
    actual = {p.stem for p in dest.glob("*.pex")}
    if expected != actual:
        raise ValueError(f"Unexpected or missing scripts in {dest}: {expected ^ actual}")
    print(f"{len(actual)} scripts in {dest}")
