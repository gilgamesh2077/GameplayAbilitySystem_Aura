import unreal, traceback

OUT = []
def log(*a):
    OUT.append(" ".join(str(x) for x in a))

def tags_of(container):
    if container is None:
        return "<None>"
    try:
        arr = container.get_editor_property("gameplay_tags")
    except Exception as e:
        return "<ERR %r>" % e
    out = []
    for t in arr:
        try:
            out.append(str(t.get_editor_property("tag_name")))
        except Exception as e:
            out.append("<ERR %r>" % e)
    return out

def dump_ga(path):
    log("")
    log("=== " + path)
    bp = unreal.load_asset(path)
    if not bp:
        log("  LOAD FAILED")
        return
    try:
        cls = unreal.BlueprintEditorLibrary.generated_class(bp)
    except Exception:
        cls = None
        log("  generated_class ERR\n" + traceback.format_exc())
    log("  class:", cls)
    cdo = unreal.get_default_object(cls) if cls else None
    if not cdo:
        return
    for prop in ("asset_tags", "ability_tags", "startup_input_tag", "cooldown_tag",
                 "ability_type", "ability_tag", "activation_policy", "instancing_policy"):
        try:
            v = cdo.get_editor_property(prop)
        except Exception as e:
            log("  %s -> ERR %r" % (prop, e))
            continue
        if prop.endswith("tags"):
            log("  %s = %s" % (prop, tags_of(v)))
        elif prop == "startup_input_tag":
            try:
                log("  %s = %s" % (prop, str(v.get_editor_property("tag_name"))))
            except Exception as e:
                log("  %s -> ERR %r" % (prop, e))
        else:
            log("  %s = %s" % (prop, v))

def dump_da():
    log("")
    log("=== DA_AbilityInfo")
    da = unreal.load_asset("/Game/Blueprints/AbilitySystem/Data/DA_AbilityInfo")
    infos = da.get_editor_property("ability_information")
    log("  rows:", len(infos))
    for i, info in enumerate(infos):
        def t(name):
            try:
                return str(info.get_editor_property(name).get_editor_property("tag_name"))
            except Exception as e:
                return "<ERR %r>" % e
        log("  [%d] tag=%s type=%s levelreq=%s ability=%s icon=%s bg=%s" % (
            i, t("ability_tag"), t("ability_type"),
            info.get_editor_property("level_requirement"),
            str(info.get_editor_property("ability")),
            str(info.get_editor_property("ability_icon")),
            str(info.get_editor_property("background_material")),
        ))

def main():
    for p in [
        "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/FireBolt/GA_FireBolt",
        "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute",
        "/Game/Blueprints/AbilitySystem/Aura/Abilities/StatusChange/Movement/GA_ApplyWalkingStatus",
        "/Game/Blueprints/AbilitySystem/Aura/Abilities/StatusChange/Movement/GA_ApplyFallingStatus",
        "/Game/Blueprints/AbilitySystem/Aura/Abilities/StatusChange/Movement/GA_ApplyWalkSpeed",
        "/Game/Blueprints/AbilitySystem/Aura/Abilities/Passive_Startup/GA_ListenForEvent",
    ]:
        try:
            dump_ga(p)
        except Exception:
            log("ERR %s\n%s" % (p, traceback.format_exc()))
    try:
        dump_da()
    except Exception:
        log("DA ERR\n" + traceback.format_exc())

try:
    main()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_ga_tags.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
