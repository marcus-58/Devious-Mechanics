"""Build the Mechanics ESP/SEQ from owned records and one verified DDNG input."""
from hashlib import sha256
from pathlib import Path
from struct import pack, pack_into, unpack_from

MOD = Path(__file__).resolve().parents[2]
PLUGIN = "DeviousMechanics"
DDI = "Devious Devices - Integration.esm"
MASTERS = ("Skyrim.esm", "Update.esm", "SexLab.esm", "SexLabAroused.esm",
           "Devious Devices - Assets.esm", DDI, "Devious Devices - Contraptions.esm", "SkyUI_SE.esp")
TARGET = 0x0500F624
DDI_HASH = "dd214faa93f08cd4c584aece52bac2aa1ffa33795bf2b08b54423b703a214661"
QUEST_HASH = "2411484b55db3133246fc6a7f4db4a19bab342131c7d062003f53dd814af6358"
# Byte-exact regression references from the accepted zero-device build.
ESP_HASH = "e72bb76358d053b832827b3cf317987965d4dcf8f2e0519d0b277f49fff2a32c"
SEQ_HASH = "8ef46faf7d4adafc97ce602d84df6b49a6f2950371b371a5d63ccef112992f43"
PLAYER = 0x14


def zstring(value):
    return value.encode("ascii") + b"\0"


def vm_string(value):
    raw = value.encode("ascii")
    return pack("<H", len(raw)) + raw


def sub(tag, data=b""):
    return pack("<4sH", tag.encode("ascii"), len(data)) + data


def uint(tag, number):
    return sub(tag, pack("<I", number))


def string(tag, value):
    return sub(tag, zstring(value))


def record(tag, form, fields, flags=0):
    body = b"".join(fields)
    return pack("<4sIIIIHH", tag.encode("ascii"), len(body), flags, form, 0, 44, 0) + body


def group(tag, records):
    body = b"".join(records)
    return pack("<4sI4sIHHHH", b"GRUP", len(body) + 24, tag.encode("ascii"), 0, 0, 0, 0, 0) + body


