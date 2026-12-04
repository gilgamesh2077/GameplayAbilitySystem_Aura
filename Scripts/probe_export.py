import unreal, os, traceback

OUT = []
def log(*a):
    OUT.append(" ".join(str(x) for x in a))

outdir = r"C:\Aura\_export"
try:
    os.makedirs(outdir, exist_ok=True)
except Exception as e:
    log("mkdir ERR", e)

what = dir(unreal.AssetToolsHelpers.get_asset_tools())
log("AssetTools funcs:", [f for f in what if "export" in f or "Export" in f])

for path in ["/Game/Blueprints/UI/SpellMenu/WBP_SpellMenu",
             "/Game/Blueprints/UI/Overlay/WBP_Overlay"]:
    try:
        ok = unreal.AssetToolsHelpers.get_asset_tools().export_assets([path], outdir)
        log(path, "export_assets ->", ok)
    except Exception:
        log(path, "ERR\n" + traceback.format_exc())

try:
    log("files:", os.listdir(outdir))
except Exception as e:
    log("listdir ERR", e)

with open(r"C:\Aura\_probe_export.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
