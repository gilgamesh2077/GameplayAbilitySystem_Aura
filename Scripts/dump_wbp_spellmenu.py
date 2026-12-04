import unreal, traceback

OUT = []

def log(*a):
    OUT.append(" ".join(str(x) for x in a))

def gp(o, n, d=None):
    try:
        return o.get_editor_property(n)
    except Exception:
        return d

def nm(o):
    try:
        return o.get_name()
    except Exception:
        return str(o)

def cls(o):
    try:
        return o.get_class().get_name()
    except Exception:
        return "?"

def path(o):
    try:
        return o.get_path_name()
    except Exception:
        return str(o)

def tagstr(t):
    try:
        return t.get_editor_property("tag_name").get_editor_property("name") or "<empty>"
    except Exception:
        return repr(t)

def node_member(n):
    parts = []
    for prop in ("function_reference", "variable_reference", "delegate_reference",
                 "macro_reference", "event_reference", "struct_type"):
        v = gp(n, prop)
        if v is None:
            continue
        try:
            mn = v.get_editor_property("member_name")
        except Exception:
            mn = None
        if mn:
            parts.append("%s=%s" % (prop, mn))
    cf = gp(n, "custom_function_name")
    if cf:
        parts.append("custom=%s" % cf)
    try:
        t = n.get_node_title()
        if t:
            parts.append("title=%r" % t)
    except Exception:
        pass
    return " ".join(parts)

def dump_bp(bppath):
    log("")
    log("=" * 80)
    log("BP: " + bppath)
    bp = unreal.load_asset(bppath)
    if not bp:
        log("  LOAD FAILED")
        return
    log("  class: " + cls(bp))

    # ---- widget tree ----
    try:
        tree = gp(bp, "widget_tree")
        ws = gp(tree, "all_widgets") or []
        log("  WIDGET TREE  (%d widgets)" % len(ws))
        for w in ws:
            extra = []
            for prop in ("input_tag", "ability_type", "ability_tag", "status_tag", "b_is_offensive"):
                v = gp(w, prop)
                if v is None:
                    continue
                try:
                    extra.append("%s=%s" % (prop, tagstr(v)))
                except Exception:
                    extra.append("%s=%r" % (prop, v))
            log("    %-42s %-32s %s" % (nm(w), cls(w), " ".join(extra)))
    except Exception:
        log("  WIDGET TREE ERR\n" + traceback.format_exc())

    # ---- graphs ----
    graph_groups = []
    for prop in ("ubergraph_pages", "function_graphs", "macro_graphs",
                 "delegate_signature_graphs", "event_graphs"):
        gs = gp(bp, prop)
        if gs is None:
            continue
        try:
            for g in gs:
                graph_groups.append((prop, g))
        except Exception:
            pass

    log("  GRAPH COUNT: %d" % len(graph_groups))
    for prop, g in graph_groups:
        gname = gp(g, "graph_name") or nm(g)
        nodes = gp(g, "nodes") or []
        log("")
        log("  --- GRAPH [%s] %s  (%d nodes) ---" % (prop, gname, len(nodes)))
        pin_owner = {}
        nodeinfo = []
        for n in nodes:
            nname = nm(n)
            pins = gp(n, "pins") or []
            for p in pins:
                pin_owner[path(p)] = (nname, gp(p, "pin_name"))
        for n in nodes:
            nname = nm(n)
            log("    NODE %s  [%s]  %s" % (nname, cls(n), node_member(n)))
            pins = gp(n, "pins") or []
            for p in pins:
                pn = gp(p, "pin_name")
                dv = gp(p, "default_value")
                links = gp(p, "linked_to") or []
                parts = []
                if dv not in (None, "", "None"):
                    parts.append("default=%r" % dv)
                if links:
                    tgt = []
                    for l in links:
                        lp = path(l)
                        owner, lpn = pin_owner.get(lp, ("?", "?"))
                        tgt.append("%s.%s" % (owner, lpn))
                    parts.append("-> " + ", ".join(tgt))
                if parts:
                    log("        .%s  %s" % (pn, "   ".join(parts)))

def dump_cdo(bppath):
    log("")
    log("-" * 40)
    log("CDO DEFAULTS: " + bppath)
    bp = unreal.load_asset(bppath)
    if not bp:
        log("  LOAD FAILED")
        return
    cdo = gp(bp, "generated_class")
    if not cdo:
        return
    try:
        cdo = cdo.get_editor_property("class_default_object")
    except Exception:
        pass
    for prop in ("ability_info", "ability", "startup_input_tag", "ability_tag", "ability_type",
                 "status_tag", "input_tag", "level_requirement", "startup_abilities",
                 "startup_passive_abilities", "spell_menu_widget_controller_class",
                 "overlay_widget_class", "ability_information"):
        v = gp(cdo, prop)
        if v is None:
            continue
        try:
            log("  %s = %r" % (prop, v))
        except Exception:
            log("  %s = <unprintable>" % prop)

def main():
    for bp in [
        "/Game/Blueprints/UI/SpellMenu/WBP_SpellMenu",
        "/Game/Blueprints/UI/SpellMenu/WBP_EquippedSpell_Row",
        "/Game/Blueprints/UI/SpellGlobes/WBP_Equipped_RowButton",
        "/Game/Blueprints/UI/SpellGlobes/WBP_SpellGlobe_Button",
        "/Game/Blueprints/UI/SpellMenu/WBP_OffensiveSpellTree",
        "/Game/Blueprints/UI/SpellMenu/WBP_PassiveSpellTree",
        "/Game/Blueprints/UI/WidgetController/BP_SpellMenuWidgetController",
        "/Game/Blueprints/UI/HUD/BP_AuraHUD",
    ]:
        try:
            dump_bp(bp)
        except Exception:
            log("FATAL dumping %s\n%s" % (bp, traceback.format_exc()))

    # AbilityInfo data asset
    try:
        log("")
        log("=" * 80)
        log("DA_AbilityInfo")
        da = unreal.load_asset("/Game/Blueprints/AbilitySystem/Data/DA_AbilityInfo")
        infos = gp(da, "ability_information") or []
        log("  rows: %d" % len(infos))
        for i, info in enumerate(infos):
            log("  [%d] AbilityTag=%s AbilityType=%s InputTag=%s StatusTag=%s LevelReq=%s Ability=%s Icon=%s BG=%s" % (
                i,
                tagstr(gp(info, "ability_tag")),
                tagstr(gp(info, "ability_type")),
                tagstr(gp(info, "input_tag")),
                tagstr(gp(info, "status_tag")),
                gp(info, "level_requirement"),
                path(gp(info, "ability")),
                path(gp(info, "ability_icon")),
                path(gp(info, "background_material")),
            ))
    except Exception:
        log("DA_AbilityInfo ERR\n" + traceback.format_exc())

try:
    main()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_spellmenu.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
