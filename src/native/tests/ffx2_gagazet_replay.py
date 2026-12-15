"""Check installed Floating Ruins events and replay the mission route."""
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
        bank = read(f"new_uspc/event/obj_ps3/mt/{name}/{name}.bin")
        packed = u32(bank, 8 * index)
        offset = (packed & 0xffff) | ((packed >> 4) & 0x30000)
        return bank[offset:bank.index(b"\0", offset)]

    event = script("mtgz1200", 96297, 107)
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
