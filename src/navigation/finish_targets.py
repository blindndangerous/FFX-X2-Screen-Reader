"""Bind offline navigation outcomes to labels and generate native catalogs.

User-authorized ATEL inference: repeated speaker headers, unambiguous named
models, service calls, and trial roles. Ambiguous identities get useful role
labels. Never identify an NPC from a name merely mentioned in dialogue.
"""

from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Docs/Scripts/Offline"))
# Game-source inputs/exports live outside every Git tree.
from evidence_paths import evidence_path
from field_text import TextEvidence
from infer_npcs import read_models, worker_models
from identity_labels import (npc_identity, event_identity, object_identity, model_identity,
    model_kind, MODEL_ASSETS, interaction_texts, service_identity, SAVE_SPHERE_MODELS, PARTY)

EVIDENCE = evidence_path(ROOT / "Docs/Scripts/Offline/output/FFX/20261003_audit")
CATEGORY = {"Exit":1,"Event":2,"Save Sphere":3,"Treasure Chest":4,"NPC":5,"Object":6,"Shop":7}
GENERATED = "// Generated file. Do not edit. Run python -B src/navigation/finish_targets.py\n"

# These authored exits have no warp in the scanned player-entry graph.
TRIAL_EXITS = {("bsyt0100", 30), ("dome0700", 33)}

TRIAL_LABELS = {
 "bsyt0100":{7:"Pedestal",16:"Destruction Sphere treasure",30:"Exit to the antechamber",
   37:"Entry glyph",38:"Door glyph",39:"Glyph Sphere recess",40:"Door sphere recess 1",
   41:"Door sphere recess 2",42:"Hidden sphere recess",43:"Destruction Sphere",
   44:"Pedestal sphere recess",45:"Wall symbols",46:"Besaid Sphere recess"},
 "klyt1000":{6:"Pedestal",7:"Destruction Sphere treasure",28:"Entry Kilika Sphere",
   29:"Entry door recess",30:"Side-wall storage recess 1",31:"Wall glyph recess",32:"Side-wall storage recess 2",
   33:"Fire chamber wall recess",34:"Destruction Sphere",35:"Lower Kilika Sphere recess",
   36:"Antechamber door recess",37:"Exit to the antechamber",41:"Pedestal reset tile"},
 "djyt0600":{1:"Pedestal",6:"Upper pedestal",24:"Destruction Sphere treasure",61:"Gap switch",62:"Destruction Sphere recess",63:"Central lift",64:"Hidden glyph",66:"Exit to the antechamber",67:"Pedestal reset tile"},
 "mcyt0500":{1:"Pedestal",46:"Main floor pedestal reset tile",47:"Upper walkway pedestal reset tile",19:"Destruction Sphere treasure",45:"Exit to the antechamber"},
 "bvyt1100":{13:"Rail pedestal",16:"Destruction Sphere treasure",17:"Second treasure chest",56:"Exit to the antechamber"},
 "dome0700":{32:"Destruction Sphere treasure",33:"Trial encounter",41:"Lift to the Chamber of the Fayth",42:"Exit to the trial encounter",
   44:"Pattern pedestal",45:"Pattern pedestal",46:"Pattern pedestal",47:"Pattern pedestal",
   48:"Kilika Sphere source",49:"Besaid Sphere source and treasure recess",50:"Destruction Sphere",
   51:"Kilika pedestal recess",52:"Besaid pedestal recess"},
}
# Distinguish authored trial controls by native worker order. These numbers do
# not infer compass directions or human identities from unverified models.
TRIAL_LABELS["djyt0600"].update({48:"Entry sphere recess 1",49:"Entry sphere recess 2",50:"Door sphere recess 1",51:"Door sphere recess 2",
    52:"Charging wall recess 1",53:"Charging wall recess 2",54:"Charged Sphere door recess",55:"Left circuit recess",
    **{w:f"Upper pedestal {w-55}" for w in range(56,61)}})
TRIAL_LABELS["mcyt0500"].update({37:"Upper Macalania Sphere recess",38:"Ramp Macalania Sphere recess",39:"Central Glyph Sphere recess",40:"Lower treasure sphere recess",41:"Lower Glyph Sphere reveal recess",42:"Revealed Macalania Sphere",43:"Lower bridge support recess"})
TRIAL_LABELS["bvyt1100"].update({30:"Upper Bevelle Sphere source",31:"Upper rail power recess",32:"Lower Bevelle Sphere source",33:"Glyph Sphere source and Destruction Sphere destination",34:"Lower rail power recess",35:"Glyph Sphere barrier recess",36:"Destruction Sphere source",37:"Upper platform sphere recess"})
TRIAL_LABELS["dome0700"].update({w:f"Pattern pedestal {w-43}" for w in range(44,48)})
TRIAL_LABELS["dome0700"].update({53:"First chamber pattern display",54:"Main chamber pattern display",
    56:"Trial floor activation tile",84:"Return puzzle completion tile"})
