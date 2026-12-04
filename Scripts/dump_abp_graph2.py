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

def member(obj, prop):
    try:
        v = obj.get_editor_property(prop)
        if v is None:
            return None
        mn = getattr(v, "member_name", None)
        return str(mn) if mn else str(v)
    except Exception:
        return None

def objpath(o):
    try:
        return o.get_path_name() if o else "None"
    except Exception:
        return str(o)

def short(o):
    try:
        return o.get_name() if o else "None"
    except Exception:
        return str(o)

def load(outer, name):
    try:
        return unreal.load_object(outer, name)
    except Exception:
        return None

def pin_desc(pin):
    try:
        name = pin.get_editor_property("pin_name")
        direction = pin.get_editor_property("direction")
        default = pin.get_editor_property("default_value")
        links = []
        for lp in pin.get_editor_property("linked_to"):
            ln = lp.get_owning_node()
            links.append("%s.%s" % (short(ln), lp.get_editor_property("pin_name")))
        return "%s dir=%s default=%r links=%s" % (name, direction, default, links)
    except Exception as e:
        return "PINERR %s" % e

def dump_found(graph, prefixes, maxidx=30, label=""):
    found = []
    for p in prefixes:
        for i in range(maxidx):
            n = load(graph, "%s_%d" % (p, i))
            if n:
                found.append(n)
    log("  %s nodes found: %d" % (label, len(found)))
    for n in found:
        log("    NODE", short(n), n.get_class().get_name(),
            "pos=", gp(n, "node_pos_x"), gp(n, "node_pos_y"))
        for prop in ["function_reference", "variable_reference", "property_name", "event_reference"]:
            m = member(n, prop)
            if m:
                log("       %s = %s" % (prop, m))
        for prop in ["target_type", "b_can_enter_transition", "b_desired_transition_return_value",
                     "node_comment"]:
            try:
                v = n.get_editor_property(prop)
                if v is not None and v != "":
                    log("       %s = %s" % (prop, v))
            except Exception:
                pass
        try:
            for pin in n.get_editor_property("pins"):
                log("       PIN", pin_desc(pin))
        except Exception as e:
            log("       pins ERR", e)
    return found

def dump_abp():
    abp = unreal.load_asset("/Game/Blueprints/Character/Aura/ABP_Aura")
    log("ABP:", objpath(abp))
    try:
        ags = abp.get_animation_graphs()
        log("get_animation_graphs:", [objpath(g) for g in ags])
    except Exception as e:
        log("get_animation_graphs ERR", e)

    anim_graph = load(abp, "AnimGraph")
    log("AnimGraph:", objpath(anim_graph))
    sm_node = load(anim_graph, "AnimGraphNode_StateMachine_0")
    log("SM node:", objpath(sm_node))
    smg = gp(sm_node, "editor_state_machine_graph")
    log("SM graph:", objpath(smg))

    # load all state nodes, transitions, entry, conduit by name
    for i in range(0, 12):
        st = load(smg, "AnimStateNode_%d" % i)
        if not st:
            continue
        bg = gp(st, "bound_graph")
        log("=== STATE AnimStateNode_%d graph=%s ===" % (i, objpath(bg)))
        log("   state_type=", gp(st, "state_type"), "always_reset=", gp(st, "b_always_reset_on_entry"),
            "comment=", gp(st, "node_comment"))
        if bg:
            dump_found(bg, ["AnimGraphNode_StateResult", "AnimGraphNode_SequencePlayer",
                           "AnimGraphNode_BlendSpacePlayer", "AnimGraphNode_Slot",
                           "AnimGraphNode_Root"], 8, "stateContent")

    for i in range(0, 24):
        tr = load(smg, "AnimStateTransitionNode_%d" % i)
        if not tr:
            continue
        log("=== TRANSITION AnimStateTransitionNode_%d ===" % i)
        log("   priority=", gp(tr, "priority_order"), "disabled=", gp(tr, "b_disabled"),
            "bidirectional=", gp(tr, "bidirectional"), "crossfade=", gp(tr, "crossfade_duration"),
            "logic=", gp(tr, "logic_type"), "comment=", gp(tr, "node_comment"))
        try:
            for pin in tr.get_editor_property("pins"):
                log("   T PIN", pin_desc(pin))
        except Exception as e:
            log("   T pins ERR", e)
        bg = gp(tr, "bound_graph")
        log("   rule graph:", objpath(bg))
        if bg:
            dump_found(bg, ["AnimGraphNode_TransitionResult", "K2Node_VariableGet",
                            "K2Node_VariableSet", "K2Node_CallFunction",
                            "K2Node_CommutativeAssociativeBinaryOperator",
                            "K2Node_PromotableOperator", "K2Node_DynamicCast",
                            "K2Node_AnimGetter", "K2Node_Event", "K2Node_ExecutionSequence"], 20, "rule")

    for i in range(0, 4):
        cd = load(smg, "AnimStateConduitNode_%d" % i)
        if cd:
            log("=== CONDUIT AnimStateConduitNode_%d ===" % i)
            bg = gp(cd, "bound_graph")
            log("   graph:", objpath(bg))
            try:
                for pin in cd.get_editor_property("pins"):
                    log("   C PIN", pin_desc(pin))
            except Exception as e:
                log("   C pins ERR", e)
            if bg:
                dump_found(bg, ["AnimGraphNode_TransitionResult", "K2Node_VariableGet",
                                "K2Node_CallFunction", "K2Node_PromotableOperator",
                                "K2Node_DynamicCast"], 10, "conduit")

def dump_ga():
    log("========== GA_Electrocute graphs ==========")
    try:
        ga = unreal.load_asset("/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute")
        log("GA asset:", objpath(ga), "class:", ga.get_class().get_name())
        for gname in ["EventGraph", "K2_ActivateAbility"]:
            g = load(ga, gname)
            log("graph", gname, "=>", objpath(g))
            if g:
                dump_found(g, ["K2Node_Event", "K2Node_CallFunction", "K2Node_VariableGet",
                               "K2Node_VariableSet", "K2Node_IfThenElse", "K2Node_ExecutionSequence",
                               "K2Node_LatentAbilityCall", "K2Node_Message", "K2Node_DynamicCast",
                               "K2Node_CustomEvent"], 25, gname)
    except Exception:
        log("GA FATAL:\n" + traceback.format_exc())

def dump_bpchar():
    log("========== BP_AuraCharacter graphs ==========")
    try:
        bp = unreal.load_asset("/Game/Blueprints/Character/Aura/BP_AuraCharacter")
        for gname in ["EventGraph", "SetInShockLoop"]:
            g = load(bp, gname)
            log("graph", gname, "=>", objpath(g))
            if g:
                dump_found(g, ["K2Node_Event", "K2Node_CallFunction", "K2Node_VariableGet",
                               "K2Node_VariableSet", "K2Node_IfThenElse", "K2Node_ExecutionSequence",
                               "K2Node_Message", "K2Node_DynamicCast", "K2Node_Self"], 25, gname)
    except Exception:
        log("BPCHAR FATAL:\n" + traceback.format_exc())

try:
    dump_abp()
except Exception:
    log("ABP FATAL:\n" + traceback.format_exc())
try:
    dump_ga()
except Exception:
    log("GA-OUTER FATAL:\n" + traceback.format_exc())
try:
    dump_bpchar()
except Exception:
    log("BPCHAR-OUTER FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_abp2.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
