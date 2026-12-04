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

def short(o):
    try:
        return o.get_name() if o else "None"
    except Exception:
        return str(o)

def display_name(o):
    for fn in [getattr(unreal.SystemLibrary, "get_display_name", None),
               getattr(unreal.KismetSystemLibrary, "get_display_name", None)]:
        if fn:
            try:
                return str(fn(o))
            except Exception:
                pass
    try:
        return str(o.get_name())
    except Exception:
        return "?"

def load(outer, name):
    try:
        return unreal.load_object(outer, name)
    except Exception:
        return None

def dump_baked():
    log("========== BAKED STATE MACHINES ==========")
    abp = unreal.load_asset("/Game/Blueprints/Character/Aura/ABP_Aura")
    cls = abp.generated_class()
    log("generated class:", objpath(cls))
    machines = gp(cls, "baked_state_machines")
    log("baked_state_machines:", type(machines), machines)
    if not machines:
        try:
            machines = cls.get_editor_property("BakedStateMachines")
        except Exception as e:
            log("BakedStateMachines ERR", e)
    if not machines:
        return
    for mi, m in enumerate(machines):
        log("MACHINE[%d] name=%s initial=%s" % (mi, gp(m, "machine_name"), gp(m, "initial_state")))
        states = gp(m, "states") or []
        transitions = gp(m, "transitions") or []
        for si, s in enumerate(states):
            log("  STATE[%d] %s conduit=%s alwaysReset=%s transitions=%d" % (
                si, gp(s, "state_name"), gp(s, "b_is_a_conduit"), gp(s, "b_always_reset_on_entry"),
                len(gp(s, "transitions") or [])))
            for et in (gp(s, "transitions") or []):
                log("     exit transIdx=%s desired=%s autoTime=%s canTakeDelegate=%s" % (
                    gp(et, "transition_index"), gp(et, "b_desired_transition_return_value"),
                    gp(et, "b_automatic_remaining_time_rule"), gp(et, "can_take_delegate_index")))
        for ti, t in enumerate(transitions):
            log("  TRANS[%d] %s -> %s crossfade=%s logic=%s" % (
                ti, gp(t, "previous_state"), gp(t, "next_state"),
                gp(t, "crossfade_duration"), gp(t, "logic_type")))
            for p in ["state_name", "start_notify", "end_notify", "interrupt_notify"]:
                log("       %s=%s" % (p, gp(t, p)))

def dump_graph_nodes():
    log("========== GRAPH NODE TITLES ==========")
    abp = unreal.load_asset("/Game/Blueprints/Character/Aura/ABP_Aura")
    graphs = []
    try:
        graphs = list(abp.get_animation_graphs())
    except Exception as e:
        log("get_animation_graphs ERR", e)
    for g in graphs:
        log("GRAPH", objpath(g))
        for p in ["AnimGraphNode_TransitionResult", "K2Node_VariableGet", "K2Node_VariableSet",
                  "K2Node_CallFunction", "K2Node_CommutativeAssociativeBinaryOperator",
                  "K2Node_PromotableOperator", "K2Node_DynamicCast", "K2Node_AnimGetter",
                  "K2Node_Event", "K2Node_ExecutionSequence", "AnimGraphNode_SequencePlayer",
                  "AnimGraphNode_BlendSpacePlayer", "AnimGraphNode_StateResult"]:
            for i in range(0, 12):
                n = load(g, "%s_%d" % (p, i))
                if n:
                    log("   NODE %-40s title=%s class=%s" % (short(n), display_name(n), n.get_class().get_name()))

