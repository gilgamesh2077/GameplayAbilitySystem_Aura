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
    log("=== " + path)
    bp = unreal.load_asset(path)
    if not bp:
        log("  LOAD FAILED")
        return
    cls = None
    try:
        cls = unreal.BlueprintEditorLibrary.generated_class(bp)
    except Exception as e:
        log("  generated_class ERR %r" % e)
    log("  class: %s" % cls)
    cdo = unreal.get_default_object(cls) if cls else None
    if not cdo:
        log("  no CDO")
        return
    for prop in ("ability_tags", "startup_input_tag"):
        try:
            v = cdo.get_editor_property(prop)
        except Exception as e:
            log("  %s ERR %r" % (prop, e))
            continue
        if prop == "ability_tags":
            log("  ability_tags = %s" % tags_of(v))
        else:
            try:
                log("  startup_input_tag = %s" % str(v.get_editor_property("tag_name")))
            except Exception as e:
                log("  startup_input_tag ERR %r" % e)

def compile_bp(path):
    bp = unreal.load_asset(path)
    log("=== compile " + path)
    if not bp:
        log("  LOAD FAILED")
        return
    try:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    except Exception as e:
        log("  compile ERR %r" % e)
    try:
        cls = unreal.BlueprintEditorLibrary.generated_class(bp)
        log("  generated_class: %s" % cls)
    except Exception as e:
        log("  generated_class ERR %r" % e)

for p in ["/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/FireBolt/GA_FireBolt",
          "/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute",
          "/Game/Blueprints/AbilitySystem/Aura/Abilities/StatusChange/Movement/GA_ApplyWalkSpeed",
          "/Game/Blueprints/AbilitySystem/Aura/Abilities/StatusChange/Movement/GA_ApplyWalkingStatus",
          "/Game/Blueprints/AbilitySystem/Aura/Abilities/StatusChange/Movement/GA_ApplyFallingStatus"]:
    try:
        dump_ga(p)
    except Exception:
        log("ERR %s\n%s" % (p, traceback.format_exc()))

for p in ["/Game/Blueprints/UI/SpellMenu/WBP_SpellMenu",
          "/Game/Blueprints/UI/SpellMenu/WBP_OffensiveSpellTree",
          "/Game/Blueprints/UI/SpellMenu/WBP_PassiveSpellTree",
          "/Game/Blueprints/UI/SpellGlobes/WBP_SpellGlobe_Button",
          "/Game/Blueprints/UI/SpellMenu/WBP_EquippedSpell_Row",
          "/Game/Blueprints/UI/SpellGlobes/WBP_Equipped_RowButton"]:
    try:
        compile_bp(p)
    except Exception:
        log("ERR %s\n%s" % (p, traceback.format_exc()))

with open(r"C:\Aura\_dump_debuggame.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
