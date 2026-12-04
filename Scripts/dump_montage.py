import unreal
import traceback

OUT = []

def log(*args):
    OUT.append(" ".join(str(a) for a in args))

def gp(obj, name, default=None):
    try:
        return obj.get_editor_property(name)
    except Exception:
        return default

def objpath(o):
    try:
        return o.get_path_name() if o else "None"
    except Exception:
        return str(o)

def load(outer, name):
    try:
        return unreal.load_object(outer, name)
    except Exception:
        return None

def main():
    log("=== MONTAGE ===")
    m = unreal.load_asset("/Game/Phoebe/Phoebe_Electrocution_Start_Montage")
    log("montage:", objpath(m), "length:", gp(m, "sequence_length"))
    try:
        names = unreal.AnimationBlueprintLibrary.get_montage_slot_names(m)
        log("slot names:", names)
    except Exception as e:
        log("slot names ERR", e)
    try:
        evs = unreal.AnimationBlueprintLibrary.get_animation_notify_events(m)
        log("notify events raw:", evs)
        if isinstance(evs, tuple):
            evs = evs[0]
        for i, ev in enumerate(evs or []):
            log("  notify[%d] name=%s trigger=%s duration=%s" % (
                i, gp(ev, "notify_name"), gp(ev, "trigger_time"), gp(ev, "duration")))
            try:
                log("      trigger_time_fn=", unreal.AnimationBlueprintLibrary.get_anim_notify_event_trigger_time(ev))
            except Exception as e:
                log("      trigger_time_fn ERR", e)
    except Exception as e:
        log("notify events ERR", e)
    try:
        evnames = unreal.AnimationBlueprintLibrary.get_animation_notify_event_names(m)
        log("notify names:", evnames)
    except Exception as e:
        log("notify names ERR", e)
    try:
        sections = gp(m, "composite_sections")
        log("sections:", sections)
    except Exception as e:
        log("sections ERR", e)

    log("=== STATE LOOP FLAGS ===")
    abp = unreal.load_asset("/Game/Blueprints/Character/Aura/ABP_Aura")
    for g in abp.get_animation_graphs():
        path = objpath(g)
        if ".AnimStateNode_" not in path or ".Transition" in path:
            continue
        # load sequence players
        for j in range(0, 4):
            sp = load(g, "AnimGraphNode_SequencePlayer_%d" % j)
            if sp:
                node = gp(sp, "node")
                try:
                    log("%s SP[%d] seq=%s loop=%s rate=%s startpos=%s" % (
                        path.split(":")[-1], j, objpath(node.get_editor_property("sequence")),
                        node.get_editor_property("b_loop_animation"),
                        node.get_editor_property("play_rate"),
                        node.get_editor_property("start_position")))
                except Exception as e:
                    log("%s SP[%d] ERR %s" % (path, j, e))
        for j in range(0, 4):
            bs = load(g, "AnimGraphNode_BlendSpacePlayer_%d" % j)
            if bs:
                node = gp(bs, "node")
                try:
                    log("%s BSP[%d] blend=%s loop=%s" % (
                        path.split(":")[-1], j, objpath(node.get_editor_property("blend_space")),
                        node.get_editor_property("b_loop")))
                except Exception as e:
                    log("%s BSP[%d] ERR %s" % (path, j, e))

try:
    main()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_montage.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
