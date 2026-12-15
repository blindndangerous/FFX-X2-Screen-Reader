"""Installed collision, event flag and English-page evidence for the mission route."""
from pathlib import Path
import math
from itertools import combinations
import re
import struct
import subprocess
import tempfile


# Independent landing samples. Flags are ATEL bank-zero bytes 99, 9a and 9b.
# Final number, when present, is the required active ATEL crossing.
UPPER = [
    (596, 1, "Jump point"), (555, 1, "Jump point"), (1348, 1, "Jump point"), (540, 1, "Climb point"),
    (549, 1, "Climb point"), (467, 1, "Drop point"), (473, 1, "Drop point"),
    (480, 1, "Gap jump"), (482, 1, "Gap jump"), (485, 1, "Paine ledge", 61),
    (1249, 3, "Stairs"), (1255, 3, "Foot of stairs"), (1271, 3, "Elevator room", 62),
    (521, 7, "Elevator controls"),
    *[(face, 15, f"Base {action} {n}") for n, (face, action) in enumerate([
        (267, "drop"), (142, "drop"), (151, "drop"), (162, "drop"), (95, "drop"),
        (103, "jump"), (1312, "jump"), (185, "climb"), (127, "climb"), (71, "climb"),
        (1472, "climb"), (65, "climb"), (74, "climb")], 1)],
    (1204, 15, "Eastern passage", 64),
    (293, 0x7f, "Race jump"), (1176, 0x7f, "Race drop"), (40, 0x7f, "Race climb"),
    (312, 0x7f, "Entrance jump"), (1461, 0x7f, "Ruins doorway", 65),
    (1452, 0xff, "Ruins interior", 49), (4, 0x60ff, "Outer walkway", 66),
    (783, 0x62ff, "Jump command"), (823, 0x62ff, "Tower climb 1"), (824, 0x62ff, "Tower climb 1"),
    (1259, 0x62ff, "Tower climb 2"), (1319, 0x62ff, "Tower climb 3"),
    (1321, 0x62ff, "Second jump command"), (972, 0x62ff, "End of race", 67), (947, 0x62ff, "End of race", 67),
    (1107, 0x16aff, "Upper jump"), (996, 0x16aff, "Summit climb 1"),
    (1003, 0x16aff, "Summit climb 2"), (1007, 0x16aff, "Summit climb 3"),
    (975, 0x16aff, "Upper landing", 68), (988, 0x56aff, "Summit climb 4"),
    (1013, 0x56aff, "Summit climb 5"), (1018, 0x56aff, "Summit climb 6"),
    (986, 0x56aff, "Summit climb 7"), (983, 0x56aff, "Summit path", 52),
    (983, 0x26aff, "Summit approach", 69),
]
INTERIOR = [
    (52, 0xff, "Hall climb"), (102, 0xff, "First switch climb"),
    (260, 0xff, "Mysterious switch 1"), (322, 0x20ff, "First switch drop"),
    (285, 0x20ff, "Second switch climb"), (336, 0x20ff, "Mysterious switch 2"),
    (383, 0x60ff, "Second switch drop"), (361, 0x60ff, "Passage jump"),
    (441, 0x60ff, "Passage return climb"), (466, 0x60ff, "Pillar jump 1"),
    (2932, 0x60ff, "Pillar jump 2"), (2097, 0x60ff, "Pillar jump 3"),
    (2103, 0x60ff, "Exit climb"), (545, 0x60ff, "Far doorway", 20),
    (577, 0x60ff, "Gallery jump 1"), (2990, 0x60ff, "Gallery side climb"),
    (2972, 0x60ff, "Gallery jump 2"), (1899, 0x60ff, "Gallery jump 3"),
    (656, 0x60ff, "Gallery drop"), (790, 0x60ff, "Gallery climb 1"),
    (1905, 0x60ff, "Gallery climb 2"), (859, 0x60ff, "Gallery climb 3"),
    (919, 0x60ff, "Outer walkway", 22),
]


PATH = [(45, 0x56aff, "Summit", 19), (74, 0x27aff, "Summit", 19)]