def lock_cell_group(cell_id, marker_id):
    # Interior block and sub-block use the units and tens digits of the local ID.
    def child(label, kind, body):
        return pack("<4sIIIIHH", b"GRUP", 24 + len(body), label, kind, 0, 0, 0) + body

    cell = record("CELL", cell_id, [
        string("EDID", "BSSPrivateLockCell"), sub("DATA", pack("<H", 1)),
        sub("XCLL", bytes(92)), uint("LTMP", 0), sub("XCLW", pack("<f", 0)),
    ])
    marker = record("REFR", marker_id, [
        string("EDID", "BSSPracticeLockAnchor"), uint("NAME", 0x3B),  # Skyrim XMarker
        sub("DATA", pack("<6f", 0, 0, 0, 0, 0, 0)),
    ], flags=0x400)  # Persistent, available without loading the cell.
    children = child(cell_id, 6, child(cell_id, 8, marker))
    local = cell_id & 0xFFFFFF
    return child(local % 10, 2, child(local // 10 % 10, 3, cell + children))


def vm_object(form, alias=-1):
    return pack("<HhI", 0, alias, form)


def script(name, **properties):
    bindings = []
    for name_, value in properties.items():
        prop_type, encoded = (2, vm_string(value)) if isinstance(value, str) else (1, vm_object(value))
        bindings.append(vm_string(name_) + pack("<BB", prop_type, 1) + encoded)
    return vm_string(name) + pack("<BH", 0, len(bindings)) + b"".join(bindings)


def vmad(attached_script, extra=b""):
    return sub("VMAD", pack("<HHH", 5, 2, 1) + attached_script + extra)


def effect(form, editor_id, name, flags, archetype, actor_value, attached=None):
    data = bytearray(152)
    pack_into("<I", data, 0, flags)
    pack_into("<ii", data, 12, -1, -1)  # No skill or resistance.
    pack_into("<f", data, 52, 0.5)
    pack_into("<7i", data, 64, archetype, actor_value, 0, 0, 0, 0, -1)  # Constant effect, self.
    pack_into("<f", data, 112, 1.0)
    fields = [string("EDID", editor_id)]
    if attached is not None:
        fields.append(vmad(attached))
    fields += [string("FULL", name), sub("DATA", data), sub("SNDD"), string("DNAM", name)]
    return record("MGEF", form, fields)


def ability(form, editor_id, name, effect_form, magnitude=0.0):
    return record("SPEL", form, [
        string("EDID", editor_id), sub("OBND", bytes(12)), string("FULL", name),
        sub("SPIT", pack("<9I", 0, 0, 4, 0, 0, 0, 0, 0, 0)),
        uint("EFID", effect_form), sub("EFIT", pack("<fII", magnitude, 0, 0)),
    ])


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def fields(data):
    pos = 0
    while pos < len(data):
        tag, size = unpack_from("<4sH", data, pos)
        pos += 6
        require(pos + size <= len(data), "Truncated subrecord")
        yield tag, data[pos:pos+size]
        pos += size


def rebind(raw, reverse=False):
    """Preserve the complete record except for one script name and enclosing lengths."""
    tag, size, flags, fid = unpack_from("<4sIII", raw)
    require((tag, size, flags, fid) == (b"QUST", len(raw)-24, 0, TARGET), "Unexpected quest header")
    parts = list(fields(raw[24:]))
    vm, = [v for t, v in parts if t == b"VMAD"]
    require([v for t, v in parts if t == b"EDID"] == [b"zadQuest\0"] and
            [v for t, v in parts if t == b"ALST"] == [pack("<I", n) for n in (5, 6)] and
            vm[:6] == pack("<HHH", 5, 2, 9) and vm_string("zadPlayerScript") in vm, "Unexpected quest or aliases")
    old, new = [vm_string(name) + pack("<BH", 0, 272) for name in ("zadlibs", "BSSDeviceLibrary")]
    if reverse:
        old, new = new, old
    require(vm.count(old) == 1 and new not in vm, "Expected one 272-property library")
    body = b"".join(sub(t.decode("ascii"), v.replace(old, new) if t == b"VMAD" else v) for t, v in parts)
    result = raw[:4] + pack("<I", len(body)) + raw[8:24] + body
    require(sha256(result if reverse else raw).hexdigest() == QUEST_HASH, "Unexpected original zadQuest bytes")
    return result


def player_quest(ddi):
    data = Path(ddi).read_bytes()
    require(sha256(data).hexdigest() == DDI_HASH, "Expected the reviewed DDNG 0.4.4 Integration master")
    tag, size, flags = unpack_from("<4sII", data)
    pos = 24 + size
    masters = tuple(v[:-1].decode("ascii") for t, v in fields(data[24:pos]) if t == b"MAST")
    require((tag, flags, masters) == (b"TES4", 1, MASTERS[:5]), "Unexpected master order or flags")
    targets = []
    while pos < len(data):
        kind, length, label, level = unpack_from("<4sI4sI", data, pos)
        end = pos + length
        require(kind == b"GRUP" and 24 <= length and end <= len(data), "Invalid group")
        if label == b"QUST" and level == 0:
            pos += 24
            while pos < end:
                kind, size, _, fid = unpack_from("<4sIII", data, pos)
                require(kind == b"QUST" and pos+24+size <= end, "Invalid quest")
                if fid == TARGET:
                    targets.append(data[pos:pos+24+size])
                pos += 24 + size
        pos = end
    original, = targets
    override = rebind(original)
    require(rebind(override, True) == original, "Non-reversible binding")
    return override


def render(override):
    rebind(override, True)
    QUEST, SUPPRESS_RECOVERY, _, PAUSE_SPELL, _, CONTAINER, PROGRESS, cell_id, marker_id = (
        (len(MASTERS) << 24) | local for local in range(0x800, 0x809)
    )
    player_alias = vm_object(QUEST, 0) + pack("<HHH", 5, 2, 1) + script("BSSPlayerAlias")
    quest_aliases = b"\x02\x00\x00\x00\x00" + pack("<H", 1) + player_alias
    controller = script(
        "BSSCoreController", PlayerRef=PLAYER, PauseRecovery=PAUSE_SPELL,
        PracticeLock=CONTAINER, LockProgress=PROGRESS,

    )
    quest = record("QUST", QUEST, [
        string("EDID", "BoundSessionController"), sub("VMAD", pack("<HHH", 5, 2, 3) + controller + script("BSSMCM", ModName="Devious Mechanics") + script("BSSMeterWidget", WidgetName="Devious Mechanics Orgasm Meter") + quest_aliases),
        string("FULL", "Devious Mechanics"),
        sub("DNAM", pack("<HBBII", 0x11, 0, 255, 0, 0)), sub("NEXT"),
        uint("ANAM", 1), uint("ALST", 0), string("ALID", "Player"),
        uint("FNAM", 0), uint("ALFR", PLAYER), uint("VTCK", 0), sub("ALED"),
    ])
    effects = [
        # Same archetype and StaminaRateMult as Skyrim.esm AbDamageStaminaRate.
        effect(SUPPRESS_RECOVERY, "BSSSuppressRecoveryEffect", "Stamina recovery paused",
               0x00208806, 34, 157),
    ]
    spells = [
        ability(PAUSE_SPELL, "BSSSuppressRecovery", "Stamina recovery paused", SUPPRESS_RECOVERY, 10000.0),
    ]
    container = record("CONT", CONTAINER, [
        string("EDID", "BSSPracticeLock"), vmad(script("BSSPickReference")), sub("OBND", bytes(12)),
        string("FULL", "Restraint lock"), string("MODL", r"Clutter\Containers\Chest01\Chest01.nif"),
        sub("DATA", bytes(5)),
    ])
    progress = record("MESG", PROGRESS, [
        string("EDID", "BSSLockProgress"), string("DESC", "Locks opened %.0f/%.0f"),
        uint("DNAM", 0), uint("TNAM", 2),
    ])
    groups = [
        ("MGEF", effects), ("SPEL", spells),
        ("CONT", [container]), ("CELL", [lock_cell_group(cell_id, marker_id)]),
        ("QUST", [override, quest]), ("MESG", [progress]),
    ]
    # HEDR includes nested groups, excludes the TES4 record.
    record_count = len(groups) + sum(len(records) for tag, records in groups if tag != "CELL") + 4 + 2
    header = [sub("HEDR", pack("<fII", 1.7, record_count, 0x809)), string("CNAM", "Devious Mechanics")]
    for master in MASTERS:
        header += [string("MAST", master), sub("DATA", bytes(8))]
    plugin = record("TES4", 0, header) + b"".join(
        group(tag, records) for tag, records in groups
    )
    return plugin, pack("<I", QUEST)


def check_release_records(root):
    # Check before parsing so duplicate FormIDs and unrecognised groups cannot hide.
    for name, digest in ((f"{PLUGIN}.esp", ESP_HASH), (f"Seq/{PLUGIN}.seq", SEQ_HASH)):
        require(sha256((root / name).read_bytes()).hexdigest() == digest,
                f"Unexpected {name} content, master, binding or extra record")


def build(output, ddi):
    output = Path(output).resolve()
    require(output != MOD, "Do not write into the source root")
    esp, seq = render(player_quest(ddi))
    for name, data in ((f"{PLUGIN}.esp", esp), (f"Seq/{PLUGIN}.seq", seq)):
        path = output / name
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("xb") as stream:
            stream.write(data)
    check_release_records(output)


def clean_pex(raw, name):
    # PapyrusCompiler embeds source path, account and workstation in the header.
    pos = 16
    for _ in range(3):
        pos += 2 + unpack_from(">H", raw, pos)[0]
    file = (name + ".psc").encode("ascii")
    return raw[:16] + pack(">H", len(file)) + file + bytes(4) + raw[pos:]


def assemble(isolated, ddi, native):
    from shutil import copy2
    from uuid import uuid4
    from script_policy import PACKAGE, check, check_payload

    isolated = isolated.resolve()
    require(isolated.parent == (MOD / "build/isolated").resolve(), "Use a fresh isolated Papyrus build")
    # Either a complete developer fixture set or the exact public script set.
    check(isolated, isolated=any((isolated / "Source/Scripts").glob("BSSPick_*.psc")))
    out = MOD / "build/candidates" / uuid4().hex
    out.mkdir(parents=True)
    build(out, ddi)
    (out / "Source/Scripts").mkdir(parents=True)
    (out / "Scripts").mkdir()
    for name in PACKAGE:
        src = isolated / f"Source/Scripts/{name}.psc"
        original, = [p for p in (MOD / "Source").glob(f"*/{name}.psc")]
        require(src.read_bytes() == original.read_bytes(), f"Stale {name}")
        copy2(src, out / "Source/Scripts")
        pex = isolated / f"Scripts/{name}.pex"
        (out / "Scripts" / pex.name).write_bytes(clean_pex(pex.read_bytes(), name))
    (out / "SKSE/Plugins").mkdir(parents=True)
    copy2(native, out / "SKSE/Plugins/DeviousMechanics.dll")
    for ext in ("ini", "json"):
        copy2(MOD / f"SKSE/Plugins/DeviousMechanics.{ext}", out / "SKSE/Plugins")
    (out / "Interface/Translations").mkdir(parents=True)
    for lang in ("english", "chinesesimp"):
        copy2(MOD / f"Interface/Translations/DeviousMechanics_{lang}.txt", out / "Interface/Translations")
    check_payload(out)
    return out


if __name__ == "__main__":
    import argparse
    import subprocess
    import sys
    cli = argparse.ArgumentParser(description="Assemble and verify a fresh v1.1.0 candidate")
    cli.add_argument("isolated", type=Path)
    cli.add_argument("ddi", type=Path)
    cli.add_argument("native", type=Path)
    args = cli.parse_args()
    out = assemble(args.isolated, args.ddi, args.native)
    subprocess.run([sys.executable, "-B", str(Path(__file__).with_name("verify_package.py")), str(out)], check=True)
    for suite in ("test_meter.py", "test_menu_pick.py"):
        subprocess.run([sys.executable, "-B", str(Path(__file__).with_name(suite)), str(out / "Scripts"),
                        str(args.ddi.parent / "Scripts")], check=True)
    print(out)
