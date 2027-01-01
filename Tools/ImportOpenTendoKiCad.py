"""
Downloads and parses the real public OpenTendo (NES-001 / NES-CPU-07/11) KiCad PCB file
(Redherring32/OpenTendo/Board Files/Motherboard.kicad_pcb) using a balanced S-expression parser,
and emits Assets/Data/NES_CPU_07.json + Content/Data/NES_CPU_07.json for PBR texture generation,
Blender FBX mesh generation, and UE 5.9 C++ MNA circuit simulation + pin-level probing.
"""

import json
import math
import os
import re
import shutil
import urllib.request
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KICAD_URL = "https://raw.githubusercontent.com/Redherring32/OpenTendo/master/Board%20Files/Motherboard.kicad_pcb"
KICAD_CACHE = os.path.join(ROOT, "Assets", "KiCad", "Motherboard.kicad_pcb")
OUT_ASSETS_JSON = os.path.join(ROOT, "Assets", "Data", "NES_CPU_07.json")
OUT_CONTENT_JSON = os.path.join(ROOT, "Content", "Data", "NES_CPU_07.json")

SCALE_CM_PER_MM = 0.125  # 1.25x tabletop scale (~24.53 x 14.84 cm)
PCB_THICKNESS_CM = 0.20
STANDOFF_HEIGHT_CM = 0.15


def download_kicad_if_needed() -> str:
    os.makedirs(os.path.dirname(KICAD_CACHE), exist_ok=True)
    if not os.path.exists(KICAD_CACHE) or os.path.getsize(KICAD_CACHE) < 100000:
        print(f"Downloading {KICAD_URL} ...")
        data = urllib.request.urlopen(KICAD_URL, timeout=60).read()
        with open(KICAD_CACHE, "wb") as f:
            f.write(data)
        print(f"Saved {len(data)} bytes to {KICAD_CACHE}")
    else:
        print(f"Using cached {KICAD_CACHE} ({os.path.getsize(KICAD_CACHE)} bytes)")
    with open(KICAD_CACHE, "r", encoding="utf-8", errors="replace") as f:
        return f.read()


def tokenize_sexp(text: str):
    """Fast regex tokenizer for KiCad S-expressions."""
    token_re = re.compile(r'\(|\)|"(?:\\.|[^"\\])*"|[^\s()]+')
    return token_re.findall(text)


def parse_sexp(text: str):
    tokens = tokenize_sexp(text)
    stack = []
    cur = []
    for tok in tokens:
        if tok == "(":
            nxt = []
            cur.append(nxt)
            stack.append(cur)
            cur = nxt
        elif tok == ")":
            if stack:
                cur = stack.pop()
        else:
            if len(tok) >= 2 and tok[0] == '"' and tok[-1] == '"':
                tok = tok[1:-1].replace('\\"', '"').replace("\\\\", "\\")
            cur.append(tok)
    return cur[0] if cur else []


def find_children(node, key: str):
    if not isinstance(node, list):
        return []
    return [c for c in node if isinstance(c, list) and c and c[0] == key]


def find_child(node, key: str):
    for c in node:
        if isinstance(c, list) and c and c[0] == key:
            return c
    return None


def parse_xy_rot(at_node):
    if not at_node:
        return 0.0, 0.0, 0.0
    x = float(at_node[1])
    y = float(at_node[2])
    r = float(at_node[3]) if len(at_node) >= 4 else 0.0
    return x, y, r


def parse_resistance_ohms(ref: str, val: str) -> float:
    if ref == "FC1":
        return 1.2
    if ref == "FC2":
        return 0.2
    v = val.strip().upper().replace("Ω", "").replace("OHM", "")
    # Resistor arrays: e.g. "12 x 10K", "4 x 6.8K"
    m_arr = re.search(r'X\s*([0-9.]+)\s*([KMR]?)', v)
    if ref.startswith("RA") and m_arr:
        num = float(m_arr.group(1))
        unit = m_arr.group(2)
        return num * (1e6 if unit == "M" else 1e3 if unit == "K" else 1.0)
    if not ref.startswith("R") or ref.startswith("RA"):
        return 0.0
    m = re.match(r'^([0-9.]+)\s*([KMR]?)$', v)
    if not m:
        return 0.0
    num = float(m.group(1))
    unit = m.group(2)
    if unit == "M":
        return num * 1e6
    if unit == "K":
        return num * 1e3
    return num


