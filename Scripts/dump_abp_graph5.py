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

def load(outer, name):
    try:
        return unreal.load_object(outer, name)
    except Exception:
        return None

def main():
    abp = unreal.load_asset("/Game/Blueprints/Character/Aura/ABP_Aura")
    graphs = list(abp.get_animation_graphs())
    # state machine graph = outer of a state node = outer of state graph
    smg = None
    for g in graphs:
        try:
            o1 = g.get_outer()
            if o1 and "AnimStateNode" in o1.get_class().get_name():
                o2 = o1.get_outer()
                if o2 and "StateMachineGraph" in o2.get_class().get_name():
                    smg = o2
                    break
        except Exception:
            pass
    log("SMG:", objpath(smg))
    if not smg:
        return

    log("=== STATES ===")
    for i in range(0, 10):
        st = load(smg, "AnimStateNode_%d" % i)
        if not st:
            continue
        bg = gp(st, "bound_graph")
        log("STATE[%d] %s graph=%s alwaysReset=%s comment=%r" % (
            i, short(st), objpath(bg), gp(st, "b_always_reset_on_entry"), gp(st, "node_comment")))
        # sequence player loop
        for j in range(0, 4):
            sp = load(bg, "AnimGraphNode_SequencePlayer_%d" % j) if bg else None
            if sp:
                node = gp(sp, "node")
                try:
                    log("    SP[%d] sequence=%s loop=%s rate=%s" % (
                        j, objpath(node.get_editor_property("sequence")),
                        node.get_editor_property("b_loop_animation"),
                        node.get_editor_property("play_rate")))
                except Exception as e:
                    log("    SP[%d] ERR %s" % (j, e))
            bs = load(bg, "AnimGraphNode_BlendSpacePlayer_%d" % j) if bg else None
            if bs:
                node = gp(bs, "node")
                try:
                    log("    BSP[%d] blend=%s loop=%s" % (
                        j, objpath(node.get_editor_property("blend_space")),
                        node.get_editor_property("b_loop")))
                except Exception as e:
                    log("    BSP[%d] ERR %s" % (j, e))

    log("=== TRANSITIONS ===")
    for i in range(0, 20):
        tr = load(smg, "AnimStateTransitionNode_%d" % i)
        if not tr:
            continue
        bg = gp(tr, "bound_graph")
        title = None
        try:
            title = tr.get_node_title() if hasattr(tr, "get_node_title") else None
        except Exception:
            pass
        log("TRANS[%d] shared=%s sharedName=%r disabled=%s bidir=%s priority=%s crossfade=%s title=%s graph=%s comment=%r" % (
            i, gp(tr, "b_shared_rules"), gp(tr, "shared_rules_name"), gp(tr, "b_disabled"),
            gp(tr, "bidirectional"), gp(tr, "priority_order"), gp(tr, "crossfade_duration"),
            title, objpath(bg), gp(tr, "node_comment")))
        # result default
        if bg:
            res = load(bg, "AnimGraphNode_TransitionResult_0")
            if res:
                node = gp(res, "node")
                try:
                    log("    result bCanEnter default=%s" % node.get_editor_property("b_can_enter_transition"))
                except Exception as e:
                    log("    result ERR %s" % e)
            # list rule node classes
            for p in ["K2Node_VariableGet", "K2Node_CallFunction", "K2Node_PromotableOperator",
                      "K2Node_AnimGetter", "K2Node_CommutativeAssociativeBinaryOperator",
                      "K2Node_Not_PreBool"]:
                names = []
                for j in range(0, 6):
                    n = load(bg, "%s_%d" % (p, j))
                    if n:
                        names.append(short(n))
                if names:
                    log("    rule nodes:", p, names)
        try:
            prev = tr.get_previous_state()
            nxt = tr.get_next_state()
            log("    prev=%s next=%s" % (prev.get_state_name() if prev else None, nxt.get_state_name() if nxt else None))
        except Exception as e:
            log("    prev/next ERR", e)

    log("=== CONDUIT ===")
    for i in range(0, 4):
        cd = load(smg, "AnimStateConduitNode_%d" % i)
        if not cd:
            continue
        bg = gp(cd, "bound_graph")
        log("CONDUIT[%d] %s graph=%s comment=%r" % (i, short(cd), objpath(bg), gp(cd, "node_comment")))
        if bg:
            res = load(bg, "AnimGraphNode_TransitionResult_0")
            if res:
                node = gp(res, "node")
                try:
                    log("    result bCanEnter default=%s" % node.get_editor_property("b_can_enter_transition"))
                except Exception as e:
                    log("    result ERR %s" % e)
            for p in ["K2Node_VariableGet", "K2Node_CallFunction", "K2Node_PromotableOperator",
                      "K2Node_AnimGetter", "K2Node_CommutativeAssociativeBinaryOperator"]:
                names = []
                for j in range(0, 6):
                    n = load(bg, "%s_%d" % (p, j))
                    if n:
                        names.append(short(n))
                if names:
                    log("    rule nodes:", p, names)

try:
    main()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_abp5.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
