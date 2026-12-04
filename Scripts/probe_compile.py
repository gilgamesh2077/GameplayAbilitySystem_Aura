import unreal, traceback

lines = []

def try_compile(path):
    lines.append("=== " + path)
    bp = unreal.load_asset(path)
    if not bp:
        lines.append("  load failed")
        return
    try:
        cls = unreal.BlueprintEditorLibrary.generated_class(bp)
        lines.append("  before: %s" % cls)
    except Exception as e:
        lines.append("  before ERR %r" % e)
    try:
        ok = unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        lines.append("  compile_blueprint -> %s" % ok)
    except Exception as e:
        lines.append("  compile ERR %r" % e)
    try:
        cls = unreal.BlueprintEditorLibrary.generated_class(bp)
        lines.append("  after: %s" % cls)
    except Exception as e:
        lines.append("  after ERR %r" % e)
    try:
        bp.get_editor_property("status")
    except Exception:
        pass

for p in ["/Game/Blueprints/UI/WidgetController/BP_SpellMenuWidgetController",
          "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute",
          "/Game/Blueprints/UI/WidgetController/BP_OverlayWidgetController"]:
    try:
        try_compile(p)
    except Exception:
        lines.append("FATAL %s\n%s" % (p, traceback.format_exc()))

with open(r"C:\Aura\_probe_compile.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
