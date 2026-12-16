"""Check installed mission HUDs and replay the Floating Ruins route."""
from pathlib import Path
import argparse
import struct
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "Docs/Scripts/Offline"))
from extract_maps import parse_event, u16, u32
from vbf import Vbf
from ffx2_gagazet_route_replay import check_mission
from ffx2_story_replay import check_story
from ffx2_optional_replay import check_optional


def check_duty(read, call, message, rooms):
    offset, length = struct.unpack_from("<II", rooms, 8 * 88)
    if rooms[offset:offset + length].rstrip(b"\0") != b"guad0700":
        raise ValueError("unexpected room 88")
    raw = read("jppc/event/obj/gu/guad0700/guad0700.ebp")
    event = parse_event(raw)
    code = bytes.fromhex(event["code"])
    chunk = raw[u32(raw, 4):]
    if (event["script"], len(code), len(event["workers"]), event["workers"][0]["type"],
            u32(chunk, 0x38), u32(chunk, 0x20), u32(chunk, 0x30)) != (
            "guad0700", 49853, 20, 1, 0x88, 0xd2d4, 0xb34):
        raise ValueError("unexpected Duty Calls script identity")
    for local in (0, 8, 11):
        header = u32(chunk, 0x38 + local * 4)
        if u32(chunk, header + 0x14) != 0x4d0:
            raise ValueError(f"unexpected worker {local} variable table")
    for index, offset in ((14, 0x20), (15, 0x24), (17, 0x30)):
        if struct.unpack_from("<II", chunk, 0x4d0 + index * 8) != (0x5c000000 + offset, 1):
            raise ValueError(f"unexpected Duty Calls descriptor {index}")
    for pc, slot, index in ((0x936a, 1, 6), (0x1d78, 2, 3), (0x96c8, 3, 7),
                            (0x1db5, 5, 4), (0x1deb, 5, 5)):
        call(event, pc, 0x64, slot, index)
    controls, hud = message(event, 3), message(event, 7)
    if (len(controls), controls[3:5], controls[23:25], len(hud), hud[73:75], hud[102:104]) != (
            36, b"\x0b\x40", b"\x0b\x35", 109, b"\x12\x31", b"\x12\x30"):
        raise ValueError("unexpected Duty Calls controls or HUD tokens")
    # CALL 009e sets the two persistent numeric values at open and after
    # each of the nine input branches. Check the operand types, not text.
    for index, variable in enumerate((15, 14)):
        args = b"".join(struct.pack("<BH", 0xae, n) for n in (3, index, 0x2c))
        setter = args + struct.pack("<BHBH", 0x9f, variable, 0xd8, 0x9e)
        if code.count(setter) != 10:
            raise ValueError(f"unexpected score setter count for variable {variable}")
    for pc, spot in ((0x1e47, 5), (0x2aab, 6), (0x372d, 7), (0x43af, 8), (0x501b, 0),
                     (0x5c7b, 2), (0x68db, 3), (0x753b, 4), (0x8187, 1)):
        if code[pc-3:pc+3] != struct.pack("<BHBH", 0xae, spot, 0xa0, 17):
            raise ValueError(f"unexpected selection at {pc:#x}")
        call(event, pc + 60, 0x800f, spot + 1)
    for pc, variable, threshold in ((0x8dc9, 14, 15), (0x8e7a, 15, 32)):
        if code[pc:pc+7] != struct.pack("<BHBHB", 0x9f, variable, 0xae, threshold, 0x0e):
            raise ValueError(f"unexpected Duty Calls threshold at {pc:#x}")
    print("PASS: installed Duty Calls room, HUD, score setters, nine selections and results.")


