"""Print decoded Last Mission kernel tables for offline evidence only.

Output goes to stdout. Point source at an extracted kernel directory or
the VBF archive; provide the US UTF-8 glyph table with --charset when using a
directory.
"""
import argparse
from dataclasses import dataclass
from pathlib import Path
import struct
import sys

from vbf import Vbf

MAX_RANGES = 8
MAX_TABLE_BYTES = 64 * 1024 * 1024
RANGE_SIZE = 0x14
HEADER_SIZE = 0x0C
KNOWN_FIELDS = {
    "lm_floorname": ((0x00, "floor name"),),
    "lm_mes": ((0x00, "label"), (0x04, "help")),
    "lm_monmagic": ((0x00, "name"),),
    "lm_player": ((0x00, "name"), (0x04, "description")),
    "lm_warehouse": ((0x00, "name"), (0x04, "description")),
    "lm_item": ((0x00, "name"), (0x08, "help")),
    "lm_accesary": ((0x00, "name"), (0x04, "short effect"), (0x08, "help")),
    "lm_dress": ((0x00, "name"), (0x04, "short effect"), (0x08, "description")),
    "lm_trap": ((0x00, "name"), (0x04, "short effect"), (0x08, "description")),
    "lm_monster": ((0x00, "name"),),
    "lm_command": ((0x00, "name"), (0x08, "second label"), (0x10, "help")),
}


@dataclass(frozen=True)
class Range:
    first: int
    last: int
    record_size: int
    data_size: int
    data_offset: int
    string_base: int
    string_end: int


@dataclass(frozen=True)
class Table:
    raw: bytes
    ranges: tuple
    record_ids: tuple
    strings: tuple


def decode_text(data, charset):
    """Mirror ffx2_text.cpp's byte mapping while retaining control evidence."""
    out = []
    at = 0
    while at < len(data):
        byte = data[at]
        if byte == 0:
            break
        if byte >= 0x30:
            index = byte - 0x30
            out.append(charset[index] if index < len(charset) else f"<GLYPH {index:X}>")
            at += 1
        elif byte == 0x03:
            out.append("\n")
            at += 1
        elif byte == 0x04:
            size = 3 if at + 1 < len(data) and data[at + 1] <= 0x2F else 2
            out.append("<CTRL " + " ".join(f"{b:02X}" for b in data[at:at + size]) + ">")
            at += size
        elif byte in (0x01, 0x02, 0x05):
            out.append(f"<CTRL {byte:02X}>")
            at += 1
        elif byte >= 0x2C:
            if at + 1 >= len(data):
                out.append(f"<CTRL {byte:02X}>")
                break
            next_byte = data[at + 1]
            if next_byte >= 0x30:
                index = (byte - 0x2B) * 0xD0 + next_byte - 0x30
                out.append(charset[index] if index < len(charset) else f"<GLYPH {index:X}>")
            else:
                out.append(f"<CTRL {byte:02X} {next_byte:02X}>")
            at += 2
        else:
            if at + 1 < len(data):
                out.append(f"<CTRL {byte:02X} {data[at + 1]:02X}>")
                at += 2
            else:
                out.append(f"<CTRL {byte:02X}>")
                at += 1
    return "".join(out)


def text_end(data, start=0):
    """Find the NUL terminator without mistaking a control argument for it."""
    at = start
    while at < len(data):
        byte = data[at]
        if byte == 0:
            return at
        if byte == 0x04:
            at += 3 if at + 1 < len(data) and data[at + 1] <= 0x2F else 2
        elif 0x06 <= byte <= 0x2F:
            at += 2
        else:
            at += 1
    return None


