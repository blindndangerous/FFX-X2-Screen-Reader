"""Check Mission Select against Steam data and feed its script and pages to the native fixture."""
import argparse
from hashlib import sha256
import math
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "Docs/Scripts/Offline"))
from extract_maps import parse_event, u32
from vbf import Vbf
from ffx2_chapter1_replay import instructions, request


def check_transitions(exe):
    # Verify data operands and branches used by the existing native callbacks.
    # The pinned image maps .text at RVA 0x1000 and file offset 0x400.
    def check(rva, instruction):
        if not exe.startswith(instruction, rva - 0xc00):
            raise ValueError(f"unexpected X-2 transition at {rva:#x}")

    # The selected page/row queues the help handler. The movie visibility
    # setter is shared by show, Escape close and Resume.
    check(0xa6b2a, bytes.fromhex("68 c0 52 4a 00 68 70 ed c2 00"))
    check(0xa53f4, bytes.fromhex("68 70 52 4a 00 8b cf e8 00 55 48 00"))
    check(0xa5270, bytes.fromhex("55 8b ec 8b 4d 08 56 8b 35 d0 10 dd 00"))
    check(0x52aa00, bytes.fromhex("55 8b ec 8a 45 08 88 41 70 5d c2 04 00"))
    check(0xa6e67, bytes.fromhex("6a 01 8b ce e8 90 3b 48 00"))
    check(0xa6de2, bytes.fromhex("6a 00 8b ce e8 15 3c 48 00"))
    check(0xa6bb7, bytes.fromhex("6a 00 8b ce e8 40 3e 48 00"))
    # .rdata and .data have a 0x1800 RVA/file offset difference.
    for rva, name in ((0x82ed70, b"EscMenuHelpTextRefresh"), (0x82ee4c, b"setHomePage")):
        if not exe.startswith(name + b"\0", rva - 0x1800):
            raise ValueError("unexpected Escape movie binding")
    for row, push in enumerate((0xa5610, 0xa55ae, 0xa553d, 0xa54c9, 0xa5452)):
        check(push, struct.pack("<BI", 0x68, 0x4fb + row * 2))
        for table in (0x92a408, 0x92a520):
            if struct.unpack_from("<IHH", exe, table - 0x1800 + row * 8) != (0x4fc + row * 2, 1, row):
                raise ValueError("unexpected Escape home help table")
    # Wallet getter, cap and the distinct reward countdown transferred to the wallet.
    check(0x20c1f0, bytes.fromhex("a1 e8 fc df 00 c3"))
    check(0x3718c6, bytes.fromhex("e8 25 a9 e9 ff 3d ff c9 9a 3b"))
    check(0x37191f, bytes.fromhex("89 0d 24 ca ac 01 e8 86 bb e9 ff"))
    # Scan draw guard, full extent, target name and both displayed pairs.
    check(0x357e69, bytes.fromhex("3c 01 75 09 80 3d 01 82 1b 01 04 75 e9 83 3d e4 7c 1b 01 00 74 e0"))
    check(0x357f32, bytes.fromhex("66 39 05 02 82 1b 01 75 62 0f bf 05 04 82 1b 01"))
    check(0x35f3d3, bytes.fromhex("ff 35 0c 82 1b 01 8d 45 bc ff 35 08 82 1b 01"))
    check(0x35f466, bytes.fromhex("ff 35 14 82 1b 01 8d 45 bc ff 35 10 82 1b 01"))
    # Scan status and immunity rows. Status checks skip empty icons, while
    # 0xff resistance both clears an applied bit and populates the second strip.
    check(0x35f570, bytes.fromhex("8a 1c f5 28 82 1b 01 80 fb ff"))
    check(0x35f5b6, bytes.fromhex("66 83 3c f5 2a 82 1b 01 01"))
    check(0x35f8f0, bytes.fromhex("8a 04 fd ec 82 1b 01 88 45 a7 3c ff"))
    check(0x35b810, bytes.fromhex("3d ff 00 00 00 75 58 0f b6 74 7d 91"))
    check(0x224d16, bytes.fromhex("80 bc 07 04 04 00 00 ff 75 0d"))
    check(0x35b68c, bytes.fromhex("e8 af 21 ec ff 83 c4 0c 89 04 f5 2c 82 1b 01 fe 05 25 82 1b 01"))
    check(0x35b85a, bytes.fromhex("e8 e1 1f ec ff 89 04 f5 f0 82 1b 01 83 c4 0c fe 05 e8 82 1b 01"))
    # Battle results initialize, trigger and fast-forward the level banners.
    check(0x371560, bytes.fromhex("c6 86 c8 ee 6b 01 ff"))
    check(0x3717c4, bytes.fromhex("c6 80 c8 ee 6b 01 00"))
    check(0x3706d2, bytes.fromhex("80 b8 c8 ee 6b 01 ff 74 07 c6 80 c8 ee 6b 01 0f"))
    check(0x370b3b, bytes.fromhex("68 01 40 00 00 e8 2b cc ea ff 83 c4 08 a3 b0 e9 cc 01"))
    check(0x372c66, bytes.fromhex("66 83 3d 04 ee 6b 01 00 0f 84"))
    check(0x372c82, bytes.fromhex("ff 35 b0 e9 cc 01"))
    # Both pad decoders dispatch to the common PInput handler. The XInput
    # decoder uses the game's imported GetState and SetState thunks.
    check(0x6bce30, bytes.fromhex("56 8b 71 0c 57 8d 79 0c 2b f7"))
    check(0x6bd45d, bytes.fromhex("e8 ce f9 ff ff"))
    check(0x6bd480, bytes.fromhex("55 8b ec 83 ec 24"))
    check(0x6bd4ab, bytes.fromhex("e8 0a 13 09 00"))
    check(0x6bd71c, bytes.fromhex("e8 0f f7 ff ff"))
    check(0x74e7ba, bytes.fromhex("ff 25 1c 57 c2 00 ff 25 20 57 c2 00"))
    # Native Talk passes player facing and target angle to the wrapped strict test.
    check(0x3211da, bytes.fromhex("d9 47 3c d9 5c 24 04 d9 40 34 d9 1c 24"))
    check(0x3211e7, bytes.fromhex("e8 24 88 02 00 83 c4 18 85 c0 74 26"))
    check(0x349a65, bytes.fromhex("d8 d1 df e0 f6 c4 41 75 07"))
    check(0x349a7e, bytes.fromhex("f6 c4 05 7a 09 b8 01 00 00 00"))
    check(0x3732c5, bytes.fromhex("a8 40"))  # Top-level Cancel.
    check(0x373302, bytes.fromhex("c7 47 1c 16 00 00 00"))
    check(0x377bd3, bytes.fromhex("80 38 00 74 0d"))  # Hidden learning slot skips help.
    check(0x21f01d, bytes.fromhex("8d 46 01"))  # Zero surviving party members returns 1.
    check(0x21e891, bytes.fromhex("c6 05 a0 68 df 00 1b"))
    check(0x21e898, bytes.fromhex("a2") + struct.pack("<I", 0xdf84b5))
    check(0x21ee20, struct.pack("<I", 0x61e935))  # Result 1 checks the scripted-loss exception.
    check(0x21e960, bytes.fromhex("c6 05") + struct.pack("<IB", 0xdf84b7, 1))
    check(0x31b71e, bytes.fromhex("f7 c1 00 02 00 00"))  # Same bit 9 at battle return.


