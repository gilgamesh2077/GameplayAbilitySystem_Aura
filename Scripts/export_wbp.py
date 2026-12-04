import unreal, os, traceback

OUT = []
def log(*a):
    OUT.append(" ".join(str(x) for x in a))

outdir = r"C:\Aura\_export"
os.makedirs(outdir, exist_ok=True)
paths = [
    "/Game/Blueprints/UI/SpellMenu/WBP_EquippedSpell_Row",
    "/Game/Blueprints/UI/SpellGlobes/WBP_Equipped_RowButton",
    "/Game/Blueprints/UI/SpellMenu/WBP_OffensiveSpellTree",
    "/Game/Blueprints/UI/SpellMenu/WBP_PassiveSpellTree",
    "/Game/Blueprints/UI/SpellGlobes/WBP_SpellGlobe_Button",
    "/Game/Blueprints/UI/Overlay/WBP_Overlay",
]
for p in paths:
    try:
        ok = unreal.AssetToolsHelpers.get_asset_tools().export_assets([p], outdir)
        log(p, "->", ok)
    except Exception:
        log(p, "ERR\n" + traceback.format_exc())

with open(r"C:\Aura\_export_result.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