def dump_ga():
    log("========== GA_Electrocute ==========")
    ga = unreal.load_asset("/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute")
    log("GA:", objpath(ga), "class:", ga.get_class().get_name())
    cls = ga.generated_class()
    log("generated class:", objpath(cls))
    if cls:
        cdo = unreal.get_default_object(cls)
        log("CDO:", cdo)
        for prop in ["startup_input_tag", "ability_tags", "instanced_per_execution", "instancing_policy",
                     "net_execution_policy", "b_retrigger_instanced_ability", "b_allow_interrupt_after_blend_out"]:
            log("  %s = %s" % (prop, gp(cdo, prop)))
        try:
            log("  asset_tags =", cdo.get_asset_tags())
        except Exception as e:
            log("  asset_tags ERR", e)

    for gname in ["EventGraph", "K2_ActivateAbility", "ExecuteUbergraph_GA_Electrocute"]:
        g = load(ga, gname)
        log("graph", gname, "=>", objpath(g))
        if not g:
            try:
                g = unreal.BlueprintEditorLibrary.find_graph(ga, gname)
                log("  find_graph =>", objpath(g))
            except Exception as e:
                log("  find_graph ERR", e)
        if g:
            for p in ["K2Node_Event", "K2Node_CallFunction", "K2Node_Message", "K2Node_VariableGet",
                      "K2Node_VariableSet", "K2Node_IfThenElse", "K2Node_ExecutionSequence",
                      "K2Node_LatentAbilityCall", "K2Node_DynamicCast", "K2Node_CustomEvent",
                      "K2Node_FunctionEntry", "K2Node_FunctionResult"]:
                for i in range(0, 15):
                    n = load(g, "%s_%d" % (p, i))
                    if n:
                        log("   NODE %-40s title=%s class=%s" % (short(n), display_name(n), n.get_class().get_name()))

def dump_bpchar():
    log("========== BP_AuraCharacter ==========")
    bp = unreal.load_asset("/Game/Blueprints/Character/Aura/BP_AuraCharacter")
    for gname in ["EventGraph", "SetInShockLoop"]:
        g = load(bp, gname)
        log("graph", gname, "=>", objpath(g))
        if not g:
            try:
                g = unreal.BlueprintEditorLibrary.find_graph(bp, gname)
                log("  find_graph =>", objpath(g))
            except Exception:
                pass
        if g:
            for p in ["K2Node_Event", "K2Node_CallFunction", "K2Node_Message", "K2Node_VariableGet",
                      "K2Node_VariableSet", "K2Node_IfThenElse", "K2Node_ExecutionSequence",
                      "K2Node_DynamicCast", "K2Node_FunctionEntry", "K2Node_FunctionResult",
                      "K2Node_Self", "K2Node_ComponentBoundEvent"]:
                for i in range(0, 15):
                    n = load(g, "%s_%d" % (p, i))
                    if n:
                        log("   NODE %-40s title=%s class=%s" % (short(n), display_name(n), n.get_class().get_name()))

    log("--- variables ---")
    try:
        for g in [x for x in dir(bp) if "variable" in x.lower()]:
            log("  dir:", g)
    except Exception:
        pass

def introspect():
    log("========== INTROSPECT ==========")
    ga = unreal.load_asset("/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute")
    g = load(ga, "EventGraph")
    n = load(g, "K2Node_Message_0") if g else None
    if n:
        log("K2Node_Message_0 class:", n.get_class().get_name())
        log("dir node:", [x for x in dir(n) if any(k in x.lower() for k in ["pin", "title", "display", "function", "variable", "node"])])
        for prop in ["function_reference", "variable_reference", "pins", "node_pos_x", "node_comment"]:
            try:
                log("  prop", prop, "=", n.get_editor_property(prop))
            except Exception as e:
                log("  prop", prop, "ERR", e)
    log("dir BlueprintEditorLibrary:", [x for x in dir(unreal.BlueprintEditorLibrary) if "graph" in x.lower() or "node" in x.lower()])

try:
    dump_baked()
except Exception:
    log("BAKED FATAL:\n" + traceback.format_exc())
try:
    dump_graph_nodes()
except Exception:
    log("GRAPHS FATAL:\n" + traceback.format_exc())
try:
    dump_ga()
except Exception:
    log("GA FATAL:\n" + traceback.format_exc())
try:
    dump_bpchar()
except Exception:
    log("BPCHAR FATAL:\n" + traceback.format_exc())
try:
    introspect()
except Exception:
    log("INTROSPECT FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_abp3.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
