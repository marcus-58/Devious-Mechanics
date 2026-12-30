"""Check the Mechanics runtime or stage a named directory under out/."""
import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "Source/Build"))
from distribution import assemble, mechanics


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("name", nargs="?")
    cli.add_argument("--overlay", action="store_true", help="Only the Mechanics overlay")
    args = cli.parse_args()
    assemble(ROOT, args.name, mechanics(args.overlay), args.overlay)
