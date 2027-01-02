"""Allowlisted local file sets. No compilation, installation or publishing."""
from pathlib import Path
import hashlib
import shutil
from struct import calcsize, pack, unpack_from

MECHANICS = Path(__file__).resolve().parents[2]
M_OVERLAY = ("BSSNative", "BSSDeviceLibrary", "BSSMeterEvents", "BSSCoreController", "BSSMeterWidget", "BSSEscapeWidget")
M_SCRIPTS = M_OVERLAY + ("BSSMCM", "BSSOSLBridge", "BSSPickReference", "BSSPlayerAlias",
                         "BSSFurniture", "BSSPickNative", "BSSWearable", "BSSWearablePick")


def runtime(root, plugin, sources, overlay):
    mod = root / "out/mod"
    dll = plugin + ".dll"
    yield "SKSE/Plugins/" + dll, root / "out/native" / dll
    ini = "SKSE/Plugins/" + plugin + ".ini"
    yield ini, root / ini
    for src in sources:
        name = "Scripts/" + src.stem + ".pex"
        yield name, mod / name
        if not overlay:
            yield "Source/Scripts/" + src.name, src
    if not overlay:
        for notice in ("LICENSE", "THIRD-PARTY.txt"):
            yield f"Docs/{plugin}/{notice}", root / notice
        for lang in ("english", "chinesesimp"):
            path = f"Interface/Translations/{plugin}_{lang}.txt"
            yield path, root / path


def check_menu_targets(dll):
    # MenuPick.cpp stores each REL::Version followed by four x64 offsets.
    # Verify the linked table rather than inferring support from a CMake cache.
    image = dll.read_bytes()
    stride = calcsize("<4H4Q")
    versions = [pack("<4H", *v) for v in ((1, 5, 97, 0), (1, 6, 1170, 0), (1, 7, 104, 0))]
    start = image.find(versions[0])
    while start >= 0:
        if all(image.startswith(version, start + i * stride) for i, version in enumerate(versions)):
            return
        start = image.find(versions[0], start + 1)
    raise ValueError(f"{dll} lacks the universal DD menu table. Rebuild out/native before staging.")


def mechanics(overlay):
    from build_plugin import check_release_records
    src = MECHANICS / "Source"
    names = M_OVERLAY if overlay else M_SCRIPTS
    # Only overlays are a subset. An unlisted new script must fail a full build.
    files = [p for folder in (src / "Scripts", src / "Adapters")
             for p in folder.glob("*.psc") if not overlay or p.stem in names]
    found = sorted(p.stem for p in files)
    if found != sorted(names):
        raise ValueError(f"Check owned Mechanics script inputs: {found} vs {sorted(names)}")
    for path, source in runtime(MECHANICS, "DeviousMechanics", files, overlay):
        if path == "SKSE/Plugins/DeviousMechanics.dll":
            check_menu_targets(source)
        elif path == "Interface/Translations/DeviousMechanics_chinesesimp.txt":
            yield "Interface/Translations/DeviousMechanics_chinese.txt", source
        yield path, source
    hud = "Interface/Exported/Widgets/DeviousMechanics/EscapeHUD.swf"
    yield hud, MECHANICS / hud
    if not overlay:
        mod = MECHANICS / "out/mod"
        check_release_records(mod)
        for path in ("DeviousMechanics.esp", "Seq/DeviousMechanics.seq"):
            yield path, mod / path


def clean_pex(raw, name):
    # PapyrusCompiler embeds source path, account and workstation in the header.
    pos = 16
    for _ in range(3):
        pos += 2 + unpack_from(">H", raw, pos)[0]
    file = (name + ".psc").encode("ascii")
    return raw[:16] + pack(">H", len(file)) + file + bytes(4) + raw[pos:]


def assemble(root, name, payload, overlay):
    files = list(payload)
    if len({rel.casefold() for rel, _ in files}) != len(files):
        raise ValueError("Duplicate destination")
    for rel, src in files:
        if not src.is_file() or not src.stat().st_size:
            raise FileNotFoundError(src)
    if name is None:
        print(f"Verified {len(files)} files. No output requested.")
        return
    if not name.isidentifier() or Path(name).is_reserved():
        raise ValueError("Use a new, simple directory name")
    dest = root / "out" / name
    manifest = dest.with_suffix(".sha256")
    if manifest.exists() or dest.exists():
        raise FileExistsError(dest)
    dest.mkdir()
    with manifest.open("x", encoding="utf-8") as log:
        for rel, src in sorted(files):
            target = dest / rel
            target.parent.mkdir(exist_ok=True, parents=True)
            if not overlay and target.suffix.lower() == ".pex":
                target.write_bytes(clean_pex(src.read_bytes(), src.stem))
            else:
                shutil.copyfile(src, target)
            print(hashlib.sha256(target.read_bytes()).hexdigest(), rel, sep="  ", file=log)
    print(len(files), "files", dest, manifest)
