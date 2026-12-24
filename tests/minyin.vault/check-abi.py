"""Check generated ABI without touching a live chain."""
import json
import sys

with open(sys.argv[1], encoding="utf-8") as source:
    abi = json.load(source)
fields = {s["name"]: [(f["name"], f["type"]) for f in s["fields"]]
          for s in abi["structs"]}
actions = {a["name"]: a["type"] for a in abi["actions"]}
key = [("submitter", "name"), ("op_type", "name")]
for name in ("addoptype", "editoptype"):
    assert fields[actions[name]] == key + [("desc", "string"), ("amount", "asset")]
assert fields[actions["deloptype"]] == key
table = next(t for t in abi["tables"] if t["name"] == "optypes")
assert fields[table["type"]] == [
    ("id", "uint64"), ("op_type", "name"), ("desc", "string"),
    ("created_at", "time_point"), ("amount", "asset$"),
]
print("minyin.vault ABI OK")