def classify_component(ref: str, fp_name: str, val: str) -> str:
    fp_l = fp_name.lower()
    if ref.startswith("RA"):
        return "resistor_array"
    if ref.startswith("R"):
        return "resistor"
    if ref.startswith("DA"):
        return "diode_array"
    if ref.startswith("D"):
        return "diode"
    if ref.startswith("FC"):
        return "inductor"
    if ref.startswith("TC"):
        return "cap_trimmer"
    if ref.startswith("BC"):
        return "cap_ceramic"
    if ref.startswith("C"):
        if "cp_radial" in fp_l or "uf" in val.lower():
            return "cap_electrolytic"
        return "cap_ceramic"
    if ref.startswith("Q"):
        return "transistor"
    if ref == "X1":
        return "crystal"
    if ref == "X2":
        return "resonator"
    if ref == "P1":
        return "conn_cart72"
    if ref == "P2":
        return "conn_exp48"
    if ref == "P3":
        return "conn_rf_mod"
    if ref in ("P4", "P5"):
        return "conn_jst7"
    if ref == "P6":
        return "conn_pwrrst5"
    if ref.startswith("U"):
        if "dip-40" in fp_l:
            return "ic_dip40"
        if "dip-24" in fp_l:
            return "ic_dip24"
        if "dip-20" in fp_l:
            return "ic_dip20"
        if "dip-16" in fp_l:
            return "ic_dip16"
        if "dip-14" in fp_l:
            return "ic_dip14"
        return "ic_dip16"
    return "cap_ceramic"


def stitch_outline(edge_segs):
    """Stitch unordered Edge.Cuts segments into a clean closed polygon."""
    if not edge_segs:
        return []
    tol = 0.25  # mm
    unused = list(edge_segs)
    a, b = unused.pop(0)
    poly = [a, b]

    def dist(p, q):
        return math.hypot(p[0] - q[0], p[1] - q[1])

    while unused:
        last = poly[-1]
        best_i = -1
        best_d = 1e9
        best_flip = False
        for i, (s, e) in enumerate(unused):
            ds = dist(last, s)
            de = dist(last, e)
            if ds < best_d:
                best_d = ds
                best_i = i
                best_flip = False
            if de < best_d:
                best_d = de
                best_i = i
                best_flip = True
        if best_i < 0 or best_d > 5.0:
            break
        s, e = unused.pop(best_i)
        nxt = s if best_flip else e
        if dist(nxt, poly[0]) < tol and len(unused) == 0:
            break
        if dist(nxt, poly[-1]) > 0.01:
            poly.append(nxt)

    # Remove duplicate closing vertex
    if len(poly) > 2 and dist(poly[0], poly[-1]) < tol:
        poly.pop()
    return poly


def sample_arc_mm(start, mid, end, steps=8):
    """Compute circle arc points through start, mid, end."""
    ax, ay = start
    bx, by = mid
    cx, cy = end
    d = 2.0 * (ax * (by - cy) + bx * (cy - ay) + cx * (ay - by))
    if abs(d) < 1e-6:
        return [start, end]
    ux = ((ax * ax + ay * ay) * (by - cy) + (bx * bx + by * by) * (cy - ay) + (cx * cx + cy * cy) * (ay - by)) / d
    uy = ((ax * ax + ay * ay) * (cx - bx) + (bx * bx + by * by) * (ax - cx) + (cx * cx + cy * cy) * (bx - ax)) / d
    r = math.hypot(ax - ux, ay - uy)
    a0 = math.atan2(ay - uy, ax - ux)
    am = math.atan2(by - uy, bx - ux)
    a1 = math.atan2(cy - uy, cx - ux)

    def norm_delta(s, e):
        da = e - s
        while da <= -math.pi:
            da += 2 * math.pi
        while da > math.pi:
            da -= 2 * math.pi
        return da

    d_mid = norm_delta(a0, am)
    d_end = norm_delta(a0, a1)
    # Choose sweep direction passing through mid
    if d_mid > 0 and d_end < 0:
        d_end += 2 * math.pi
    elif d_mid < 0 and d_end > 0:
        d_end -= 2 * math.pi
    pts = []
    for i in range(steps + 1):
        ang = a0 + d_end * (i / steps)
        pts.append((ux + r * math.cos(ang), uy + r * math.sin(ang)))
    return pts


