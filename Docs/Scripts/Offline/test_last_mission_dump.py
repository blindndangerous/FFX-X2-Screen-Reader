"""Synthetic Last Mission kernel-table parser checks; no game data needed."""
import struct
import unittest
from types import SimpleNamespace
from unittest.mock import patch

import last_mission_dump
from last_mission_dump import decode_text, parse_table, render_table


def make_table():
    # Two disjoint ID ranges with a two-byte gap between their record blocks.
    header = bytearray(0x0C + 2 * 0x14)
    struct.pack_into("<I", header, 0, 2)
    ranges = [(1, 2, 4, 14, len(header)), (7, 7, 2, 2, len(header) + 12)]
    for i, row in enumerate(ranges):
        struct.pack_into("<5I", header, 0x0C + i * 0x14, *row)
    records = bytearray(14)
    struct.pack_into("<HHHH", records, 0, 0, 3, 3, 0xffff)
    struct.pack_into("<HH", records, 4, 6, 0)
    struct.pack_into("<H", records, 12, 0)
    return bytes(header + records + b"One\x00Two\x00Seven\x00\x06\x000\x00")


class LastMissionDumpTests(unittest.TestCase):
    def test_command_records_expose_distinct_name_label_and_help_fields(self):
        header = struct.pack("<8I", 1, 0, 0, 19, 19, 0x44, 0x44, 0x20)
        record = bytearray(0x44)
        struct.pack_into("<H", record, 0x00, 0x00)
        struct.pack_into("<H", record, 0x08, 0x05)
        struct.pack_into("<H", record, 0x10, 0x0b)
        table = parse_table(header + record + bytes(
            [0x30, 0x31, 0x32, 0x33, 0, 0x34, 0x35, 0x36, 0x37, 0x38, 0, 0x39, 0x3a, 0x3b, 0x3c, 0]))
        rendered = render_table("lm_command", table, list("NameLabelHelp"))
        self.assertIn("ID 19: name=Name | second label=Label | help=Help", rendered)

    def test_multi_range_records_fields_and_unclaimed_pool(self):
        table = parse_table(make_table())
        self.assertEqual([(r.first, r.last) for r in table.ranges], [(1, 2), (7, 7)])
        self.assertEqual(table.record_ids, (1, 2, 7))
        self.assertEqual(table.strings[0][2], b"One")
        self.assertEqual(table.strings[-1][2], b"\x06\x000")
        charset = [chr(0x30 + i) for i in range(256)]
        rendered = render_table("lm_command", table, charset)
        self.assertIn("Unclaimed string pool entries", rendered)
        self.assertIn("Seven", rendered)

    def test_archive_uses_new_uspc_tables_and_jppc_charset(self):
        names = ("player", "monster", "item", "command", "monmagic", "dress",
                 "accesary", "trap", "floorname", "mes", "warehouse")
        entries = []
        for name in names:
            payload = make_table()
            entries.append(SimpleNamespace(name=f"ffx_ps2/ffx2/master/new_uspc/lastmiss/kernel/lm_{name}.bin",
                                           data=payload))
            entries.append(SimpleNamespace(name=f"ffx_ps2/ffx2/master/chpc/lastmiss/kernel/lm_{name}.bin",
                                           data=b"wrong language"))
        entries.extend((
            SimpleNamespace(name="ffx_ps2/ffx2/master/new_uspc/ffx2_encoding/ffx2sjistbl_us.bin",
                            data=b"wrong charset"),
            SimpleNamespace(name="ffx_ps2/ffx2/master/jppc/ffx2_encoding/ffx2sjistbl_us.bin",
                            data="glyphs".encode()),
        ))

        class Archive:
            def __init__(self, _path):
                self.entries = entries

            @staticmethod
            def read(entry):
                return entry.data

        with patch.object(last_mission_dump, "Vbf", Archive):
            tables, charset = last_mission_dump.read_archive("unused.vbf")
        self.assertEqual(len(tables), 11)
        self.assertEqual(tables["lm_command"], make_table())
        self.assertEqual(charset, b"glyphs")

    def test_menu_and_floor_records_keep_their_ids(self):
        header = struct.pack("<8I", 1, 0, 0, 1, 1, 8, 8, 32)
        record = struct.pack("<4H", 0, 0, 2, 0)
        table = parse_table(header + record + bytes([0x30, 0, 0x31, 0]))
        self.assertIn("ID 1: label=A | help=B", render_table("lm_mes", table, ["A", "B"]))
        self.assertIn("ID 1: floor name=A", render_table("lm_floorname", table, ["A", "B"]))
        self.assertEqual(decode_text(bytes([0x32]), ["A"]), "<GLYPH 2>")

    def test_bad_range_count_and_record_bounds_are_rejected(self):
        for raw in (b"\0" * 12, struct.pack("<I", 9) + b"\0" * 8):
            with self.assertRaises(ValueError):
                parse_table(raw)
        broken = bytearray(make_table())
        struct.pack_into("<I", broken, 0x0C + 12, len(broken) + 10)
        with self.assertRaises(ValueError):
            parse_table(bytes(broken))

    def test_game_text_decode_preserves_control_placeholders(self):
        charset = ["A", "B", "é"]
        self.assertEqual(decode_text(bytes([0x30, 0x03, 0x31, 0x01, 0x06, 0x55]), charset),
                         "A\nB<CTRL 01><CTRL 06 55>")
        self.assertEqual(decode_text(bytes([0x06, 0x00, 0x30, 0]), charset), "<CTRL 06 00>A")


if __name__ == "__main__":
    unittest.main()
