import unreal
import traceback

OUT = []
def log(*args):
    OUT.append(" ".join(str(a) for a in args))

def p(obj, name):
    try:
        log("  %s = %s" % (name, obj.get_editor_property(name)))
    except Exception as e:
        log("  %s ERR %s" % (name, e))

def dump_comp(c):
    log(" comp:", c.get_name(), c.get_class().get_name())
    p(c, "collision_enabled")
    p(c, "collision_profile_name")
    p(c, "collision_object_type")
    p(c, "generate_overlap_events")
    p(c, "box_extent")
    p(c, "sphere_radius")
    p(c, "relative_location")
    for ch in [unreal.CollisionChannel.ECC_PAWN, unreal.CollisionChannel.ECC_WORLD_DYNAMIC,
               unreal.CollisionChannel.ECC_WORLD_STATIC, unreal.CollisionChannel.ECC_VISIBILITY]:
        try:
            log("   response %s = %s" % (ch, c.get_collision_response_to_channel(ch)))
        except Exception as e:
            log("   response %s ERR %s" % (ch, e))

def main():
    log("=== GE_FireArea ===")
    ge = unreal.load_asset("/Game/Blueprints/Actor/Area/GE_FireArea")
    log("asset:", ge)
    cdo = unreal.get_default_object(ge.generated_class())
    log("cdo:", cdo)
    for n in ["duration_policy", "period", "stacking_type", "stack_limit_count",
              "stack_expiration_policy", "bExecuteOnServerOnly", "bSuppressStackingCues",
              "bDenyOverlap", "modifiers", "gameplay_cues", "inherit_tags"]:
        p(cdo, n)

    log("=== BP_FireArea ===")
    bp = unreal.load_asset("/Game/Blueprints/Actor/Area/BP_FireArea")
    log("asset:", bp)
    cdo2 = unreal.get_default_object(bp.generated_class())
    log("cdo:", cdo2)
    for n in ["infinite_effect_application_policy", "infinite_effect_removal_policy",
              "b_destroy_on_effect_application", "b_apply_effects_to_enemy", "replicates"]:
        p(cdo2, n)

    try:
        world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
        log("blank map:", world)
        eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        actor = eas.spawn_actor_from_class(bp.generated_class(), unreal.Vector(0, 0, 0))
        log("spawned:", actor)
        if actor:
            for c in actor.get_components_by_class(unreal.BoxComponent):
                dump_comp(c)
            for c in actor.get_components_by_class(unreal.NiagaraComponent):
                dump_comp(c)
    except Exception as e:
        log("spawn failed:", e)

try:
    main()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_inspect_output.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
