import re
import glob
import sys

sys.path.insert(0, r"C:\Aura\Scripts")
import parse_t3d as pt

out = []
for path in glob.glob(r"C:\Aura\_export\Game\Blueprints\**\*.T3D", recursive=True):
    nodes = pt.parse(path)
    seen = set()
    for n in nodes:
        if not n["class"].startswith("K2Node"):
            continue
        for p in n["pins"]:
            if p["cat"] in ("object", "delegate") and p["dir"] == "EGPD_Input" and len(p["links"]) > 1:
                key = (path, n["graph"], n["name"], p["name"], tuple(p["links"]))
                if key in seen:
                    continue
                seen.add(key)
                out.append("%s | %s | %s [%s] %s .%s -> %s" % (
                    path.split("\\")[-1], n["graph"], n["name"], n["class"], pt.describe(n), p["name"], ",".join(p["links"])))

with open(r"C:\Aura\_multi_links.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(out))
print(len(out))