def check_celsius_field(read):
    for name in ("hiku2800", "hiku3200"):
        bank = read(f"new_uspc/event/obj_ps3/hi/{name}/{name}.bin")
        packed = u32(bank, 8 * 111)
        offset = (packed & 0xffff) | ((packed >> 4) & 0x30000)
        if bank[offset + 3:offset + 6] != bytes.fromhex("0b 33 3a") or bank.index(0, offset) != offset + 10:
            raise ValueError(f"unexpected Deck control in {name}")

    def floats(event, worker, start, count):
        ops = instructions(event, worker, 0 if worker else 10)[start:start+count]
        if len(ops) != count or any(op != 0xaf for op, _ in ops):
            raise ValueError(f"missing position for worker {worker}")
        return [event["workers"][worker]["floats"][index] for _, index in ops]

    bridge = parse_event(read("jppc/event/obj/hi/hiku2900/hiku2900.ebp"))
    crossing = instructions(bridge, 54, 2)
    line = floats(bridge, 54, 0, 6)
    landing = floats(bridge, 0, 27, 3)
    if (math.dist(line, [-13.11, 17.25, -95.45, -18.28, 18.98, -93.99]) > .02 or
            instructions(bridge, 54, 0)[6] != (0xd8, 0x54) or
            not request(crossing, 0, 10) or crossing[6] != (0xd8, 0x5e) or crossing[20] != (0xd8, 0x5d) or
            instructions(bridge, 0, 10)[30] != (0xd8, 0x15) or
            math.dist(landing, [-16.735, 15.082, -62.891]) > .01):
        raise ValueError("unexpected Bridge pilot exit movement")

    event = parse_event(read("jppc/event/obj/hi/hiku3100/hiku3100.ebp"))
    if max(floats(event, 54, 0, 6)[2::3]) >= -145:
        raise ValueError("unexpected Engine Room elevator location")
    positions = [(-14.24, 367.12), (14.16, 367.39), (-15.55, 325.94), (15.88, 326.16)]
    for local, expected in enumerate(positions, 15):
        setup = instructions(event, local, 0)
        setter = setup.index((0xd8, 0x13))
        if math.dist(floats(event, local, setter - 3, 3)[::2], expected) > .02:
            raise ValueError(f"unexpected chest location at local {local}")
        ops = instructions(event, local, 2)
        rewards = sorted(n for op, n in ops if op == 0xae and 187 <= n <= 206)
        first = 187 + (local - 15) * 5
        if rewards != list(range(first, first + 5)) or (0xd8, 0x15b) not in ops:
            raise ValueError(f"unexpected Engine Room chest at local {local}")


