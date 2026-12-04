import unreal
import traceback

OUT = []

def log(*args):
    OUT.append(" ".join(str(a) for a in args))

def gp(obj, name):
    try:
        return obj.get_editor_property(name)
    except Exception:
        return "<no property>"

def dump_ga(path):
    log("=" * 20, path)
    try:
        bp = unreal.load_asset(path)
    except Exception:
        log("LOAD FAIL:\n" + traceback.format_exc())
        return
    try:
        cdo = unreal.get_default_object(bp.generated_class())
        log("CDO:", cdo)
        for prop in ["ability_tags", "asset_tags",
                     "cancel_abilities_with_tag", "block_abilities_with_tag",
                     "activation_owned_tags", "activation_required_tags",
                     "activation_blocked_tags",
                     "source_required_tags", "source_blocked_tags",
                     "target_required_tags", "target_blocked_tags",
                     "instancing_policy", "net_execution_policy",
                     "b_retrigger_instanced_ability"]:
            log("  %-28s = %s" % (prop, gp(cdo, prop)))
        try:
            log("  get_asset_tags()          =", cdo.get_asset_tags())
        except Exception as e:
            log("  get_asset_tags ERR:", e)
    except Exception:
        log("CDO FAIL:\n" + traceback.format_exc())

try:
    for p in ["/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/FireBolt/GA_FireBolt",
              "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute"]:
        dump_ga(p)

    log("=" * 20, "BP_AuraCharacter startup abilities")
    bp = unreal.load_asset("/Game/Blueprints/Character/Aura/BP_AuraCharacter")
    cdo = unreal.get_default_object(bp.generated_class())
    for prop in ["startup_abilities", "startup_passive_abilities"]:
        arr = gp(cdo, prop)
        log(prop, "=", [a.get_path_name() if a else None for a in (arr or [])])

    log("=" * 20, "DA_AuraInputConfig")
    cfg = unreal.load_asset("/Game/Blueprints/Input/DA_AuraInputConfig")
    for m in gp(cfg, "ability_input_action") or []:
        log("  tag=%s action=%s" % (gp(m, "input_tag"), gp(m, "input_action")))
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_status_tag_dump.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
print("WROTE _status_tag_dump.txt")