def replay(path, fixture):
    archive = Vbf(path)
    entries = {entry.name: entry for entry in archive.entries}

    def read(name):
        return archive.read(entries["ffx_ps2/ffx2/master/" + name])

    def script(name, length, count):
        event = parse_event(read(f"jppc/event/obj/mt/{name}/{name}.ebp"))
        if (event["script"], len(bytes.fromhex(event["code"])), len(event["workers"])) != (name, length, count):
            raise ValueError(f"unexpected script identity for {name}")
        return event

    def call(event, pc, opcode, *args):
        code = bytes.fromhex(event["code"])
        stack = b"".join(struct.pack("<BH", 0xae, arg) for arg in args)
        if code[pc - len(stack):pc + 3] != stack + struct.pack("<BH", 0xd8, opcode):
            raise ValueError(f"{event['script']} unexpected CALL at {pc:#x}")

    def message(event, index):
        name = event["script"]
        bank = read(f"new_uspc/event/obj_ps3/{name[:2]}/{name}/{name}.bin")
        packed = u32(bank, 8 * index)
        offset = (packed & 0xffff) | ((packed >> 4) & 0x30000)
        return bank[offset:bank.index(b"\0", offset)]

    rooms = archive.read(entries["ffx_ps2/ffx2/proj/event/jp/header/eventid.bin"])
    check_duty(read, call, message, rooms)
    check_story(read, call, message, rooms)
    check_optional(read, call, message, rooms)
    event = script("mtgz1200", 96297, 107)
    for pc in (0x158e5, 0x15946):
        call(event, pc, 0x64, 4, 9)
    jump = message(event, 9)
    if len(jump) != 10 or jump[3:5] != b"\x0b\x36":
        raise ValueError("unexpected Floating Ruins jump prompt")
    interior = script("mtgz1400", 11916, 50)
    path = script("mtgz1700", 11433, 21)
    summit = script("mtgz1500", 9507, 18)
    for index, pc in enumerate((0x10f21, 0x10f64, 0x10fa7, 0x10fea), start=29):
        call(event, pc, 0x64, 1, index)
        if b"\x0b\x36" not in message(event, index):
            raise ValueError(f"missing action binding in tutorial {index}")
    call(event, 0xfb69, 0x262, 360, 0)
    for room, pc, start, index in ((event, 0xfb8a, 0xfbb4, 5), (event, 0xfbea, 0xfc02, 5),
                                   (interior, 0x13a9, 0x13c1, 3)):
        call(room, pc, 0x64, 3, index)
        call(room, start, 0x264, 4)
        if message(room, index) != bytes.fromhex("03 09 30 03 0a 88 12 e2"):
            raise ValueError(f"{room['script']} unexpected clock token")
    for room, load, show, flag, close in ((event, 0xeb37, 0xeb4c, 6, 0xeba6),
                                          (summit, 0x14d6, 0x14eb, 5, 0x14f7),
                                          (summit, 0x18b8, 0x18cd, 5, 0x18d9)):
        call(room, load, 0xdb, 718)
        call(room, show, 0x17a, flag)
        call(room, close, 0x17a, 8)
    call(summit, 0x24af, 0x11, 207, 1)
    check_mission(read, event, interior, path, call, message, fixture)
    workers = event["workers"]
    code = bytes.fromhex(event["code"])

    def coordinates(local, pc, count):
        offsets = range(pc, pc + count * 3, 3)
        if any(code[i] != 0xaf for i in offsets):
            raise ValueError(f"expected float literals at {pc:#x}")
        return [workers[local]["floats"][u16(code, i + 1)] for i in offsets]

    floor = read("jppc/map/mtgz/mtgz12/bin/mapout.vpa")
    root = u32(floor, 0x18)
    scale = struct.unpack_from("<f", floor, root + 0xc)[0] / 10
    data = root + u32(floor, root + 0x1c)
    faces, vertices = u16(floor, data + 8), u16(floor, root + 0xa)
    tri, vert = root + u32(floor, data + 0xc), root + u32(floor, root + 0x18)
    if (faces, vertices) != (1492, 1264) or max(tri + 16 * faces, vert + 8 * vertices) > len(floor):
        raise ValueError("unexpected Floating Ruins collision mesh")
    mesh = floor[tri:tri + 16 * faces] + floor[vert:vert + 8 * vertices]

    # Scripted arrival, first jump destination, then the preceding story line.
    # These are independent route starts, never a simulated physical jump.
    starts = {56: coordinates(0, 0x11f, 3), 58: coordinates(0, 0x39a, 3),
              60: coordinates(59, workers[59]["entries"][3], 3)}
    with tempfile.TemporaryDirectory(dir=fixture.resolve(strict=True).parent) as directory:
        packet = Path(directory) / "crossing.bin"
        for local, start in starts.items():
            worker = workers[local]
            pc = worker["entries"][3]
            if worker["type"] != 5 or code[pc + 18:pc + 21] != b"\xd8\x54\x00":
                raise ValueError(f"unexpected line setter for local {local}")
            line = coordinates(local, pc, 6)
            packet.write_bytes(struct.pack("<III10f", local, faces, vertices, scale, *start, *line) + mesh)
            result = subprocess.run([str(fixture.resolve()), str(packet)], check=True, text=True,
                                    stdout=subprocess.PIPE, cwd=directory)
            if not result.stdout.startswith(f"Crossing {local}, {faces} faces, {vertices} vertices: "):
                raise ValueError(f"fixture did not replay local {local}")
            print(result.stdout.strip())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, nargs="?")
    parser.add_argument("fixture", type=Path)
    args = parser.parse_args()
    if args.archive is None:
        finder = Path(__file__).resolve().parents[3] / "tools/find_game.ps1"
        game = subprocess.check_output(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass",
                                        "-File", str(finder)], text=True).strip()
        args.archive = Path(game) / "data/FFX2_Data.vbf"
    replay(args.archive, args.fixture)