def main():
    text = download_kicad_if_needed()
    print("Parsing KiCad S-expression (this takes ~2s)...")
    tree = parse_sexp(text)

    # 1. Extract Edge.Cuts outline
    edge_segs = []
    for node in find_children(tree, "gr_line"):
        layer = find_child(node, "layer")
        if layer and layer[1] == "Edge.Cuts":
            s = find_child(node, "start")
            e = find_child(node, "end")
            if s and e:
                edge_segs.append(((float(s[1]), float(s[2])), (float(e[1]), float(e[2]))))

    for node in find_children(tree, "gr_arc"):
        layer = find_child(node, "layer")
        if layer and layer[1] == "Edge.Cuts":
            s = find_child(node, "start")
            m = find_child(node, "mid")
            e = find_child(node, "end")
            if s and m and e:
                pts = sample_arc_mm((float(s[1]), float(s[2])), (float(m[1]), float(m[2])), (float(e[1]), float(e[2])), steps=6)
                for i in range(len(pts) - 1):
                    edge_segs.append((pts[i], pts[i + 1]))

    all_edge_pts = [p for seg in edge_segs for p in seg]
    min_x_mm = min(p[0] for p in all_edge_pts)
    max_x_mm = max(p[0] for p in all_edge_pts)
    min_y_mm = min(p[1] for p in all_edge_pts)
    max_y_mm = max(p[1] for p in all_edge_pts)
    cx_mm = (min_x_mm + max_x_mm) * 0.5
    cy_mm = (min_y_mm + max_y_mm) * 0.5
    w_mm = max_x_mm - min_x_mm
    h_mm = max_y_mm - min_y_mm

    def to_cm(xmm: float, ymm: float):
        return (round((xmm - cx_mm) * SCALE_CM_PER_MM, 4), round((ymm - cy_mm) * SCALE_CM_PER_MM, 4))

    poly_mm = stitch_outline(edge_segs)
    outline_cm = [list(to_cm(px, py)) for (px, py) in poly_mm]
    print(f"Edge.Cuts: {len(edge_segs)} segs -> {len(outline_cm)} polygon verts, {w_mm:.2f}x{h_mm:.2f} mm -> {w_mm*SCALE_CM_PER_MM:.2f}x{h_mm*SCALE_CM_PER_MM:.2f} cm")

    # 2. Build net ID -> name map, then extract copper trace segments & vias
    net_names = {0: ""}
    for node in find_children(tree, "net"):
        if len(node) >= 3:
            net_names[int(node[1])] = str(node[2])

    segments = []
    for node in find_children(tree, "segment"):
        s = find_child(node, "start")
        e = find_child(node, "end")
        w = find_child(node, "width")
        ly = find_child(node, "layer")
        nt = find_child(node, "net")
        if s and e and ly:
            x1, y1 = to_cm(float(s[1]), float(s[2]))
            x2, y2 = to_cm(float(e[1]), float(e[2]))
            net_id = int(nt[1]) if nt else 0
            segments.append({
                "x1": x1, "y1": y1, "x2": x2, "y2": y2,
                "w": round(float(w[1]) * SCALE_CM_PER_MM, 4) if w else 0.03,
                "layer": ly[1],
                "net": net_id,
                "net_name": net_names.get(net_id, ""),
            })

    vias = []
    for node in find_children(tree, "via"):
        at = find_child(node, "at")
        sz = find_child(node, "size")
        dr = find_child(node, "drill")
        nt = find_child(node, "net")
        if at:
            vx, vy = to_cm(float(at[1]), float(at[2]))
            vias.append({
                "x": vx, "y": vy,
                "size": round(float(sz[1]) * SCALE_CM_PER_MM, 4) if sz else 0.08,
                "drill": round(float(dr[1]) * SCALE_CM_PER_MM, 4) if dr else 0.04,
                "net": net_names.get(int(nt[1]), "") if nt else "",
            })

    # Collect segment endpoints per net for pad-rotation verification
    seg_pts_by_net = defaultdict(list)
    for seg in segments:
        nm = net_names.get(seg["net"], "")
        if nm:
            seg_pts_by_net[nm].append((seg["x1"], seg["y1"]))
            seg_pts_by_net[nm].append((seg["x2"], seg["y2"]))

    # 3. Extract all physical footprints
    components = []
    total_pins = 0
    matched_pads = 0
    checked_pads = 0

    for fp in find_children(tree, "footprint"):
        fp_name = str(fp[1]) if len(fp) > 1 else ""
        ref = ""
        val = ""
        for ft in find_children(fp, "fp_text"):
            if len(ft) >= 3 and ft[1] == "reference":
                ref = str(ft[2])
            elif len(ft) >= 3 and ft[1] == "value":
                val = str(ft[2])
        for prop in find_children(fp, "property"):
            if len(prop) >= 3 and prop[1] == "Reference":
                ref = str(prop[2])
            elif len(prop) >= 3 and prop[1] == "Value":
                val = str(prop[2])

        if not ref or ref.startswith("REF") or "logo" in fp_name.lower():
            continue

        # Clean known missing KiCad strings using BOM
        if ref in ("D1", "D2") and (val == "?" or not val):
            val = "1N5231B 5.1V"
        elif ref == "C25" and "unused" in val.lower():
            val = "10nF (DNP)"

        fx_mm, fy_mm, frot_deg = parse_xy_rot(find_child(fp, "at"))
        fx_cm, fy_cm = to_cm(fx_mm, fy_mm)
        rad = math.radians(frot_deg)
        ca, sa = math.cos(rad), math.sin(rad)

        pins = []
        seen_pad_keys = set()
        for pad in find_children(fp, "pad"):
            pnum = str(pad[1]) if len(pad) > 1 else ""
            pad_type = str(pad[2]) if len(pad) > 2 else "thru_hole"
            pad_shape = str(pad[3]) if len(pad) > 3 else "circle"
            px_l, py_l, pad_rot_deg = parse_xy_rot(find_child(pad, "at"))
            # KiCad PCB footprint rotation (CCW in Y-down screen space):
            px_w_mm = fx_mm + (px_l * ca + py_l * sa)
            py_w_mm = fy_mm + (-px_l * sa + py_l * ca)
            px_cm, py_cm = to_cm(px_w_mm, py_w_mm)
            nt_node = find_child(pad, "net")
            net_name = str(nt_node[2]) if (nt_node and len(nt_node) >= 3) else ""
            if not net_name and nt_node and len(nt_node) >= 2:
                net_name = net_names.get(int(nt_node[1]), "")

            sz_node = find_child(pad, "size")
            pw_cm = round(float(sz_node[1]) * SCALE_CM_PER_MM, 4) if sz_node else 0.16
            ph_cm = round(float(sz_node[2]) * SCALE_CM_PER_MM, 4) if (sz_node and len(sz_node) >= 3) else pw_cm

            dr_node = find_child(pad, "drill")
            if dr_node and len(dr_node) >= 4 and str(dr_node[1]) == "oval":
                drill_w_cm = round(float(dr_node[2]) * SCALE_CM_PER_MM, 4)
                drill_h_cm = round(float(dr_node[3]) * SCALE_CM_PER_MM, 4)
            elif dr_node and len(dr_node) >= 2:
                d_cm = round(float(dr_node[1]) * SCALE_CM_PER_MM, 4)
                drill_w_cm = d_cm
                drill_h_cm = d_cm
            else:
                drill_w_cm = 0.0
                drill_h_cm = 0.0

            # Deduplicate multi-hole mechanical ground lugs sharing same coordinate
            pkey = (pnum, round(px_cm, 2), round(py_cm, 2))
            if pkey in seen_pad_keys:
                continue
            seen_pad_keys.add(pkey)

            # Check trace endpoint match on connected non-ground pads
            if net_name and net_name not in ("/GND", "/VCC") and net_name in seg_pts_by_net:
                checked_pads += 1
                pts = seg_pts_by_net[net_name]
                min_d = min(math.hypot(px_cm - sx, py_cm - sy) for sx, sy in pts)
                if min_d < 0.06:
                    matched_pads += 1

            pins.append({
                "pin": pnum,
                "x_cm": px_cm,
                "y_cm": py_cm,
                "w_cm": pw_cm,
                "h_cm": ph_cm,
                "net": net_name,
                "pad_type": pad_type,
                "pad_shape": pad_shape,
                "pad_rot_deg": round(pad_rot_deg, 2),
                "drill_w_cm": drill_w_cm,
                "drill_h_cm": drill_h_cm,
            })

        # Compute centroid of pads (useful for off-center footprints like P1 72-pin edge slot or U6!)
        if pins:
            pcx = sum(p["x_cm"] for p in pins) / len(pins)
            pcy = sum(p["y_cm"] for p in pins) / len(pins)
        else:
            pcx, pcy = fx_cm, fy_cm

        cat = classify_component(ref, fp_name, val)
        res_ohm = parse_resistance_ohms(ref, val)

        components.append({
            "ref": ref,
            "value": val,
            "category": cat,
            "footprint": fp_name,
            "x_cm": fx_cm,
            "y_cm": fy_cm,
            "centroid_x_cm": round(pcx, 4),
            "centroid_y_cm": round(pcy, 4),
            "rot_deg": frot_deg,
            "resistance_ohms": res_ohm,
            "pins": pins,
        })
        total_pins += len(pins)

    components.sort(key=lambda c: c["ref"])

    print(f"Components: {len(components)}, Total Pins: {total_pins}")
    print(f"Segments: {len(segments)}, Vias: {len(vias)}")
    if checked_pads > 0:
        print(f"Pad->trace endpoint alignment: {matched_pads}/{checked_pads} ({100.0*matched_pads/checked_pads:.1f}%) within 0.06 cm")

    # Sanity assertions
    assert len(components) == 99, f"Expected 99 components, got {len(components)}"
    assert total_pins >= 450, f"Expected >= 450 pins, got {total_pins}"
    assert len(segments) >= 2500, f"Expected >= 2500 segments, got {len(segments)}"
    assert len(vias) >= 350, f"Expected >= 350 vias, got {len(vias)}"
    assert len(outline_cm) >= 8, f"Expected >= 8 outline verts, got {len(outline_cm)}"
    if checked_pads > 0:
        match_ratio = matched_pads / checked_pads
        assert match_ratio > 0.80, f"Low pad->trace alignment ({match_ratio:.2%})! Check KiCad rotation sign."

    # Check bounds
    bxmin = round((min_x_mm - cx_mm) * SCALE_CM_PER_MM, 4)
    bxmax = round((max_x_mm - cx_mm) * SCALE_CM_PER_MM, 4)
    bymin = round((min_y_mm - cy_mm) * SCALE_CM_PER_MM, 4)
    bymax = round((max_y_mm - cy_mm) * SCALE_CM_PER_MM, 4)

    out_data = {
        "name": "NES-001 (OpenTendo NES-CPU-07/11)",
        "source": KICAD_URL,
        "scale_cm_per_mm": SCALE_CM_PER_MM,
        "board_width_cm": round(w_mm * SCALE_CM_PER_MM, 4),
        "board_height_cm": round(h_mm * SCALE_CM_PER_MM, 4),
        "pcb_thickness_cm": PCB_THICKNESS_CM,
        "standoff_height_cm": STANDOFF_HEIGHT_CM,
        "bounds_cm": {"xmin": bxmin, "xmax": bxmax, "ymin": bymin, "ymax": bymax},
        "outline_cm": outline_cm,
        "components": components,
        "segments": segments,
        "vias": vias,
    }

    os.makedirs(os.path.dirname(OUT_ASSETS_JSON), exist_ok=True)
    os.makedirs(os.path.dirname(OUT_CONTENT_JSON), exist_ok=True)
    with open(OUT_ASSETS_JSON, "w", encoding="utf-8") as f:
        json.dump(out_data, f, separators=(",", ":"))
    shutil.copy2(OUT_ASSETS_JSON, OUT_CONTENT_JSON)

    print(f"Wrote {OUT_ASSETS_JSON} ({os.path.getsize(OUT_ASSETS_JSON)} bytes)")
    print(f"Copied to {OUT_CONTENT_JSON}")
    print("IMPORT OK!")


if __name__ == "__main__":
    main()
