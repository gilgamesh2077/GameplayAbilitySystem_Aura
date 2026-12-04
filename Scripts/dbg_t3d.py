import re
p = r"C:\Aura\_export\Game\Blueprints\UI\SpellMenu\WBP_SpellMenu.T3D"
lines = open(p, encoding="utf-8", errors="replace").read().splitlines()
print("lines:", len(lines))
B = re.compile(r'^(\s*)Begin Object (?:Class=(\S+) )?Name="([^"]*)"(.*)$')
cnt = sum(1 for l in lines if B.match(l))
print("begin matches:", cnt)
print("first 3 lines:")
for l in lines[:3]:
    print(repr(l[:160]))
print("line 100-106:")
for l in lines[100:106]:
    print(repr(l[:160]))
print("K2Node lines:", sum(1 for l in lines if "K2Node" in l))
print("Begin Object with K2Node:", sum(1 for l in lines if "Begin Object" in l and "K2Node" in l))
