import unreal
import traceback

OUT = []

def log(*args):
    OUT.append(" ".join(str(a) for a in args))

def gp(obj, name):
    try:
        return obj.get_editor_property(name)
    except Exception as e:
        return "<ERR %s>" % e

def dump_ga(path):
    log("=" * 20, path)
    try:
        asset = unreal.load_asset(path)
    except Exception:
        log("LOAD FAIL:\n" + traceback.format_exc())
        return
    log("asset:", asset, "class:", asset.get_class().get_name() if asset else None)
    try:
        cls = asset.get_editor_property("generated_class")
    except Exception:
        try:
            cls = asset.generated_class()
        except Exception:
            cls = None
    log("generated_class:", cls)
    if not cls:
        # try the class object directly by path suffix
        try:
            cls = unreal.load_object(None, path + "_C")
            log("fallback load class:", cls)
        except Exception:
            log("fallback failed:\n" + traceback.format_exc())
    if not cls:
        return
    try:
        cdo = unreal.get_default_object(cls)
        log("CDO:", cdo)
        for prop in ["ability_tags", "cancel_abilities_with_tag", "block_abilities_with_tag",
                     "activation_owned_tags", "activation_required_tags", "activation_blocked_tags",
                     "instancing_policy", "net_execution_policy", "b_retrigger_instanced_ability",
                     "startup_input_tag"]:
            log("  %-28s = %s" % (prop, gp(cdo, prop)))
    except Exception:
        log("CDO FAIL:\n" + traceback.format_exc())

for p in ["/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/FireBolt/GA_FireBolt",
          "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute",
          "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Movement/GA_ApplyWalkSpeed"]:
    try:
        dump_ga(p)
    except Exception:
        log(p, "FATAL:\n" + traceback.format_exc())

log("=" * 20, "DA_AuraInputConfig")
try:
    cfg = unreal.load_asset("/Game/Blueprints/Input/DA_AuraInputConfig")
    for m in gp(cfg, "ability_input_action") or []:
        log("  tag=%s action=%s" % (gp(m, "input_tag"), gp(m, "input_action")))
except Exception:
    log("INPUT FAIL:\n" + traceback.format_exc())

with open(r"C:\Aura\_status_tag_dump2.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
