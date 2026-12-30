"""Build all Mechanics scripts and reproduce the DDNG-bound records."""
import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "Source/Build"))
from build_plugin import build
from compile_scripts import LIBRARY, compile_scripts


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("config", type=Path)
    cli.add_argument("ddi", type=Path, help="DDNG 0.4.4 Integration master")
    args = cli.parse_args()
    build(ROOT / "out/mod", args.ddi)
    compile_scripts(args.config, ROOT / "out", LIBRARY)
