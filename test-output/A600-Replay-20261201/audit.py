import collections,json,re
from pathlib import Path
import replay as r
report=Path("docs/A600_REPLAY_REPORT.md")
md=report.read_text(encoding="utf-8")
links=re.findall(r"(?m)^\[([^]]+)\]: (.+)$",md)
missing=[(label,dest) for label,dest in links if not (report.parent/dest).exists()]
assert not missing, missing
events=[json.loads(line) for line in (r.E/"commands.jsonl").read_text(encoding="utf-8").splitlines()]
sends=[e for e in events if e.get("label")=="save" and e["phase"]=="dispatch"]
replies=[e for e in events if e.get("label")=="save" and e["phase"]=="reply"]
assert len(sends)==len(replies)==29
assert all(e["rc"]==0 and e["status"]=="returned" and not re.search("203|object already exists",e["stdout"],re.I) for e in replies)
assert len(re.findall(r"(?m)^\| \[\d+\]\[op\d+\]",md))==29
assert all(" SAVE REPLACE" in e["command"] for e in sends)
assert all(r.load(r.E/"final/pass.json")[field]==val for field,val in {"types":124,"direct":53,"errors":0,"warnings":5,"unverified":1}.items())
assert r.sha(Path("build/DefIconsCLI").read_bytes())==r.load(r.E/"baseline/binary.json")["sha256"]
before=(r.E/"worktree.patch").read_bytes()
after=(r.E/"source-after.patch").read_bytes()
def sections(patch):
    return {m.group(1):m.group(0) for m in re.finditer(rb"(?ms)^diff --git a/(\S+) b/\S+\r?\n.*?(?=^diff --git |\Z)",patch)}
a,b=sections(before),sections(after)
# Git's patch chunks end at the next file header or end-of-file.
source={k:v for k,v in a.items() if k==b"Makefile" or k.startswith((b"src/",b"tests/"))}
assert source==b, "source-only patches differ"
print(f"Verified {len(links)} report links, all 29 SAVE dispatches and replies, final totals, binary hash, and pre-existing source diff.")

