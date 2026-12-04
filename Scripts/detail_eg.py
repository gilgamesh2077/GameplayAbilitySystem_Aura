import sys
sys.path.insert(0, r"C:\Aura\Scripts")
import importlib
pt = importlib.import_module("parse_t3d")

path = r"C:\Aura\_export\Game\Blueprints\UI\SpellMenu\WBP_SpellMenu.T3D"
nodes = pt.parse(path)
# dedupe: prefer ExportPath that matches ...:EventGraph.<name> (the canonical BP graph)
best = {}
for n in nodes:
    best.setdefault((n["graph"], n["name"]), []).append(n)

print("total parsed:", len(nodes))
byname = {}
for (g, name), lst in best.items():
    pick = lst[-1]
    byname.setdefault(name, pick)

out = []
target = "EventGraph"
for (g, name), lst in sorted(best.items(), key=lambda kv: kv[0][1]):
    if g != target:
        continue
    for n in lst:
        best_n = max(lst, key=lambda x: len(x["pins"]) + (10 if x["func"] else 0) + (10 if x["var"] else 0))
        out.append("NODE %s [%s] %s" % (name, best_n["class"], pt.describe(best_n)))
        for p in best_n["pins"]:
            if p["links"] or p["default"]:
                out.append("    .%-28s cat=%-8s links=%s default=%r" % (p["name"], p["cat"], ",".join(p["links"]), p["default"]))
        break

with open(r"C:\Aura\_detail_eventgraph.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(out))
print("done", len(out))