def replay(game, fixture):
    exe = (game / "FFX-2.exe").read_bytes()
    if sha256(exe).hexdigest() != "6ea7f142f129a43bdaea7eaabda4477a9057e60d12fdae367530c63e9a14cd69":
        raise ValueError("unexpected FFX-2.exe")
    archive = Vbf(game / "data/FFX2_Data.vbf")
    entries = {e.name: e for e in archive.entries}

    def read(name):
        return archive.read(entries["ffx_ps2/ffx2/master/" + name])

    check_transitions(exe)
    check_celsius_field(read)
    raw = read("jppc/event/obj/mi/missionsel/missionsel.ebp")
    event = parse_event(raw)
    code = bytes.fromhex(event["code"])
    if (event["script"], len(code), len(event["workers"])) != ("missionsel", 185430, 34):
        raise ValueError("unexpected Mission Select script")
    if sha256(code).hexdigest() != "f83aaabb1fe7bad36084605b25436cd1f5fb1e12a5feb3c21990f9d305edbaa3":
        raise ValueError("Mission Select bytecode changed")

    def call(pc, opcode, *args):
        push = b"".join(struct.pack("<BH", kind, value) for kind, value in args)
        if code[pc - len(push):pc + 3] != push + struct.pack("<BH", 0xd8, opcode):
            raise ValueError(f"unexpected Mission Select CALL at {pc:#x}")

    call(0x108b, 0x801e, (0xae, 4))
    for row in range(15):
        call(0xe23 + 36 * row, 0x801d, (0xae, 11 + row), (0xae, row))
    for entry, row in enumerate((13, 0, 1, 9, 14, 10, 5, 12, 4, 11, 7, 6, 8, 3, 2), 2):
        start = event["workers"][27]["entries"][entry]
        call(start + 0x32, 0x8011, (0xae, 30 + row), (0x9f, 89), (0xae, 114 + 17 * row))
        call(start + 0x38, 0x800f, (0xae, 30 + row))
    for pc in (0x25ccc, 0x26712, 0x2713a):
        call(pc - 6, 0x801d, (0xae, 10), (0x9f, 75))
        call(pc, 0x801e, (0xae, 10))
    for variant, pc in enumerate((0x25950, 0x25992, 0x2580e, 0x25850, 0xa239, 0x2568c, 0x256ce, 0x256e6)):
        call(pc, 0x801d, (0xae, 29), (0xae, variant))
        call(pc + 6, 0x801e, (0xae, 29))
    call(0x27d5d, 0x801e, (0xae, 10))
    call(0x27cdf, 0x64, (0xae, 1), (0xae, 177))
    call(0x27ba3, 0x13b, (0xae, 4), (0xae, 266), (0xae, 0), (0xae, 1),
         (0xae, 256), (0xae, 224), (0xae, 4))
    call(0x27c92, 0x11, (0xae, 182), (0xae, 2))
    call(0xbb72, 0x10b, (0xae, 126), (0xae, 4))

    # Pin the inspected English image rows, choices, star meter and hotspot markers.
    prefix = "ffx-2_data/gamedata/ps3data/map_2d_ui_us/2d/hiku/hiku21/tex/d3d11/"
    names = [f"0_{11+i}_152_16_{i}" for i in range(15)]
    names += [f"0_29_160_64_{i}" for i in range(8)] + [f"0_45_308_24_{i}" for i in range(5)]
    names += [f"0_{30+i}_264_14_0" for i in range(15)] + ["0_51_172_30_0"]
    digest = sha256()
    for name in names:
        digest.update(archive.read(entries[prefix + name + ".dds.phyre"]))
    if digest.hexdigest() != "2bf80fe91ac1e0b8d028b216f28432a45b56ba45a7ff4ea4fd9d606110274dec":
        raise ValueError("Mission Select textures changed")

    bank = read("new_uspc/event/obj_ps3/mi/missionsel/missionsel.bin")
    chunk = u32(raw, 4)
    with tempfile.TemporaryDirectory(dir=fixture.resolve(strict=True).parent) as directory:
        packet = Path(directory) / "missionsel.bin"
        with packet.open("wb") as out:
            # Pinned .text has RVA 0x1000 and file offset 0x400.
            for rva in (0x335340, 0x3350a0, 0x313a30):
                out.write(exe[rva - 0xc00:rva - 0xc00 + 16])
            out.write(raw[chunk:chunk + 0xd84])
            out.write(read("jppc/ffx2_encoding/ffx2sjistbl_us.bin"))
            for index in (97, 161, 162, 163, 164, 165, 177, 265, 266):
                packed = u32(bank, 8 * index)
                offset = (packed & 0xffff) | ((packed >> 4) & 0x30000)
                end = bank.index(0, offset, offset + 256)
                out.write(bank[offset:end + 1].ljust(256, b"\0"))
        subprocess.run([str(fixture.resolve()), str(packet)], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=Path)
    parser.add_argument("--game", type=Path)
    args = parser.parse_args()
    if args.game is None:
        args.game = Path(subprocess.check_output(
            ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(ROOT / "tools/find_game.ps1")],
            text=True).strip())
    replay(args.game, args.fixture)
