import unreal, traceback

OUT = []
def log(*a):
    OUT.append(" ".join(str(x) for x in a))

names = [n for n in dir(unreal) if any(k in n for k in ("Blueprint", "Graph", "Node", "Kismet"))]
log("MATCHING CLASSES:")
for n in names:
    log("  ", n)

for cls_name in ("BlueprintEditorLibrary", "KismetEditorUtilities", "EdGraphNode", "EdGraph", "KismetSystemLibrary"):
    cls = getattr(unreal, cls_name, None)
    log("")
    log("CLASS", cls_name, "->", cls)
    if cls is None:
        continue
    try:
        log("  funcs:", [f for f in dir(cls) if not f.startswith("_")][:80])
    except Exception as e:
        log("  ERR", repr(e))

bp = unreal.load_asset("/Game/Blueprints/UI/SpellMenu/WBP_SpellMenu")
log("")
log("BlueprintEditorLibrary has find_event_graph:", hasattr(unreal, "BlueprintEditorLibrary") and hasattr(unreal.BlueprintEditorLibrary, "find_event_graph"))
if hasattr(unreal, "BlueprintEditorLibrary"):
    try:
        g = unreal.BlueprintEditorLibrary.find_event_graph(bp)
        log(" find_event_graph ->", g)
    except Exception:
        log(" find_event_graph ERR\n" + traceback.format_exc())

g = unreal.load_object(bp, "EventGraph")
log("EventGraph:", g)
for nname in ("K2Node_Event_0", "K2Node_CallFunction_0", "K2Node_CustomEvent_0"):
    n = unreal.load_object(g, nname)
    log(" node", nname, "->", n)
    if n:
        for prop in ("node_pos_x", "custom_function_name", "function_reference", "pins"):
            try:
                log("   ", prop, "=", repr(n.get_editor_property(prop))[:200])
            except Exception as e:
                log("   ", prop, "ERR", repr(e))

with open(r"C:\Aura\_probe_api.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
