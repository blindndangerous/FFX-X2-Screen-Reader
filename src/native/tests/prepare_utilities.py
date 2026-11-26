"""Stage real archived bytecode for isolated native utility fixtures."""
import json
import hashlib
import os
import re
import struct
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/"Docs/Scripts/Offline"))
from evidence_paths import evidence_root, evidence_relative
EVIDENCE=evidence_root()
e=EVIDENCE/"offline-output/FFX/20261003_audit"
scripts=["bsyt0100","klyt1000","djyt0600","mcyt0500","bvyt1100","dome0700","bvyt0900","mtgz0700"]

def read_events(path, wanted):
    """Read the generated maps index one event at a time (the full index exceeds 200 MB)."""
    decoder = json.JSONDecoder()
    found = {}
    with path.open(encoding="utf8") as source:
        # extract_maps writes the events array after the archive metadata.
        prefix = ""
        for chunk in iter(lambda: source.read(1024 * 1024), ""):
            prefix += chunk
            start = re.search(r'"events"\s*:\s*\[', prefix)
            if start:
                buffer = prefix[start.end():]
                break
        else:
            raise ValueError("Missing events array in maps index")
        while len(found) < len(wanted):
            buffer = buffer.lstrip()
            if buffer.startswith("]"):
                break
            if buffer.startswith(","):
                buffer = buffer[1:].lstrip()
            try:
                event, end = decoder.raw_decode(buffer)
            except json.JSONDecodeError:
                more = source.read(1024 * 1024)
                if not more:
                    raise
                buffer += more
                continue
            name = event["script"]
            if name in wanted and name not in found:
                found[name] = {key: event[key] for key in ("code", "source", "sha256")}
            buffer = buffer[end:]
    missing = wanted.difference(found)
    if missing:
        raise ValueError(f"Missing utility scripts: {sorted(missing)}")
    return found

maps=read_events(e/"maps_v3.json",set(scripts)|{"cdsp0000"})
target=Path(os.environ.get("TEST_BUILD") or EVIDENCE/"test-build")
target.mkdir(parents=True,exist_ok=True)
for script in scripts:
    event=maps[script]
    (target/(script+".bin")).write_bytes(bytes.fromhex(event["code"]))
sys.path.insert(0,str(ROOT/"Docs/Scripts/Offline"))
from cloister_inventory import script_chunk, declarations
event=maps["cdsp0000"]
source=e/"files"/event["source"]
archive=source.read_bytes()
assert hashlib.sha256(archive).hexdigest()==event["sha256"]
atel=script_chunk(archive)
header=struct.unpack_from("<I",atel,0x38)[0]
rows=declarations(atel,header)
assert any(r["raw_low"]==0x20000a00 and r["raw_high"]==1 for r in rows)
assert not any(r["raw_low"]==0x280 and r["raw_high"]==1 for r in rows)
(target/"cdsp0000_atel.bin").write_bytes(atel)
(target/"cdsp0000_provenance.json").write_text(json.dumps({
    "source":str(evidence_relative(source,EVIDENCE)),"source_sha256":event["sha256"],
    "atel_sha256":hashlib.sha256(atel).hexdigest(),"atel_bytes":len(atel),
    "worker0_header":header,"worker0_declarations":rows},indent=2)+"\n",encoding="utf8")
print("Staged eight archived bytecode fixtures and original Salvage Ship ATEL/declarations; no game access.")