def parse_table(raw):
    if len(raw) < HEADER_SIZE or len(raw) > MAX_TABLE_BYTES:
        raise ValueError("Invalid table size")
    count, = struct.unpack_from("<I", raw)
    if not 0 < count <= MAX_RANGES or len(raw) < HEADER_SIZE + count * RANGE_SIZE:
        raise ValueError("Invalid range count or truncated range table")
    ids = []
    ranges = []
    for i in range(count):
        first, last, stride, data_size, data_offset = struct.unpack_from(
            "<5I", raw, HEADER_SIZE + i * RANGE_SIZE)
        end = data_offset + data_size
        if first > last or last > 0xFFF or stride < 2 or stride > 0x200:
            raise ValueError("Invalid ID range or record size")
        if data_offset < HEADER_SIZE + count * RANGE_SIZE or end > len(raw):
            raise ValueError("Record data outside table")
        records_size = (last - first + 1) * stride
        if records_size > data_size:
            raise ValueError("Record range exceeds its data block")
        ranges.append(Range(first, last, stride, data_size, data_offset, end, len(raw)))
        ids.extend(range(first, last + 1))
    if len(set(ids)) != len(ids):
        raise ValueError("Overlapping record IDs")
    boundaries = {len(raw), *(r.data_offset for r in ranges), *(r.string_base for r in ranges)}
    ends = {r.string_base: min((end for end in boundaries if end > r.string_base), default=len(raw))
            for r in ranges}
    ranges = [Range(r.first, r.last, r.record_size, r.data_size, r.data_offset,
                    r.string_base, ends[r.string_base]) for r in ranges]
    strings = []
    seen_pools = set()
    for r in ranges:
        if r.string_base in seen_pools:
            continue
        seen_pools.add(r.string_base)
        pool = raw[r.string_base:r.string_end]
        at = 0
        while at < len(pool):
            pool_end = text_end(pool, at)
            if pool_end is None:
                raise ValueError("Unterminated string pool entry")
            if pool_end > at:
                strings.append((r.string_base, at, pool[at:pool_end]))
            at = pool_end + 1
    return Table(raw, tuple(ranges), tuple(ids), tuple(strings))


def render_table(name, table, charset):
    out = [f"=== {name} ({len(table.record_ids)} records; {len(table.ranges)} ranges; "
           f"{len(table.strings)} pool strings) ==="]
    out.extend(f"Range {i + 1}: IDs {r.first}-{r.last}, record size 0x{r.record_size:X}, "
               f"data size 0x{r.data_size:X}, data offset 0x{r.data_offset:X}"
               for i, r in enumerate(table.ranges))
    known = KNOWN_FIELDS.get(name, ())
    claimed = set()
    for record_id in table.record_ids:
        selected = next(r for r in table.ranges if r.first <= record_id <= r.last)
        pool = table.raw[selected.string_base:selected.string_end]
        record_at = selected.data_offset + (record_id - selected.first) * selected.record_size
        fields = []
        for offset, label in known:
            if offset + 2 > selected.record_size:
                continue
            string_offset, = struct.unpack_from("<H", table.raw, record_at + offset)
            if string_offset >= len(pool):
                continue
            end = text_end(pool, string_offset)
            if end is None:
                continue
            claimed.add((selected.string_base, string_offset))
            fields.append(f"{label}={decode_text(pool[string_offset:end], charset)}")
        out.append(f"ID {record_id}: " + (" | ".join(fields) if fields else "(no statically named string fields)"))
    out.append("Unclaimed string pool entries (record field unknown):")
    for string_base, offset, value in table.strings:
        if (string_base, offset) not in claimed:
            out.append(f"  pool@0x{string_base:X} +0x{offset:X}: {decode_text(value, charset)}")
    return "\n".join(out)


def read_archive(path):
    reader = Vbf(path)
    wanted = {}
    charset = None
    for entry in reader.entries:
        normalized = entry.name.replace("\\", "/").lower()
        if "/new_uspc/lastmiss/kernel/" in normalized and Path(normalized).name.startswith("lm_") and normalized.endswith(".bin"):
            wanted[Path(normalized).stem] = reader.read(entry)
        if normalized.endswith("/jppc/ffx2_encoding/ffx2sjistbl_us.bin"):
            charset = reader.read(entry)
    if len(wanted) != 11 or charset is None:
        raise ValueError(f"VBF needs 11 LM kernel tables and the US charset; found {len(wanted)} tables")
    return wanted, charset


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="extracted LM kernel directory or VBF archive")
    parser.add_argument("--charset", type=Path, help="US UTF-8 glyph table (required for a directory)")
    args = parser.parse_args(argv)
    if args.source.is_dir():
        if not args.charset:
            parser.error("--charset is required when source is a directory")
        tables = {path.stem: path.read_bytes() for path in args.source.glob("lm_*.bin")}
        charset_data = args.charset.read_bytes()
    else:
        tables, charset_data = read_archive(args.source)
    if set(tables) != {"lm_player", "lm_monster", "lm_item", "lm_command", "lm_monmagic",
                       "lm_dress", "lm_accesary", "lm_trap", "lm_floorname", "lm_mes", "lm_warehouse"}:
        raise ValueError(f"Expected all 11 LM tables; found {len(tables)}")
    charset = list(charset_data.decode("utf-8"))
    for name, raw in sorted(tables.items()):
        print(render_table(name, parse_table(raw), charset))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError) as error:
        print(f"last_mission_dump: {error}", file=sys.stderr)
        raise SystemExit(2)
