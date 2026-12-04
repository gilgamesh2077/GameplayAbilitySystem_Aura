import unreal
import traceback

OUT = []

def log(*args):
    OUT.append(" ".join(str(a) for a in args))

def gp(obj, name, default="<ERR>"):
    try:
        return obj.get_editor_property(name)
    except Exception as e:
        return default

def pname(o):
    try:
        if o is None:
            return "None"
        return o.get_path_name()
    except Exception:
        return str(o)

def dump_input():
    log("========== INPUT CONFIG ==========")
    try:
        cfg = unreal.load_asset("/Game/Blueprints/Input/DA_AuraInputConfig")
        log("cfg:", cfg)
        arr = gp(cfg, "ability_input_action", [])
        log("AbilityInputAction count =", len(arr))
        from collections import Counter
        tags = []
        for i, m in enumerate(arr):
            ia = gp(m, "input_action", None)
            tag = gp(m, "input_tag", None)
            tags.append(str(tag))
            log("  [%d] action=%s tag=%s" % (i, pname(ia), tag))
        log("tag counts:", dict(Counter(tags)))
    except Exception:
        log("INPUT CFG FATAL:\n" + traceback.format_exc())

    log("---------- IMC ----------")
    try:
        imc = unreal.load_asset("/Game/Blueprints/Input/IMC_AuraContext")
        maps = gp(imc, "mappings", [])
        log("Mappings count =", len(maps))
        from collections import Counter
        pairs = []
        for i, m in enumerate(maps):
            a = gp(m, "action", None)
            k = gp(m, "key", None)
            keyname = gp(k, "key_name", "?")
            trig = [t.get_class().get_name() for t in (gp(m, "triggers", []) or [])]
            mods = [x.get_class().get_name() for x in (gp(m, "modifiers", []) or [])]
            pairs.append((pname(a), str(keyname)))
            log("  [%d] action=%s key=%s triggers=%s modifiers=%s" % (i, pname(a), keyname, trig, mods))
        log("pair counts:", dict(Counter(pairs)))
    except Exception:
        log("IMC FATAL:\n" + traceback.format_exc())

    log("---------- Input Actions ----------")
    for path in ["/Game/Blueprints/Input/InputAction/IA_RMB",
                 "/Game/Blueprints/Input/InputAction/IA_LMB"]:
        try:
            ia = unreal.load_asset(path)
            log(path, "value_type=", gp(ia, "value_type"),
                "triggers=", [t.get_class().get_name() for t in (gp(ia, "triggers", []) or [])],
                "modifiers=", [x.get_class().get_name() for x in (gp(ia, "modifiers", []) or [])],
                "consume_input=", gp(ia, "b_consume_input"),
                "trigger_when_paused=", gp(ia, "b_trigger_when_paused"))
        except Exception:
            log(path, "FATAL:\n" + traceback.format_exc())


def dump_abilities():
    log("========== ABILITY / CHARACTER ==========")
    for bp_path in ["/Game/Blueprints/Character/Aura/BP_AuraCharacter",
                    "/Game/Blueprints/Player/BP_AuraPlayerController"]:
        try:
            bp = unreal.load_asset(bp_path)
            cdo = unreal.get_default_object(bp.generated_class())
            log("---", bp_path, "CDO:", cdo)
            for prop in ["startup_abilities", "startup_passive_abilities",
                         "input_config", "aura_context", "ability_system_component"]:
                val = gp(cdo, prop, "<none>")
                if isinstance(val, (list, tuple)):
                    log("  %s (%d):" % (prop, len(val)))
                    for i, v in enumerate(val):
                        log("    [%d] %s" % (i, pname(v)))
                else:
                    log("  %s = %s" % (prop, pname(val) if val != "<none>" else "<no property>"))
        except Exception:
            log(bp_path, "FATAL:\n" + traceback.format_exc())

    log("---------- GA_Electrocute CDO ----------")
    try:
        ga = unreal.load_asset("/Game/Blueprints/AbilitySystem/Aura/Abilities/Offensive/Lightning/GA_Electrocute")
        cdo = unreal.get_default_object(ga.generated_class())
        log("CDO:", cdo)
        for prop in ["startup_input_tag", "ability_tags", "asset_tags", "cancel_abilities_with_tag",
                     "activation_owned_tags", "activation_blocked_tags", "activation_required_tags",
                     "cooldown_gameplay_effect", "cost_gameplay_effect", "instancing_policy",
                     "net_execution_policy", "b_retrigger_instanced_ability", "b_retrigger_instanced_ability",
                     "replication_policy", "b_server_respects_remote_ability_cooldown"]:
            val = gp(cdo, prop, "<none>")
            log("  %s = %s" % (prop, val if val != "<none>" else "<no property>"))
        try:
            log("  get_asset_tags() =", cdo.get_asset_tags())
        except Exception as e:
            log("  get_asset_tags ERR:", e)
    except Exception:
        log("GA FATAL:\n" + traceback.format_exc())


