"""Parse UE T3D blueprint exports (UTF-16LE) and print exec flow per graph."""
import re
import sys

BEGIN_RE = re.compile(r'^(\s*)Begin Object (?:Class=(\S+) )?Name="([^"]*)"(.*)$')
END_RE = re.compile(r'^(\s*)End Object\s*$')
PIN_RE = re.compile(r'CustomProperties Pin \((.*)\)\s*$')
EXPORT_RE = re.compile(r'ExportPath="([^"]*)"')
OUT = []


def log(*a):
    OUT.append(" ".join(str(x) for x in a))


def read_text(path):
    raw = open(path, "rb").read()
    if raw[:2] in (b"\xff\xfe", b"\xfe\xff"):
        return raw.decode("utf-16")
    if raw[:3] == b"\xef\xbb\xbf":
        return raw.decode("utf-8-sig")
    return raw.decode("utf-8", errors="replace")


def parse_func_ref(text):
    d = {}
    for key in ("MemberParent", "MemberName", "bSelfContext", "MemberGuid"):
        m = re.search(key + r'="?([^",)]+)"?', text)
        if m:
            d[key] = m.group(1)
    return d


def short_class(cls):
    return cls.split(".")[-1].strip()


def parse(path):
    nodes = []
    stack = []
    graph = None
    for line in read_text(path).splitlines():
        raw = line.rstrip()
        m = BEGIN_RE.match(raw)
        if m:
            depth = len(m.group(1))
            cls_full = m.group(2)
            if not cls_full:
                ep = EXPORT_RE.search(m.group(4) or "")
                cls_full = ep.group(1).split("'")[0] if ep else "Unknown"
            cls = short_class(cls_full)
            name = m.group(3)
            stack.append({"class": cls, "name": name})
            if cls == "EdGraph":
                graph = name
            nodes.append({
                "class": cls,
                "name": name,
                "depth": depth,
                "graph": graph,
                "func": None,
                "var": None,
                "delegate": None,
                "custom_event": None,
                "pins": [],
                "pos": None,
            })
            continue
        if END_RE.match(raw):
            if stack:
                popped = stack.pop()
                if popped["class"] == "EdGraph":
                    graph = None
            continue
        if not stack or not nodes:
            continue
        cur = nodes[-1]
        s = raw.strip()
        if s.startswith("FunctionReference=("):
            cur["func"] = parse_func_ref(s)
        elif s.startswith("VariableReference=("):
            cur["var"] = parse_func_ref(s)
        elif s.startswith("DelegateReference=("):
            cur["delegate"] = parse_func_ref(s)
        elif s.startswith("CustomFunctionName="):
            cur["custom_event"] = s.split("=", 1)[1].strip('"')
        elif s.startswith("NodePosX="):
            cur["pos"] = (s.split("=")[1], (cur["pos"] or (None, None))[1])
        elif s.startswith("NodePosY="):
            cur["pos"] = ((cur["pos"] or (None, None))[0], s.split("=")[1])
        elif s.startswith("CustomProperties Pin ("):
            body = s[len("CustomProperties Pin ("):]
            pin = {"name": "", "dir": "EGPD_Input", "cat": "", "sub": "", "default": "", "links": []}
            pn = re.search(r'PinName="([^"]*)"', body)
            if pn:
                pin["name"] = pn.group(1)
            d = re.search(r'Direction="([^"]*)"', body)
            if d:
                pin["dir"] = d.group(1)
            c = re.search(r'PinType\.PinCategory="([^"]*)"', body)
            if c:
                pin["cat"] = c.group(1)
            sc = re.search(r'PinType\.PinSubCategoryObject="([^"]*)"', body)
            if sc:
                pin["sub"] = sc.group(1)
            dv = re.search(r'DefaultValue="([^"]*)"', body)
            if dv:
                pin["default"] = dv.group(1)
            lt = re.search(r'LinkedTo=\(([^)]*)\)', body)
            if lt:
                for part in lt.group(1).split(","):
                    part = part.strip()
                    if part:
                        bits = part.split(" ")
                        pin["links"].append(bits[0])
            cur["pins"].append(pin)
    return nodes


def describe(n):
    bits = [n["class"]]
    f = n.get("func")
    if f:
        bits.append("fn=%s" % f.get("MemberName"))
        if f.get("bSelfContext"):
            bits.append("[self]")
        mp = f.get("MemberParent")
        if mp:
            try:
                bits.append("on=%s" % mp.split("'")[-2].split(".")[-1])
            except Exception:
                bits.append("on=%s" % mp)
    v = n.get("var")
    if v:
        bits.append("var=%s" % v.get("MemberName"))
    dg = n.get("delegate")
    if dg:
        bits.append("delegate=%s" % dg.get("MemberName"))
    if n.get("custom_event"):
        bits.append("event=%r" % n["custom_event"])
    return " ".join(bits)


def main(path):
    nodes = parse(path)
    # T3D exports each graph twice (a stub pass and a full pass). Keep the richer copy.
    merged = {}
    for n in nodes:
        key = (n["graph"], n["name"])
        cur = merged.get(key)
        if cur is None or len(n["pins"]) > len(cur["pins"]) or (n["func"] and not cur["func"]):
            merged[key] = n
    nodes = list(merged.values())
    byname = {}
    for n in nodes:
        byname.setdefault(n["name"], n)

    log("=" * 110)
    log("FILE: %s   (unique nodes=%d)" % (path, len(nodes)))

    graphs = {}
    for n in nodes:
        if n["class"].startswith("K2Node"):
            graphs.setdefault(n["graph"] or "<none>", []).append(n)

    for gname, gnodes in graphs.items():
        log("")
        log("### GRAPH: %s  (%d nodes)" % (gname, len(gnodes)))
        for n in gnodes:
            log("  [%s] %s pos=%s" % (n["name"], describe(n), n["pos"]))
            execs = []
            for p in n["pins"]:
                if p["cat"] == "exec" and p["dir"] == "EGPD_Output" and p["links"]:
                    tgt = ", ".join("%s(%s)" % (t, byname.get(t, {}).get("class", "?")) for t in p["links"])
                    execs.append("%s -> %s" % (p["name"], tgt))
            if execs:
                log("      exec: " + " | ".join(execs))
            vals = ["%s=%r" % (p["name"], p["default"]) for p in n["pins"] if p["default"]]
            if vals:
                log("      vals: " + ", ".join(vals))


if __name__ == "__main__":
    files = [a for a in sys.argv[1:] if a.endswith(".T3D")]
    out = [a for a in sys.argv[1:] if a.endswith(".txt")]
    for p in files:
        main(p)
    text = "\n".join(OUT)
    if out:
        with open(out[0], "w", encoding="utf-8") as f:
            f.write(text)
    else:
        sys.stdout.reconfigure(encoding="utf-8")
        print(text)