TRIAL_LABELS["dome0700"].update({r['worker']:r['label'] for r in
    json.loads((ROOT/'src/puzzles/zanarkand_glyphs.json').read_text(encoding='utf8'))['glyphs']})

def clean(text):
    return re.sub(r"\s+", " ", re.sub(r"<[^>]*>", "", text)).strip()

def catalog_parts(files, stem, rows):
    includes = []
    for part, start in enumerate(range(0, len(rows), 350)):
        filename = f"{stem}_{part}.inc"
        files[filename] = "\n".join(rows[start:start+350]) + "\n"
        includes.append(f'#include "{filename}"')
    return "\n".join(includes)


def build_catalog():
    audit = json.loads((EVIDENCE / "navigation_targets.json").read_text(encoding="utf8"))
    maps = json.loads((EVIDENCE / "maps_v3.json").read_text(encoding="utf8"))
    events = {e["source"]:e for e in maps["events"]}
    npc = {(r["source"],r["worker"]):r for r in json.loads((EVIDENCE / "npc_inference.json").read_text(encoding="utf8"))["workers"]}
    # Older proposals discarded anyone activated as a player in ANY entry.
    # Party members can still have genuine talk entries. Keep their model
    # evidence here; the runtime separately excludes the actual player actor.
    calls_by_worker = {(r["source"],r["worker"]):r["calls"] for r in
        json.loads((EVIDENCE / "npc_calls.json").read_text(encoding="utf8"))}
    text = TextEvidence(EVIDENCE / "text")
    catalog = read_models()
    rows, scripts, records = [], [], []
    for record in sorted(audit, key=lambda r:(r["script"], r["source"])):
        event = events[record["source"]]
        source = EVIDENCE / "files" / record["source"]
        if hashlib.sha256(source.read_bytes()).hexdigest() != record["sha256"]:
            raise ValueError("Navigation source hash changed")
        strings = text.field_strings(source)
        targets = {r["worker"]:r for r in record["targets"]}
        overrides = TRIAL_LABELS.get(record["script"], {})
        for worker in overrides:
            if worker >= len(event["workers"]): raise ValueError("Trial role outside script")
            category = "Exit" if (record["script"], worker) in TRIAL_EXITS else "Object"
            targets.setdefault(worker,dict(worker=worker,category=category,room=-1,calls=[],rootCalls=[],entries=[2],limited=False))
        start = len(rows)
        for worker, target in sorted(targets.items()):
            key = record["source"], worker
            n = npc.get(key, {})
            calls = calls_by_worker.get(key, [])
            models = set(n["models"]) if n else worker_models(calls)
            category = target["category"]
            name, evidence = "", ["player-entry outcome"]
            proper,identity = -1,0
            used=interaction_texts(strings,target["calls"])
            # Speakers belong to this actor's own calls, not a shared helper or
            # unrelated cutscene worker reached by REQ.
            local=[strings[c["literals"][-1]] for c in calls if c["call"]==0x64 and
                c["literals"] and isinstance(c["literals"][-1],int) and 0<=c["literals"][-1]<len(strings)]
            # Rewards are also given by named NPCs, including Belgemine. Only
            # this actor's own speaker or human sprite evidence changes a chest.
            if category=="Treasure Chest" and any(
                model_kind(m)=="character" for m in models):
                category="NPC"
            kinds={model_kind(m) for m in models}
            if category=="NPC" and kinds!={"character"}:
                category="Object"
                evidence.append("object or unverified sprite; ATEL actor type is not an NPC proof")
            role=service_identity(used,target["calls"])
            service = role or n.get("proposed_role") or any(c["call"]==0x225 for c in target["calls"]) and any(c["call"]==0x401d for c in target["calls"])
            if not role and service:
                role = "Innkeeper" if re.search(r"Rest\.|Travel Agency",clean(" ".join(used)),re.I) else "Shopkeeper"
            if worker in overrides:
                name = overrides[worker]; identity=2
                if category not in ("Exit", "Treasure Chest"):
                    category = "Object"
                evidence.append("trial ATEL role")
            else:
                if models and models.issubset(SAVE_SPHERE_MODELS): category,name,identity="Save Sphere","Save Sphere",2
                elif models=={0x5002}: category,name,identity="Treasure Chest","Treasure chest",2
                elif category=="Treasure Chest": name,identity="Treasure chest",2
                elif category=="NPC":
                    name,identity,reason=npc_identity(local,[(m,*catalog.get(m,("", ""))) for m in models],role,bound=False)
                    proper=next((i for i,v in PARTY.items() if v==name),-1)
                    evidence.append(reason)
                elif category=="Exit": name,identity="Exit",2
                elif category=="Object" and models:
                    labels={model_identity(m,*catalog.get(m,("", "")),bound=False) for m in models}
                    labels.discard("")
                    name,identity=(next(iter(labels)),1) if len(labels)==1 else ("Object",0)
                    if len(labels)!=1: name="Object"
                    functional,score,reason=object_identity(local,calls,models)
                    if score:
                        name,identity=functional,score
                        evidence.append(reason)
                    elif record["script"] in TRIAL_LABELS and models.issubset({0x506e,0x5071,0x5074}):
                        # Sphere animation workers share insertion/removal text
                        # for several colours. They are spheres, not recesses.
                        name,identity="Sphere",2
                        evidence.append("trial sphere animation model")
                    elif name=="Object":
                        inferred,score,reason=event_identity(used,target["calls"])
                        if score: name,identity=inferred,score
                    evidence.append("actual archive model class and sprite/interaction evidence")
                else:
                    name,identity,reason=event_identity(used,target["calls"])
                    evidence.append(reason)
            if category in ("NPC","Event","Object") and service:
                category="Shop"
                if identity<3: name,identity=role,2
                evidence.append("player-entry commerce service")
            if any(entry<0 or entry>=320 for entry in target["entries"]): raise ValueError("Native entry mask overflow")
            words=[sum(1<<(entry%32) for entry in target["entries"] if entry//32==word) for word in range(10)]
            mask="EntryMask{{%s}}" % ",".join("0x%x" % word for word in words)
            rows.append("    {%d, %d, %d, %d, L%s, %s, %d}," % (worker,CATEGORY[category],target["room"],proper,json.dumps(name,ensure_ascii=True),mask,identity))
            records.append(dict(script=record["script"],source=record["source"], worker=worker,category=category,label=name,identity=identity,entryMaskWords=words,entries=target["entries"],models=sorted(models),evidence=evidence))
        scripts.append("    {%s, %d, 0x%x, %d, %d}," % (json.dumps(record["script"]),record["length"],record["checksum"],start,len(rows)-start))
    files = {}
    includes = catalog_parts(files, "navigation_targets", rows)
    files["navigation_targets_data.hpp"] = (
        "// Generated from hashed ATEL player-entry paths and English evidence.\n#pragma once\nnamespace ffx {\n"
        "inline const NavigationTarget navigationTargets[] = {\n"+includes+"\n};\n"
        "inline const NavigationScript navigationScripts[] = {\n"+"\n".join(scripts)+"\n};\n}\n")
    model_rows=[]
    for model in sorted(MODEL_ASSETS):
        label=model_identity(model,*catalog.get(model,("", "")))
        kind=model_kind(model)
        if kind!="unknown":
            model_rows.append("    {0x%x, L%s, %d},"%(model,json.dumps(label or "NPC",ensure_ascii=True),1 if kind=="character" else 2))
    includes = catalog_parts(files, "navigation_models", model_rows)
    files["navigation_models_data.hpp"] = (
        "// Generated from actual hashed VBF asset classes and attributed FFXDataParser identities.\n#pragma once\nnamespace ffx {\n"
        "struct NavigationModel { unsigned model; const wchar_t* label; unsigned kind; };\n"
        "inline constexpr NavigationModel navigationModels[]={\n"+includes+"\n};\n}\n")
    contents = {name: (GENERATED + body).replace("\n", os.linesep).encode("utf8") for name, body in files.items()}
    return contents, dict(labels=records, excluded=sum(len(s["excluded"]) for s in audit),
                          unknown_identity=sum(r["identity"]==0 for r in records), scripts=len(scripts))


def main():
    files, summary = build_catalog()
    for name, content in files.items():
        (ROOT / "src/native" / name).write_bytes(content)
    stamp=datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    report=EVIDENCE/("navigation_audit_"+stamp+".json")
    report.write_text(json.dumps(dict(utc=datetime.now(timezone.utc).isoformat(),
        user_authorization="2026-10-06 concise NPC/event identities, actor-local script and sprite inference",
        **summary, live_validation="pending"),ensure_ascii=False,indent=2)+"\n",encoding="utf8")
    print(f"Generated {len(summary['labels'])} navigation targets across {summary['scripts']} verified scripts; audit {report.name}")

if __name__=="__main__": main()
