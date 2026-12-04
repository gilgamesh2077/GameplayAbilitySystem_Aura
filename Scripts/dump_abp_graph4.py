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

def disp(o):
    try:
        fn = getattr(unreal.SystemLibrary, "get_display_name", None)
        if fn:
            return str(fn(o))
    except Exception as e:
        return "ERR:%s" % e
    return "?"

def load(outer, name):
    try:
        return unreal.load_object(outer, name)
    except Exception:
        return None

def dump_graph(g, label=""):
    log("GRAPH", label, objpath(g))
    for prefix in ["AnimStateNode", "AnimStateTransitionNode", "AnimStateConduitNode",
                   "AnimStateEntryNode", "AnimGraphNode_StateResult", "AnimGraphNode_SequencePlayer",
                   "AnimGraphNode_BlendSpacePlayer", "AnimGraphNode_TransitionResult",
                   "K2Node_VariableGet", "K2Node_VariableSet", "K2Node_CallFunction",
                   "K2Node_CommutativeAssociativeBinaryOperator", "K2Node_PromotableOperator",
                   "K2Node_DynamicCast", "K2Node_AnimGetter", "K2Node_Event", "K2Node_ExecutionSequence",
                   "K2Node_Not_PreBool", "AnimGraphNode_Slot"]:
        for i in range(0, 24):
            n = load(g, "%s_%d" % (prefix, i))
            if n:
                title = disp(n)
                log("   %-38s title=%s class=%s comment=%r" % (
                    short(n), title, n.get_class().get_name(), gp(n, "node_comment")))
                if "SequencePlayer" in prefix or "BlendSpacePlayer" in prefix:
                    node = gp(n, "node")
                    if node is not None:
                        for p in ["sequence", "blend_space", "play_rate", "loop"]:
                            try:
                                log("        %s = %s" % (p, objpath(node.get_editor_property(p)) if "sequence" in p or "blend" in p else node.get_editor_property(p)))
                            except Exception:
                                pass
                if "TransitionNode" == prefix:
                    log("        priority=%s disabled=%s bidir=%s comment=%r" % (
                        gp(n, "priority_order"), gp(n, "b_disabled"), gp(n, "bidirectional"), gp(n, "node_comment")))
                    bg = gp(n, "bound_graph")
                    log("        rule graph:", objpath(bg))
                    if bg:
                        dump_graph(bg, "rule:" + short(n))

def main():
    abp = unreal.load_asset("/Game/Blueprints/Character/Aura/ABP_Aura")
    log("dir SystemLibrary get_display_name:", hasattr(unreal.SystemLibrary, "get_display_name"))
    graphs = list(abp.get_animation_graphs())
    for g in graphs:
        try:
            dump_graph(g)
        except Exception:
            log("FATAL graph %s:\n%s" % (objpath(g), traceback.format_exc()))

try:
    main()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_abp4.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