def dump_montage():
    log("========== MONTAGE ==========")
    try:
        m = unreal.load_asset("/Game/Phoebe/Phoebe_Electrocution_Start_Montage")
        log("montage:", m)
        for prop in ["sequence_length", "rate_scale", "loop_count", "b_enable_auto_blend_out",
                     "blend_in_time", "blend_out_time", "blend_out_trigger_time"]:
            log("  %s = %s" % (prop, gp(m, prop)))
        secs = gp(m, "composite_sections", [])
        log("  sections:", [(gp(s, "section_name"), gp(s, "next_section_name"), gp(s, "link_method")) for s in secs])
        notes = gp(m, "notifies", [])
        log("  notify count:", len(notes))
        for n in notes:
            log("    notify name=%s trigger_time=%s duration=%s object=%s class=%s link=%s" % (
                gp(n, "notify_name"), gp(n, "trigger_time"), gp(n, "duration"),
                pname(gp(n, "notify", None)), gp(n, "notify", None).get_class().get_name() if gp(n, "notify", None) else "?",
                gp(n, "link_method")))
            obj = gp(n, "notify", None)
            if obj:
                for q in ["event_tag", "montage_tag"]:
                    try:
                        log("       %s = %s" % (q, obj.get_editor_property(q)))
                    except Exception:
                        pass
        try:
            tracks = gp(m, "slot_anim_tracks", [])
            for t in tracks:
                log("  slot track slot=", gp(gp(t, "slot_node", None), "slot_name", "?"))
        except Exception:
            pass
    except Exception:
        log("MONTAGE FATAL:\n" + traceback.format_exc())


def node_label(n):
    cls = n.get_class().get_name()
    extra = ""
    for prop in ["function_reference", "variable_reference", "property_name", "event_reference"]:
        try:
            v = n.get_editor_property(prop)
            if v:
                mn = getattr(v, "member_name", None)
                extra += " %s=%s" % (prop, mn if mn else v)
        except Exception:
            pass
    return "%s %s" % (cls, extra)


def dump_graph(g, indent="  "):
    try:
        nodes = g.get_editor_property("nodes")
    except Exception as e:
        log(indent, "graph", g.get_name(), "nodes ERR", e)
        return
    log(indent, "GRAPH", g.get_name(), "class=", g.get_class().get_name(), "nodes=", len(nodes))
    for n in nodes:
        log(indent, "  NODE", node_label(n), "pos=", gp(n, "node_pos_x"), gp(n, "node_pos_y"))
        cls = n.get_class().get_name()
        if "AnimState" in cls and "Transition" in cls:
            log(indent, "    transition priority=", gp(n, "priority_order"),
                "disabled=", gp(n, "b_disabled"), "crossfade=", gp(n, "crossfade_duration"),
                "bidirectional=", gp(n, "bidirectional"))
            try:
                log(indent, "    prev=", n.get_previous_state().get_state_name(),
                    "next=", n.get_next_state().get_state_name())
            except Exception as e:
                log(indent, "    prev/next ERR", e)
                try:
                    for pin in n.get_editor_property("pins"):
                        log(indent, "      pin", pin.get_editor_property("pin_name"),
                            "dir", pin.get_editor_property("direction"),
                            "linked", [(lp.get_owning_node().get_class().get_name(), lp.get_owning_node().get_editor_property("node_pos_x")) for lp in pin.get_editor_property("linked_to")])
                except Exception as e2:
                    log(indent, "      pins ERR", e2)
            bg = gp(n, "bound_graph", None)
            if bg:
                dump_graph(bg, indent + "    ")
        elif "AnimState" in cls:
            bg = gp(n, "bound_graph", None)
            try:
                sn = n.get_state_name()
            except Exception:
                sn = g.get_name()
            log(indent, "    STATE name=", sn, "type=", gp(n, "state_type"),
                "always_reset=", gp(n, "b_always_reset_on_entry"))
            if bg:
                dump_graph(bg, indent + "    ")
        elif "StateMachine" in cls:
            smg = gp(n, "state_machine_graph", None)
            if not smg:
                try:
                    smg = n.get_editor_property("editor_state_machine_graph")
                except Exception:
                    smg = None
            log(indent, "    STATE MACHINE graph=", pname(smg))
            if smg:
                dump_graph(smg, indent + "    ")


def dump_anim_bp():
    log("========== ABP_Aura ==========")
    try:
        abp = unreal.load_asset("/Game/Blueprints/Character/Aura/ABP_Aura")
        log("abp:", abp, "class:", abp.get_class().get_name())
        graphs = []
        for prop in ["ubergraph_pages", "function_graphs"]:
            try:
                arr = abp.get_editor_property(prop)
                log("prop", prop, "count", len(arr))
                graphs += list(arr)
            except Exception as e:
                log("prop", prop, "ERR", e)
        seen = set()
        for g in graphs:
            if not g or pname(g) in seen:
                continue
            seen.add(pname(g))
            dump_graph(g)
    except Exception:
        log("ABP FATAL:\n" + traceback.format_exc())


try:
    dump_input()
    dump_abilities()
    dump_montage()
    dump_anim_bp()
except Exception:
    log("FATAL:\n" + traceback.format_exc())

with open(r"C:\Aura\_dump_electrocute.txt", "w", encoding="utf-8") as f:
    f.write("\n".join(OUT))
