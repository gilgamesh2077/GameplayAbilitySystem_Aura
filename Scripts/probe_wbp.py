import unreal, traceback

OUT = []
def log(*a):
    OUT.append(" ".join(str(x) for x in a))

bp = unreal.load_asset("/Game/Blueprints/UI/SpellMenu/WBP_SpellMenu")
log("bp:", bp, type(bp))
for p in ("ubergraph_pages", "function_graphs", "macro_graphs", "event_graphs", "widget_tree"):
    try:
        v = bp.get_editor_property(p)
        log(p, "->", type(v), repr(v)[:300])
    except Exception as e:
        log(p, "ERR", repr(e))

for name in ("EventGraph", "UbergraphPages", "WidgetTree"):
    try:
        o = unreal.load_object(bp, name)
        log("load_object", name, "->", o)
        if o:
            try:
                nodes = o.get_editor_property("nodes")
                log("   nodes:", len(nodes), [n.get_name() for n in nodes][:12])
            except Exception as e:
                log("   nodes ERR", repr(e))
    except Exception as e:
        log("load_object", name, "ERR", repr(e))

# dump subobject paths of the package
try:
    tree = bp.get_editor_property("widget_tree")
    log("tree:", tree)
    if tree:
        try:
            log("   root:", tree.get_editor_property("root_widget"))
        except Exception as e:
            log("   root ERR", repr(e))
        try:
            log("   all:", len(tree.get_editor_property("all_widgets")))
        except Exception as e:
            log("   all ERR", repr(e))
except Exception:
    log(traceback.format_exc())

with open(r"C:\Aura\_probe_wbp.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