def check_mission(read, event, interior, path, call, message, fixture):
    for room, slot, offset in ((event, 11, 0x1958), (interior, 3, 0xc20), (path, 4, 0x528)):
        name = room["script"]
        raw = read(f"jppc/event/obj/mt/{name}/{name}.ebp")[0x40:]
        header = struct.unpack_from("<I", raw, 0x38)[0]
        if (struct.unpack_from("<I", raw, header + 0x14)[0] != offset or
                struct.unpack_from("<II", raw, offset) != (0x20000a00, 1) or
                struct.unpack_from("<II", raw, offset + slot * 8) != (0x01000099, 2)):
            raise ValueError("ATEL bank-zero descriptor changed")
        if room is event and struct.unpack_from("<II", raw, offset + 12 * 8) != (0x0100009b, 1):
            raise ValueError("ATEL race outcome descriptor changed")
    # PUSH index, DUP, indexed read, PUSH mask, OR, indexed write.
    def sets_bit(room, pc, slot, index, mask):
        code = bytes.fromhex(room["code"])
        expected = struct.pack("<BHBBHBHBBH", 0xae, index, 0x2b, 0xa2, slot, 0xae, mask, 3, 0xa3, slot)
        if code[pc-11:pc+3] != expected:
            raise ValueError(f"{room['script']} progress write changed at {pc:#x}")
    for pc, mask in ((0xda28, 2), (0xdbd6, 4), (0xe118, 8), (0xebf3, 32), (0xee78, 128)):
        sets_bit(event, pc, 11, 0, mask)
    for pc in (0xf1ad, 0xf2f3):
        sets_bit(event, pc, 11, 1, 2)
    for pc, mask in ((0x16319, 1), (0x16343, 2), (0xf562, 4)):
        sets_bit(event, pc, 12, 0, mask)
    sets_bit(interior, 0xf9a, 3, 1, 32)
    sets_bit(interior, 0x10f2, 3, 1, 64)
    for pc, index in ((0x1149a, 38), (0x11b36, 47), (0x1169b, 41)):
        call(event, pc, 0x64, 0, index)
        if message(event, index) != b"\x03":
            raise ValueError(f"blank slot-zero page {index} now has content")
    call(event, 0xeb79, 0x64, 1, 4)
    call(event, 0xe798, 0x14a, 3072, 0, 0)
    call(event, 0x159de, 0x11, 210, 0)
    call(event, 0x15b5e, 0x11, 207, 0)
    call(event, 0xf79f, 0x11, 207, 0)
    call(interior, 0x1f7d, 0x11, 179, 3)
    call(interior, 0x1f95, 0x11, 210, 3)
    call(interior, 0x208d, 0x11, 179, 3)
    call(path, 0x19f8, 0x14a, 1281, 0, 0)
    call(path, 0x2b7e, 0x11, 179, 7)
    call(path, 0x2c27, 0x11, 208, 0)
    for room, cases, counts in ((event, UPPER, (1492, 1264)), (interior, INTERIOR, (3031, 1828)),
                                (path, PATH, (204, 157))):
        replay_floor(read, room, cases, counts, fixture)


