import unreal
import traceback

OUT = []

def log(*args):
    OUT.append(" ".join(str(a) for a in args))

def gp(obj, name, default=None):
    try:
        return obj.get_editor_property(name)
    except Exception as e:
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

def pin_desc(pin):
    try:
        name = pin.get_editor_property("pin_name")
        direction = pin.get_editor_property("direction")
        default = pin.get_editor_property("default_value")
        links = []
        for lp in pin.get_editor_property("linked_to"):
            ln = lp.get_owning_node()
            links.append("%s(%s)" % (short(ln), ln.get_class().get_name()))
        return "%s dir=%s default=%r links=%s" % (name, direction, default, links)
    except Exception as e:
        return "PINERR %s" % e

def dump_node(n, indent="  "):
    cls = n.get_class().get_name()
    parts = ["%sNODE %s" % (indent, cls)]
    for prop in ["function_reference", "variable_reference", "property_name", "event_reference"]:
        m = member(n, prop)
        if m:
            parts.append("%s=%s" % (prop, m))
    for prop in ["target_type", "b_can_enter_transition", "b_desired_transition_return_value"]:
        try:
            v = n.get_editor_property(prop)
            if v is not None:
                parts.append("%s=%s" % (prop, v))
        except Exception:
            pass
    log(" ".join(parts))
    try:
        for pin in n.get_editor_property("pins"):
            log(indent, "   ", pin_desc(pin))
    except Exception as e:
        log(indent, "   pins ERR", e)

def dump_graph(g, indent="  ", depth=0):
    if g is None or depth > 4:
        return
    try:
        nodes = g.get_editor_property("nodes")
    except Exception as e:
        log(indent, "GRAPH", short(g), "nodes ERR", e)
        return
    log(indent, "GRAPH", short(g), "class", g.get_class().get_name(), "nodes", len(nodes))
    for n in nodes:
        cls = n.get_class().get_name()
        dump_node(n, indent)
        if "AnimStateTransitionNode" == cls:
            log(indent, "  >> transition prev/next:")
            try:
                pins = n.get_editor_property("pins")
                for pin in pins:
                    log(indent, "     ", pin_desc(pin))
            except Exception:
                pass
            bg = gp(n, "bound_graph")
            if bg:
                dump_graph(bg, indent + "    ", depth + 1)
        elif cls == "AnimStateNode":
            bg = gp(n, "bound_graph")
            if bg:
                dump_graph(bg, indent + "    ", depth + 1)
        elif "StateMachine" in cls:
            smg = gp(n, "editor_state_machine_graph")
            log(indent, "  >> state machine graph:", objpath(smg))
            if smg:
                dump_graph(smg, indent + "    ", depth + 1)

def load_try(outer, name):
    for desc, call in [
        ("outer+name", lambda: unreal.load_object(outer, name)),
        ("fullpath", lambda: unreal.load_object(None, outer.get_path_name() + ":" + name)),
    ]:
        try:
            o = call()
            log("load", name, "via", desc, "=>", objpath(o))
            if o:
                return o
        except Exception as e:
            log("load", name, "via", desc, "ERR", e)
    return None

def dump_abp():
    abp = unreal.load_asset("/Game/Blueprints/Character/Aura/ABP_Aura")
    log("ABP:", objpath(abp))
    try:
        log("dir graph-ish:", [x for x in dir(abp) if "graph" in x.lower() or "variable" in x.lower()])
    except Exception as e:
        log("dir ERR", e)
    try:
        vs = abp.get_editor_property("new_variables")
        log("new_variables:", len(vs))
        for v in vs:
            log("   var:", gp(v, "var_name"), "type=", gp(v, "var_type"), "default=", gp(v, "default_value"))
    except Exception as e:
        log("new_variables ERR", e)

    anim_graph = load_try(abp, "AnimGraph")
    if not anim_graph:
        # find via generated class?
        log("AnimGraph not loaded by name")
        return
    dump_graph(anim_graph)
    ev = load_try(abp, "EventGraph")
    if ev:
        dump_graph(ev)

try:
    dump_abp()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_abp.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
