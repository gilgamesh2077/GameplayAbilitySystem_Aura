import unreal, traceback

lines = []

def t(v):
    try:
        return str(v.get_editor_property("tag_name"))
    except Exception as e:
        return "<ERR %r>" % e

try:
    da = unreal.load_asset("/Game/Blueprints/AbilitySystem/Data/DA_AbilityInfo")
    infos = da.get_editor_property("ability_information")
    lines.append("DA_AbilityInfo rows: %d" % len(infos))
    for i, info in enumerate(infos):
        try:
            parts = []
            for p in ("ability_tag", "ability_type", "icon", "background_material", "ability", "level_requirement", "cooldown_tag"):
                try:
                    v = info.get_editor_property(p)
                    parts.append("%s=%s" % (p, t(v) if p.endswith("tag") else v))
                except Exception as e:
                    parts.append("%s=<ERR %r>" % (p, e))
            lines.append("[%d] %s" % (i, "  ".join(parts)))
        except Exception:
            lines.append("[%d] ERR %s" % (i, traceback.format_exc()))
except Exception:
    lines.append("DA ERR\n" + traceback.format_exc())

for path in ["/Game/Blueprints/UI/WidgetController/BP_SpellMenuWidgetController",
             "/Game/Blueprints/UI/WidgetController/BP_OverlayWidgetController"]:
    try:
        bp = unreal.load_asset(path)
        cls = unreal.BlueprintEditorLibrary.generated_class(bp)
        cdo = unreal.get_default_object(cls)
        lines.append("")
        lines.append("CDO %s" % path)
        for prop in ("ability_info", "message_widget_data_table"):
            try:
                lines.append("  %s = %s" % (prop, cdo.get_editor_property(prop)))
            except Exception as e:
                lines.append("  %s -> ERR %r" % (prop, e))
    except Exception:
        lines.append("CDO ERR %s\n%s" % (path, traceback.format_exc()))

with open(r"C:\Aura\_dump_da_info.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
