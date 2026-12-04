import unreal

lines = []

def probe(asset_path, cls_path):
    lines.append("=== %s" % asset_path)
    bp = unreal.load_asset(asset_path)
    lines.append("  bp asset: %s" % bp)
    try:
        cls = unreal.BlueprintEditorLibrary.generated_class(bp)
        lines.append("  generated_class(lib): %s" % cls)
    except Exception as e:
        lines.append("  generated_class(lib) ERR %r" % e)
    try:
        c = unreal.load_class(None, cls_path)
        lines.append("  load_class(%s): %s" % (cls_path, c))
    except Exception as e:
        lines.append("  load_class ERR %r" % e)
    try:
        exp = unreal.load_object(None, cls_path + ":Default__" + cls_path.split(".")[-1])
        lines.append("  cdo: %s" % exp)
    except Exception as e:
        lines.append("  cdo ERR %r" % e)
    lines.append("")


for a, c in [
    ("/Game/Blueprints/UI/WidgetController/BP_SpellMenuWidgetController",
     "/Game/Blueprints/UI/WidgetController/BP_SpellMenuWidgetController.BP_SpellMenuWidgetController_C"),
    ("/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute",
     "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute.GA_Electrocute_C"),
    ("/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/FireBolt/GA_FireBolt",
     "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/FireBolt/GA_FireBolt.GA_FireBolt_C"),
]:
    probe(a, c)

# spell menu controller CDO ability_info
try:
    c = unreal.load_class(None, "/Game/Blueprints/UI/WidgetController/BP_SpellMenuWidgetController.BP_SpellMenuWidgetController_C")
    cdo = unreal.get_default_object(c) if c else None
    lines.append("SpellMenuWidgetController CDO: %s" % cdo)
    if cdo:
        for p in ("ability_info", "spell_menu_widget_controller_class"):
            try:
                lines.append("  %s = %s" % (p, cdo.get_editor_property(p)))
            except Exception as e:
                lines.append("  %s ERR %r" % (p, e))
except Exception as e:
    lines.append("CDO probe ERR %r" % e)

# HUD defaults
try:
    bph = unreal.load_asset("/Game/Blueprints/UI/HUD/BP_AuraHUD")
    ch = unreal.BlueprintEditorLibrary.generated_class(bph)
    cdoh = unreal.get_default_object(ch) if ch else None
    lines.append("")
    lines.append("BP_AuraHUD CDO: %s" % cdoh)
    if cdoh:
        for p in ("spell_menu_widget_controller_class", "overlay_widget_class", "overlay_widget_controller_class"):
            try:
                lines.append("  %s = %s" % (p, cdoh.get_editor_property(p)))
            except Exception as e:
                lines.append("  %s ERR %r" % (p, e))
except Exception as e:
    lines.append("HUD probe ERR %r" % e)

with open(r"C:\Aura\_probe_classes.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
