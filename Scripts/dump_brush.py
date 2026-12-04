import unreal, traceback

OUT = []
def log(*a):
    OUT.append(" ".join(str(x) for x in a))

def dump_brush(widget, label):
    for prop in ("brush", "color_and_opacity"):
        try:
            v = widget.get_editor_property(prop)
        except Exception as e:
            log("  %-28s %s -> ERR %r" % (label, prop, e))
            continue
        try:
            res = v.get_editor_property("resource_object")
            draw = v.get_editor_property("draw_as")
            tint = v.get_editor_property("tint_color")
            log("  %-28s %-18s draw_as=%s resource=%s tint=%s" % (label, prop, draw, res, tint))
        except Exception:
            log("  %-28s %-18s %s" % (label, prop, v))

def dump_bp(path, widgets):
    log("=" * 90)
    log("BP: " + path)
    bp = unreal.load_asset(path)
    tree = unreal.load_object(bp, "WidgetTree")
    log("  WidgetTree: %s" % tree)
    for wname in widgets:
        w = unreal.load_object(tree, wname) if tree else None
        if not w:
            log("  widget %s: <not found>" % wname)
            continue
        dump_brush(w, wname)

    cls = unreal.BlueprintEditorLibrary.generated_class(bp)
    cdo = unreal.get_default_object(cls) if cls else None
    if cdo:
        for varname in ("SpellIconBrush", "BackgroundBrush", "RingBrush", "TransparentBrush"):
            try:
                v = cdo.get_editor_property(varname)
                log("  CDO %-18s draw_as=%s resource=%s" % (
                    varname, v.get_editor_property("draw_as"), v.get_editor_property("resource_object")))
            except Exception as e:
                log("  CDO %s ERR %r" % (varname, e))

try:
    dump_bp("/Game/Blueprints/UI/SpellGlobes/WBP_SpellGlobe_Button",
            ["Image_Icon", "Image_Background", "Image_Glass", "Image_Selection", "SkillRing"])
    dump_bp("/Game/Blueprints/UI/SpellGlobes/WBP_Equipped_RowButton",
            ["Image_Icon", "Image_Background", "Image_Glass", "Image_Selection"])
except Exception:
    log("FATAL\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_brush.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