def replay_floor(read, room, cases, counts, fixture):
    name = room["script"][:6]
    data = read(f"jppc/map/mtgz/{name}/bin/mapout.vpa")
    def word(at):
        return struct.unpack_from("<I", data, at)[0]
    root = word(0x18)
    scale = struct.unpack_from("<f", data, root + 12)[0] / 10
    table = root + word(root + 28)
    faces = struct.unpack_from("<H", data, table + 8)[0]
    vertices = struct.unpack_from("<H", data, root + 10)[0]
    if (faces, vertices) != counts:
        raise ValueError("unexpected mission floor")
    tri, vert = root + word(table + 12), root + word(root + 24)
    mesh = data[tri:tri+16*faces] + data[vert:vert+8*vertices]
    result = bytearray(struct.pack("<IIfI", faces, vertices, scale, len(cases)) + mesh)
    def triangle(index):
        return struct.unpack_from("<6hI", data, tri + 16 * index)
    def point(index):
        return tuple(n / scale for n in struct.unpack_from("<3h", data, vert + 8 * index))
    def center(index):
        return [sum(a) / 3 for a in zip(*(point(k) for k in triangle(index)[:3]))]

    # Independently check the chain. Traverse only the source rim's wall or
    # group-15 span, then ordinary floor to the next test start. A route to
    # a rim alone cannot establish that it leads to the right terrace.
    def connector(index):
        a, b, c = (point(k) for k in triangle(index)[:3])
        return (triangle(index)[6] & 127 == 15 or
                abs((b[0]-a[0])*(c[2]-a[2])-(b[2]-a[2])*(c[0]-a[0])) < .01 or
                any(math.hypot(p[0]-q[0], p[2]-q[2]) < .1*abs(p[1]-q[1])
                    for p, q in combinations((a, b, c), 2)))

    def connected(start, span):
        seen, queue = set(), [start]
        while queue:
            i = queue.pop()
            if i < 0 or i in seen or triangle(i)[6] & 127 == 14 or connector(i) != span:
                continue
            seen.add(i)
            queue.extend(triangle(i)[3:6])
        return seen

    source = Path(__file__).parents[1] / "ffx2_gagazet_steps.inc"
    marks = re.split(r"// (?:Interior|Summit path)\.", source.read_text())
    stops = {}
    for row in marks[{"mtgz12": 0, "mtgz14": 1, "mtgz17": 2}[name]].splitlines():
        if not row.startswith("STOP("):
            continue
        label = row.split('"')[1]
        action = row.split(",")[1]
        stops[label] = action
        if action not in ("Release", "Hold"):
            continue
        a, b = (int(value) for value in row.split("//")[1].split("/"))
        if b not in triangle(a)[3:6]:
            raise ValueError(f"{label} has no adjoining connector")
        start = next(i for i, case in enumerate(cases) if case[2] == label)
        if label == "Passage return climb":
            next_face = 361
        else:
            next_face = next(case[0] for case in cases[start+1:] if case[2] not in (label, "Gallery side climb"))
        landing = connected(next_face, False)
        if (a not in connected(cases[start][0], False) or a in landing or
                not any(j in landing for i in connected(b, True) for j in triangle(i)[3:6])):
            raise ValueError(f"{label} does not connect to landing {next_face}")
        if label == "Passage jump":
            # The pit is 15 units wide. A fall leaves a 40-unit far wall.
            # Check both the recovery floor and the intended far platform.
            far = connected(466, False)
            if (action != "Hold" or 514 not in landing or 525 not in triangle(514)[3:6] or
                    not any(j in far for i in connected(525, True) for j in triangle(i)[3:6]) or
                    not 14 < center(525)[2]-center(b)[2] < 16 or
                    not 39 < center(514)[1]-center(466)[1] < 41):
                raise ValueError("unexpected passage jump profile")
        first, second = (point(k) for k in set(triangle(a)[:3]) & set(triangle(b)[:3]))
        x, y, z, dx, dz = map(float, re.findall(r"-?\d+\.\d+", row.split("{")[1]))
        mid = [(u + v)/2 for u, v in zip(first, second)]
        if (math.dist((x, y, z), mid) > .011 or abs(math.hypot(dx, dz)-1) > .002 or
                (center(a)[0]-x)*dx + (center(a)[2]-z)*dz >= 0 or
                abs((second[0]-first[0])*dx + (second[2]-first[2])*dz) > .05):
            raise ValueError(f"{label} misses takeoff edge {a}/{b}")
    if set(stops) != {case[2] for case in cases}:
        raise ValueError("every route stop needs a replay")
    code = bytes.fromhex(room["code"])
    # Use actual script placements where available. Check XZ containment
    # and interpolated height so vertically overlapping floors cannot pass.
    starts = {}
    if name == "mtgz12":
        for face, pc in ((596, 0x11f), (555, 0x39a), (549, 0x400), (473, 0x44f),
                         (267, 0x9c3), (293, 0xb50), (823, 0xfe0), (972, 0x111a)):
            if code[pc:pc+9:3] != b"\xaf"*3:
                raise ValueError(f"missing player coordinates at {pc:#x}")
            starts[face] = [room["workers"][0]["floats"][struct.unpack_from("<H", code, i+1)[0]]
                            for i in range(pc, pc+9, 3)]
    entrances = {"mtgz12": [(4, 3)], "mtgz14": [(52, 0), (577, 3)], "mtgz17": [(45, 0)]}
    for face, entry in entrances[name]:
        starts[face] = [room["entrances"][entry][k] for k in "xyz"]
    for face, (x, y, z) in starts.items():
        a, b, c = (point(k) for k in triangle(face)[:3])
        det = (b[2]-c[2])*(a[0]-c[0]) + (c[0]-b[0])*(a[2]-c[2])
        u = ((b[2]-c[2])*(x-c[0]) + (c[0]-b[0])*(z-c[2])) / det
        v = ((c[2]-a[2])*(x-c[0]) + (a[0]-c[0])*(z-c[2])) / det
        delta = abs(y - (u*a[1] + v*b[1] + (1-u-v)*c[1]))
        if min(u, v, 1-u-v) < -.003 or delta > (2.5 if face == 4 else .03):
            raise ValueError(f"placement no longer over face {face}")
    for face, flags, label, *trigger in cases:
        action = stops[label]
        local, kind, line = 0, 0, [0.] * 6
        if trigger:
            local, = trigger
            worker = room["workers"][local]
            kind = worker["type"]
            pc = 0x2b9c if name == "mtgz17" else worker["entries"][3 if kind == 5 else 0]
            if (kind != (5 if local >= 61 else 2) or code[pc+18:pc+21] != b"\xd8\x54\x00" or
                    code[pc:pc+18:3] != b"\xaf"*6):
                raise ValueError(f"unrecognized crossing {local}")
            line = [worker["floats"][struct.unpack_from("<H", code, i+1)[0]] for i in range(pc, pc+18, 3)]
        suffix = {"Hold": ". Hold Z on approach", "Release": ". Approach without holding Z"}.get(action, "")
        result.extend(struct.pack("<4HI9f96s", face, local, kind, action == "ExitLine", flags,
                                  *starts.get(face, center(face)), *line, (label+suffix).encode("ascii")))
    with tempfile.TemporaryDirectory(dir=fixture.resolve(strict=True).parent) as directory:
        packet = Path(directory) / "mission.bin"
        packet.write_bytes(result)
        subprocess.run([str(fixture.resolve()), "--ruins", str(packet)], check=True, cwd=directory)
