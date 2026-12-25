"""Check the remaining field resident names against an installed FFX2_Data.vbf."""
import argparse
from collections import defaultdict
from pathlib import Path
import re
import sys

sys.dont_write_bytecode = True
from ffx2_chapter1_replay import NATIVE, Vbf, instructions, parse_event
from ffx2_chapter2_replay import uses_model

ROW = re.compile(r'\{"(\w+)", (\d+), (\d+), (\d+), "([cn]\d{3})", L"([^"]+)"\},')


def require(condition, key):
    if not condition:
        raise ValueError(f"unexpected field resident data at {key}")


def existing_labels():
    """Labels the chapter tables already give, keyed by script and code size."""
    labels = defaultdict(dict)
    for path in NATIVE.glob("ffx2_chapter*_actors.inc"):
        for name, length, _, local, _, label in ROW.findall(path.read_text(encoding="utf8")):
            labels[name, int(length)][int(local), label] = label
    return labels


def replay(path):
    lines = [line for line in (NATIVE / "ffx2_field_actors.inc").read_text(encoding="utf8").splitlines()
             if not line.startswith("//")]
    rows = [ROW.fullmatch(line.strip()) for line in lines]
    require(all(rows), [line for line, row in zip(lines, rows) if not row][:1])
    rows = [(n, int(size), int(count), int(local), model, label)
            for n, size, count, local, model, label in (row.groups() for row in rows)]

    archive = Vbf(path)
    index = {entry.name: entry for entry in archive.entries}
    events = {}
    for name in {row[0] for row in rows}:
        stem = f"{name[:2]}/{name}/{name}"
        events[name] = parse_event(archive.read(index[f"ffx_ps2/ffx2/master/jppc/event/obj/{stem}.ebp"]))

    old = existing_labels()
    seen, names = set(), defaultdict(dict)
    for name, length, count, local, model, label in rows:
        key = name, local, model
        require(key not in seen, (key, "duplicate"))
        seen.add(key)
        event = events[name]
        workers = event["workers"]
        require((event["script"], len(event["code"]) // 2, len(workers), workers[local]["type"])
                == (name, length, count, 1), key)
        require(len(instructions(event, local, 2)) > 1, (key, "Talk"))
        value = "cmnawf".index(model[0]) * 0x1000 + int(model[1:])
        require(any(uses_model(instructions(event, local, j), value)
                    for j in range(len(workers[local]["entries"]))), (key, "model"))
        # One label per resident. A second model on the same worker shares it.
        owner = names[name, length].setdefault(label, local)
        require(owner == local, (key, label))
        require(all(l == local for l, text in old[name, length] if text == label), (key, label, "chapter"))
    print(f"PASS field residents. {len(events)} scripts, {len(rows)} model bindings, "
          f"{len({(r[0], r[3]) for r in rows})} residents.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="Path to FFX2_Data.vbf")
    replay(parser.parse_args().archive)
