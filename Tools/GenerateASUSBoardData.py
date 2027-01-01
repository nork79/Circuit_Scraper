"""
Generates complete authentic-style ATX modern gaming motherboard data for:
  ASUS ROG STRIX Z790-E GAMING WIFI (30.0 x 24.0 cm)
Writes identical JSON files to Assets/Data/ASUS_ROG_Z790.json and Content/Data/ASUS_ROG_Z790.json.

Coordinate convention matches NES_CPU_07.json:
  Camera sits on +Y looking toward -Y, so:
    -Y = top/rear edge of board (EPS8, VRM top heatsink, DIMM tops)
    +Y = bottom/front edge of board (M.2 #2, PCH, SATA, Audio)
    -X = left/rear I/O edge (integrated I/O armor, VRM, LAN, SIO, Audio)
    +X = right edge (ATX 24-pin, PC14 fault zone, SATA, USB)
"""

import json
import math
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_ASSETS = os.path.join(ROOT, "Assets", "Data", "ASUS_ROG_Z790.json")
OUT_CONTENT = os.path.join(ROOT, "Content", "Data", "ASUS_ROG_Z790.json")

W_CM = 30.0
H_CM = 24.0
XMIN, XMAX = -15.0, 15.0
YMIN, YMAX = -12.0, 12.0
PCB_THICK = 0.22
STANDOFF_H = 0.15


def round_pt(x, y):
    return [round(x, 4), round(y, 4)]


def make_outline():
    # Slightly chamfered modern ATX gaming PCB corners (0.45 cm bevel)
    c = 0.45
    return [
        round_pt(XMIN + c, YMIN),
        round_pt(XMAX - c, YMIN),
        round_pt(XMAX, YMIN + c),
        round_pt(XMAX, YMAX - c),
        round_pt(XMAX - c, YMAX),
        round_pt(XMIN + c, YMAX),
        round_pt(XMIN, YMAX - c),
        round_pt(XMIN, YMIN + c),
    ]


THT_CATS = {
    "asus_atx24", "asus_eps8", "asus_ddr5", "asus_pcie_x16",
    "asus_pcie_x1", "asus_sata", "asus_usb_header", "asus_solid_cap",
}


def add_comp(comps, ref, value, category, cx, cy, rot_deg=0.0, resistance_ohms=0.0, pins=None, footprint="ASUS_SMD"):
    if pins is None:
        pins = []
    is_tht = category in THT_CATS
    enriched_pins = []
    for p in pins:
        ep = dict(p)
        if is_tht:
            min_dim = min(float(ep.get("w_cm", 0.16)), float(ep.get("h_cm", 0.16)))
            drill_cm = round(min_dim * 0.5, 4)
            ep.setdefault("pad_type", "thru_hole")
            ep.setdefault("pad_shape", "rect" if str(ep.get("pin", "")) == "1" else "circle")
            ep.setdefault("pad_rot_deg", round(rot_deg, 2))
            ep.setdefault("drill_w_cm", drill_cm)
            ep.setdefault("drill_h_cm", drill_cm)
        else:
            ep.setdefault("pad_type", "smd")
            ep.setdefault("pad_shape", "rect")
            ep.setdefault("pad_rot_deg", round(rot_deg, 2))
            ep.setdefault("drill_w_cm", 0.0)
            ep.setdefault("drill_h_cm", 0.0)
        enriched_pins.append(ep)
    comps.append({
        "ref": ref,
        "value": value,
        "category": category,
        "footprint": footprint,
        "x_cm": round(cx, 4),
        "y_cm": round(cy, 4),
        "centroid_x_cm": round(cx, 4),
        "centroid_y_cm": round(cy, 4),
        "rot_deg": round(rot_deg, 2),
        "use_json_rot": True,
        "resistance_ohms": float(resistance_ohms),
        "pins": enriched_pins,
    })


def rot_offset(dx, dy, rot_deg):
    rad = math.radians(rot_deg)
    ca, sa = math.cos(rad), math.sin(rad)
    return dx * ca - dy * sa, dx * sa + dy * ca


def two_pin(cx, cy, half_span, net_a, net_b, rot_deg=0.0, pw=0.18, ph=0.18):
    dx1, dy1 = rot_offset(-half_span, 0.0, rot_deg)
    dx2, dy2 = rot_offset(half_span, 0.0, rot_deg)
    return [
        {"pin": "1", "x_cm": round(cx + dx1, 4), "y_cm": round(cy + dy1, 4), "w_cm": pw, "h_cm": ph, "net": net_a},
        {"pin": "2", "x_cm": round(cx + dx2, 4), "y_cm": round(cy + dy2, 4), "w_cm": pw, "h_cm": ph, "net": net_b},
    ]


def soic8_pins(cx, cy, nets, rot_deg=0.0):
    pins = []
    pitch = 0.25
    row_half = 0.56
    for i in range(4):
        ox = (i - 1.5) * pitch
        dx, dy = rot_offset(ox, -row_half, rot_deg)
        pins.append({"pin": str(i + 1), "x_cm": round(cx + dx, 4), "y_cm": round(cy + dy, 4), "w_cm": 0.14, "h_cm": 0.22, "net": nets[i]})
    for i in range(4):
        ox = (1.5 - i) * pitch
        dx, dy = rot_offset(ox, row_half, rot_deg)
        pins.append({"pin": str(i + 5), "x_cm": round(cx + dx, 4), "y_cm": round(cy + dy, 4), "w_cm": 0.14, "h_cm": 0.22, "net": nets[i + 4]})
    return pins


def qfp_pins(cx, cy, per_side, half_body, nets, rot_deg=0.0):
    pins = []
    idx = 1
    span = half_body * 1.65
    for s in range(4):
        for k in range(per_side):
            t = (k / max(1, per_side - 1)) - 0.5
            pos = t * span
            if s == 0:
                lx, ly = pos, -half_body - 0.16
            elif s == 1:
                lx, ly = half_body + 0.16, pos
            elif s == 2:
                lx, ly = -pos, half_body + 0.16
            else:
                lx, ly = -half_body - 0.16, -pos
            dx, dy = rot_offset(lx, ly, rot_deg)
            net = nets[(idx - 1) % len(nets)]
            pins.append({"pin": str(idx), "x_cm": round(cx + dx, 4), "y_cm": round(cy + dy, 4), "w_cm": 0.10, "h_cm": 0.10, "net": net})
            idx += 1
    return pins


def generate():
    comps = []
    vias = []
    segs = []

    def add_via(x, y, net, size=0.09, drill=0.045):
        if XMIN + 0.3 < x < XMAX - 0.3 and YMIN + 0.3 < y < YMAX - 0.3:
            vias.append({"x": round(x, 4), "y": round(y, 4), "size": size, "drill": drill, "net": net})

    def add_seg(x1, y1, x2, y2, w=0.045, layer="F.Cu", net_name=""):
        segs.append({
            "x1": round(x1, 4), "y1": round(y1, 4),
            "x2": round(x2, 4), "y2": round(y2, 4),
            "w": w, "layer": layer, "net_name": net_name
        })

    def add_polyline(pts, w=0.05, layer="F.Cu", net_name=""):
        for i in range(len(pts) - 1):
            add_seg(pts[i][0], pts[i][1], pts[i + 1][0], pts[i + 1][1], w=w, layer=layer, net_name=net_name)

    # 1. Rear I/O Armor + Left VRM Heatsink Shroud
    add_comp(comps, "J_IO", "ROG I/O ARMOR", "asus_vrm_io", -12.3, -5.8, 0.0, 0.0, [
        {"pin": "1", "x_cm": -12.3, "y_cm": -10.0, "w_cm": 0.5, "h_cm": 0.5, "net": "GND"},
        {"pin": "2", "x_cm": -12.3, "y_cm": -1.6, "w_cm": 0.5, "h_cm": 0.5, "net": "GND"},
    ], footprint="ROG_IO_Shroud")

    # 2. EPS 8-Pin CPU Power
    eps_pins = []
    for col in range(4):
        ox = -0.9 + col * 0.60
        eps_pins.append({"pin": str(col + 1), "x_cm": round(-10.5 + ox, 4), "y_cm": -11.05, "w_cm": 0.24, "h_cm": 0.24, "net": "GND"})
        eps_pins.append({"pin": str(col + 5), "x_cm": round(-10.5 + ox, 4), "y_cm": -10.55, "w_cm": 0.24, "h_cm": 0.24, "net": "+12V_ATX"})
    add_comp(comps, "J_EPS1", "EPS12V 8P", "asus_eps8", -10.5, -10.8, 0.0, 0.0, eps_pins, "EPS_2x4")

    # 3. Top VRM Heatsink
    add_comp(comps, "HS_VRM_TOP", "VRM HEATSINK", "asus_vrm_top", -3.8, -10.55, 0.0, 0.0, [
        {"pin": "1", "x_cm": -7.8, "y_cm": -10.55, "w_cm": 0.4, "h_cm": 0.4, "net": "GND"},
        {"pin": "2", "x_cm": 0.2, "y_cm": -10.55, "w_cm": 0.4, "h_cm": 0.4, "net": "GND"},
    ], "ROG_VRM_Top")

    # 4. LGA1700 CPU Socket (centered at Y = -2.65 for clean clearance from PC1..PC5 and M2_1)
    cpu_pins = [
        {"pin": "1", "x_cm": -5.6, "y_cm": -5.05, "w_cm": 0.28, "h_cm": 0.28, "net": "VCORE"},
        {"pin": "2", "x_cm": -3.0, "y_cm": -5.05, "w_cm": 0.28, "h_cm": 0.28, "net": "VCORE"},
        {"pin": "3", "x_cm": -0.4, "y_cm": -5.05, "w_cm": 0.28, "h_cm": 0.28, "net": "VCCSA"},
        {"pin": "4", "x_cm": -5.6, "y_cm": -2.65, "w_cm": 0.28, "h_cm": 0.28, "net": "GND"},
        {"pin": "5", "x_cm": -0.4, "y_cm": -2.65, "w_cm": 0.28, "h_cm": 0.28, "net": "+1V1_VDDQ"},
        {"pin": "6", "x_cm": -5.6, "y_cm": -0.25, "w_cm": 0.28, "h_cm": 0.28, "net": "GND"},
        {"pin": "7", "x_cm": -3.0, "y_cm": -0.25, "w_cm": 0.28, "h_cm": 0.28, "net": "CLK_100M_BCLK"},
        {"pin": "8", "x_cm": -0.4, "y_cm": -0.25, "w_cm": 0.28, "h_cm": 0.28, "net": "PWR_OK"},
    ]
    add_comp(comps, "CPU1", "LGA1700", "asus_lga1700", -3.0, -2.65, 0.0, 0.0, cpu_pins, "LGA1700")

    # 5. 12-Phase VRM (6 top + 6 left)
    for i in range(6):
        px = -7.2 + i * 1.32
        add_comp(comps, f"PQ{i+1}", "MP86992 DrMOS", "asus_drmos", px, -9.10, 0.0, 0.0, [
            {"pin": "1", "x_cm": round(px - 0.26, 4), "y_cm": -9.33, "w_cm": 0.16, "h_cm": 0.16, "net": "+12V_ATX"},
            {"pin": "2", "x_cm": round(px + 0.26, 4), "y_cm": -9.33, "w_cm": 0.16, "h_cm": 0.16, "net": "GND"},
            {"pin": "3", "x_cm": round(px, 4), "y_cm": -8.85, "w_cm": 0.18, "h_cm": 0.16, "net": "PWM_SW_PH1" if i == 0 else "VCORE"},
        ])
        sw_net = "PWM_SW_PH1" if i == 0 else "VCORE"
        add_comp(comps, f"PL{i+1}", "0.22uH R22", "asus_choke", px, -7.90, 90.0, 0.05,
                 two_pin(px, -7.90, 0.45, sw_net, "VCORE", 90.0, 0.24, 0.30))

    for i in range(6):
        py = -5.8 + i * 1.12
        add_comp(comps, f"PQ{i+7}", "MP86992 DrMOS", "asus_drmos", -9.55, py, 90.0, 0.0, [
            {"pin": "1", "x_cm": -9.78, "y_cm": round(py - 0.24, 4), "w_cm": 0.16, "h_cm": 0.16, "net": "+12V_ATX"},
            {"pin": "2", "x_cm": -9.78, "y_cm": round(py + 0.24, 4), "w_cm": 0.16, "h_cm": 0.16, "net": "GND"},
            {"pin": "3", "x_cm": -9.30, "y_cm": round(py, 4), "w_cm": 0.16, "h_cm": 0.18, "net": "VCORE"},
        ])
        add_comp(comps, f"PL{i+7}", "0.22uH R22", "asus_choke", -8.10, py, 0.0, 0.05,
                 two_pin(-8.10, py, 0.45, "VCORE", "VCORE", 0.0, 0.30, 0.24))

    # VRM Solid Polymer Bulk Caps PC1..PC9
    vrm_cap_coords = [
        (-7.4, -6.70), (-5.8, -6.70), (-4.2, -6.70), (-2.6, -6.70), (-1.0, -6.70),
        (-7.1, -5.2), (-7.1, -3.9), (-7.1, -2.6), (-7.1, -1.3),
    ]
    for idx, (cx, cy) in enumerate(vrm_cap_coords, start=1):
        net_p = "+12V_ATX" if idx <= 5 else "VCORE"
        add_comp(comps, f"PC{idx}", "560uF 6.3V", "asus_solid_cap", cx, cy, 0.0, 0.0,
                 two_pin(cx, cy, 0.20, net_p, "GND", 0.0, 0.16, 0.16))

    # PWM Controller PU1 (ASP2100R)
    pu1_nets = ["+5V_MAIN", "GND", "PWM_SW_PH1", "VCORE", "VCCSA", "PWR_OK", "EN_VRM", "SDA_VRM",
                "SCL_VRM", "GND", "+3V3_MAIN", "PWM_SW_PH1", "VCORE", "GND", "+12V_ATX", "PS_ON#"]
    add_comp(comps, "PU1", "ASP2100R PWM", "asus_ic_qfp", 1.4, -9.8, 0.0, 0.0,
             qfp_pins(1.4, -9.8, 4, 0.72, pu1_nets))

    # 6. DDR5 DIMM Slots & DDR5 Buck Power
    dimm_xs = [3.6, 5.1, 6.6, 8.1]
    dimm_names = ["DIMM_A1", "DIMM_A2", "DIMM_B1", "DIMM_B2"]
    for idx, (dx, dname) in enumerate(zip(dimm_xs, dimm_names)):
        dpins = []
        for k in range(8):
            py = -8.4 + k * 1.32
            net_d = "+1V1_VDDQ" if k in (1, 5) else ("+5V_MAIN" if k == 2 else ("GND" if k in (0, 4, 7) else "DDR5_DQ0"))
            dpins.append({"pin": str(k + 1), "x_cm": round(dx, 4), "y_cm": round(py, 4), "w_cm": 0.20, "h_cm": 0.24, "net": net_d})
        add_comp(comps, dname, "DDR5-7800", "asus_ddr5", dx, -3.8, 0.0, 0.0, dpins, "DDR5_288P")

    add_comp(comps, "PL13", "1.0uH R10", "asus_choke", 5.8, -10.7, 0.0, 0.05,
             two_pin(5.8, -10.7, 0.45, "+5V_MAIN", "+1V1_VDDQ", 0.0, 0.28, 0.24))
    add_comp(comps, "PC10", "560uF 6.3V", "asus_solid_cap", 4.1, -10.7, 0.0, 0.0,
             two_pin(4.1, -10.7, 0.20, "+1V1_VDDQ", "GND", 0.0, 0.16, 0.16))
    add_comp(comps, "PC11", "560uF 6.3V", "asus_solid_cap", 7.5, -10.7, 0.0, 0.0,
             two_pin(7.5, -10.7, 0.20, "+1V1_VDDQ", "GND", 0.0, 0.16, 0.16))

    # 7. ATX 24-Pin Header & Right-Edge Power/Fault Zone
    atx_nets_l = ["+3V3_MAIN", "+3V3_MAIN", "GND", "+5V_MAIN", "GND", "+5V_MAIN", "GND", "PWR_OK", "+5V_SB", "+12V_ATX", "+12V_ATX", "+3V3_MAIN"]
    atx_nets_r = ["+3V3_MAIN", "-12V_NC", "GND", "PS_ON#", "GND", "GND", "GND", "RSVD", "+5V_MAIN", "+5V_MAIN", "+5V_MAIN", "GND"]
    atx_pins = []
    for r in range(12):
        py = -6.05 + r * 0.74
        atx_pins.append({"pin": str(r + 1), "x_cm": 12.84, "y_cm": round(py, 4), "w_cm": 0.22, "h_cm": 0.24, "net": atx_nets_l[r]})
        atx_pins.append({"pin": str(r + 13), "x_cm": 13.56, "y_cm": round(py, 4), "w_cm": 0.22, "h_cm": 0.24, "net": atx_nets_r[r]})
    add_comp(comps, "J_ATX24", "ATX 24-PIN", "asus_atx24", 13.2, -2.0, 0.0, 0.0, atx_pins, "ATX24")

    # Polyfuses PF1 & PF2
    add_comp(comps, "PF1", "10A FUSE", "asus_smd_fuse", 10.6, -4.2, 0.0, 0.02,
             two_pin(10.6, -4.2, 0.34, "+12V_ATX", "+12V_ATX", 0.0, 0.20, 0.26))
    add_comp(comps, "PF2", "5A FUSE", "asus_smd_fuse", 10.6, -2.5, 0.0, 0.02,
             two_pin(10.6, -2.5, 0.34, "+5V_MAIN", "+5V_MAIN", 0.0, 0.20, 0.26))

    # Standby LDO PU3 (+5V_SB -> +3V3_SB)
    add_comp(comps, "PU3", "NCT3947S 3V3SB", "asus_ic_soic8", 10.6, 0.2, 0.0, 0.0,
             soic8_pins(10.6, 0.2, ["+5V_SB", "GND", "+3V3_SB", "PWR_OK", "PS_ON#", "+3V3_SB", "+5V_SB", "GND"]))

    # PRIMARY FAULT: PC14 (560uF 6.3V Solid Polymer Cap shorted +3V3_MAIN -> GND)
    add_comp(comps, "PC14", "560uF 6.3V", "asus_solid_cap", 10.8, 2.2, 0.0, 0.0,
             two_pin(10.8, 2.2, 0.22, "+3V3_MAIN", "GND", 0.0, 0.18, 0.18))
    add_comp(comps, "PC12", "560uF 6.3V", "asus_solid_cap", 10.6, -6.2, 0.0, 0.0,
             two_pin(10.6, -6.2, 0.20, "+12V_ATX", "GND", 0.0, 0.16, 0.16))
    add_comp(comps, "PC13", "560uF 6.3V", "asus_solid_cap", 10.6, -1.2, 0.0, 0.0,
             two_pin(10.6, -1.2, 0.20, "+5V_MAIN", "GND", 0.0, 0.16, 0.16))
    add_comp(comps, "PC15", "560uF 6.3V", "asus_solid_cap", 10.6, 3.8, 0.0, 0.0,
             two_pin(10.6, 3.8, 0.20, "+3V3_SB", "GND", 0.0, 0.16, 0.16))

    # USB & Fan Headers
    add_comp(comps, "J_USBC", "USB 3.2 20G", "asus_usb_header", 13.4, 4.2, 90.0, 0.0, [
        {"pin": "1", "x_cm": 13.4, "y_cm": 3.7, "w_cm": 0.16, "h_cm": 0.16, "net": "+5V_MAIN"},
        {"pin": "2", "x_cm": 13.4, "y_cm": 4.2, "w_cm": 0.16, "h_cm": 0.16, "net": "GND"},
        {"pin": "3", "x_cm": 13.4, "y_cm": 4.7, "w_cm": 0.16, "h_cm": 0.16, "net": "+3V3_MAIN"},
    ])
    add_comp(comps, "J_USB3", "USB 3.2 HDR", "asus_usb_header", 13.4, 6.2, 90.0, 0.0, [
        {"pin": "1", "x_cm": 13.4, "y_cm": 5.7, "w_cm": 0.16, "h_cm": 0.16, "net": "+5V_MAIN"},
        {"pin": "2", "x_cm": 13.4, "y_cm": 6.2, "w_cm": 0.16, "h_cm": 0.16, "net": "GND"},
        {"pin": "3", "x_cm": 13.4, "y_cm": 6.7, "w_cm": 0.16, "h_cm": 0.16, "net": "+3V3_SB"},
    ])
    add_comp(comps, "CPU_FAN1", "CPU_FAN 4P", "asus_usb_header", 10.6, -9.8, 0.0, 0.0, [
        {"pin": "1", "x_cm": 10.2, "y_cm": -9.8, "w_cm": 0.16, "h_cm": 0.16, "net": "GND"},
        {"pin": "2", "x_cm": 10.6, "y_cm": -9.8, "w_cm": 0.16, "h_cm": 0.16, "net": "+12V_ATX"},
        {"pin": "3", "x_cm": 11.0, "y_cm": -9.8, "w_cm": 0.16, "h_cm": 0.16, "net": "PWM_SW_PH1"},
    ])
    add_comp(comps, "AIO_PUMP", "AIO_PUMP 4P", "asus_usb_header", 10.6, -8.3, 0.0, 0.0, [
        {"pin": "1", "x_cm": 10.2, "y_cm": -8.3, "w_cm": 0.16, "h_cm": 0.16, "net": "GND"},
        {"pin": "2", "x_cm": 10.6, "y_cm": -8.3, "w_cm": 0.16, "h_cm": 0.16, "net": "+12V_ATX"},
        {"pin": "3", "x_cm": 11.0, "y_cm": -8.3, "w_cm": 0.16, "h_cm": 0.16, "net": "PWR_OK"},
    ])

    # 8. Exposed ENIG Test Pads
    test_pads = [
        ("TP_GND", "GND PAD", 12.2, 4.4, "GND"),
        ("TP_12V", "+12V TEST", 9.6, -5.8, "+12V_ATX"),
        ("TP_5VSB", "+5VSB TEST", 12.2, 0.2, "+5V_SB"),
        ("TP_3V3SB", "+3V3SB TEST", 12.2, 1.4, "+3V3_SB"),
        ("TP_3V3", "+3V3 TEST", 12.2, 2.8, "+3V3_MAIN"),
        ("TP_VCORE", "VCORE TEST", 0.7, -5.2, "VCORE"),
        ("TP_1V8", "+1V8 TEST", 9.3, 5.2, "+1V8_PCH"),
        ("TP_VBAT", "VBAT TEST", -4.8, 0.8, "VBAT_3V"),
    ]
    for ref, val, tx, ty, tnet in test_pads:
        add_comp(comps, ref, val, "asus_test_pad", tx, ty, 0.0, 0.0, [
            {"pin": "1", "x_cm": round(tx, 4), "y_cm": round(ty, 4), "w_cm": 0.45, "h_cm": 0.45, "net": tnet}
        ])

    # 9. Expansion Slots, M.2 Armor Heatsinks, CMOS Battery & Schottky Diode
    add_comp(comps, "M2_1", "M.2 PCIe 5.0", "asus_m2_heatsink", -3.4, 2.2, 0.0, 0.0, [
        {"pin": "1", "x_cm": -7.8, "y_cm": 2.2, "w_cm": 0.35, "h_cm": 0.35, "net": "GND"},
        {"pin": "2", "x_cm": 1.0, "y_cm": 2.2, "w_cm": 0.35, "h_cm": 0.35, "net": "+3V3_MAIN"},
    ])
    pcie_pins = []
    for k in range(10):
        px = -9.0 + k * 1.24
        net_p = "+12V_ATX" if k in (0, 1) else ("+3V3_MAIN" if k in (2, 3) else ("GND" if k in (4, 9) else "CLK_100M_BCLK"))
        pcie_pins.append({"pin": str(k + 1), "x_cm": round(px, 4), "y_cm": 4.6, "w_cm": 0.22, "h_cm": 0.22, "net": net_p})
    add_comp(comps, "PCIEX16_1", "PCIe 5.0 x16", "asus_pcie_x16", -3.4, 4.6, 0.0, 0.0, pcie_pins, "PCIe_x16")

    add_comp(comps, "PCIEX1_1", "PCIe 4.0 x1", "asus_pcie_x1", -6.8, 6.4, 0.0, 0.0, [
        {"pin": "1", "x_cm": -7.7, "y_cm": 6.4, "w_cm": 0.20, "h_cm": 0.20, "net": "+12V_ATX"},
        {"pin": "2", "x_cm": -6.8, "y_cm": 6.4, "w_cm": 0.20, "h_cm": 0.20, "net": "+3V3_MAIN"},
        {"pin": "3", "x_cm": -5.9, "y_cm": 6.4, "w_cm": 0.20, "h_cm": 0.20, "net": "GND"},
    ])
    add_comp(comps, "M2_2", "M.2 PCIe 4.0", "asus_m2_heatsink", -3.4, 8.6, 0.0, 0.0, [
        {"pin": "1", "x_cm": -7.8, "y_cm": 8.6, "w_cm": 0.35, "h_cm": 0.35, "net": "GND"},
        {"pin": "2", "x_cm": 1.0, "y_cm": 8.6, "w_cm": 0.35, "h_cm": 0.35, "net": "+3V3_MAIN"},
    ])

    add_comp(comps, "BAT1", "CR2032 3V", "asus_cmos_bat", 1.8, 6.2, 0.0, 0.0, [
        {"pin": "1", "x_cm": 1.8, "y_cm": 5.3, "w_cm": 0.28, "h_cm": 0.28, "net": "VBAT_3V"},
        {"pin": "2", "x_cm": 1.8, "y_cm": 7.1, "w_cm": 0.28, "h_cm": 0.28, "net": "GND"},
    ])
    add_comp(comps, "PD1", "BAT54C SCHOTTKY", "asus_smd_resistor", 1.8, 4.4, 0.0, 0.0,
             two_pin(1.8, 4.4, 0.26, "VBAT_3V", "RTC_VCC", 0.0, 0.16, 0.16))

    # 10. Z790 Chipset Armor, BIOS, Buck Reg, Crystals, SATA, LAN, SIO, Audio
    add_comp(comps, "HS_PCH", "INTEL Z790", "asus_pch_armor", 7.4, 8.2, 0.0, 0.0, [
        {"pin": "1", "x_cm": 5.2, "y_cm": 6.4, "w_cm": 0.4, "h_cm": 0.4, "net": "GND"},
        {"pin": "2", "x_cm": 9.6, "y_cm": 6.4, "w_cm": 0.4, "h_cm": 0.4, "net": "GND"},
        {"pin": "3", "x_cm": 7.4, "y_cm": 10.0, "w_cm": 0.4, "h_cm": 0.4, "net": "+1V8_PCH"},
    ])
    add_comp(comps, "U_PCH", "Z790 PCH DIE", "asus_ic_qfp", 5.8, 4.4, 0.0, 0.0,
             qfp_pins(5.8, 4.4, 3, 0.65, ["+1V8_PCH", "+3V3_MAIN", "GND", "CLK_24M_PCH", "RTC_VCC", "CLK_32K_RTC", "CLK_100M_BCLK", "SPI_CLK", "PWR_OK", "PS_ON#", "+3V3_SB", "GND"]))
    add_comp(comps, "U_BIOS", "W25Q256 SPI", "asus_ic_soic8", 3.4, 9.6, 0.0, 0.0,
             soic8_pins(3.4, 9.6, ["+3V3_SB", "SPI_CLK", "GND", "SPI_CLK", "GND", "RTC_VCC", "+1V8_PCH", "+3V3_SB"]))
    add_comp(comps, "U_BUCK1", "1V8_PCH BUCK", "asus_ic_soic8", 8.2, 4.2, 0.0, 0.0,
             soic8_pins(8.2, 4.2, ["+3V3_MAIN", "GND", "+1V8_PCH", "PWR_OK", "GND", "+1V8_PCH", "+3V3_MAIN", "GND"]))

    # Crystals
    add_comp(comps, "Y1", "24MHz XTAL", "asus_crystal_smd", 4.1, 7.6, 0.0, 0.0,
             two_pin(4.1, 7.6, 0.22, "CLK_24M_PCH", "GND"))
    add_comp(comps, "Y2", "32.768kHz RTC", "asus_crystal_smd", 3.4, 6.2, 90.0, 0.0,
             two_pin(3.4, 6.2, 0.22, "CLK_32K_RTC", "GND", 90.0))
    add_comp(comps, "Y3", "25MHz LAN", "asus_crystal_smd", -10.8, 2.2, 90.0, 0.0,
             two_pin(-10.8, 2.2, 0.22, "CLK_25M_LAN", "GND", 90.0))

    # SATA Ports
    for i, sy in enumerate((8.3, 10.2), start=1):
        add_comp(comps, f"J_SATA{i}", "SATA 6Gb/s", "asus_sata", 13.3, sy, 0.0, 0.0, [
            {"pin": "1", "x_cm": 13.3, "y_cm": round(sy - 0.5, 4), "w_cm": 0.18, "h_cm": 0.18, "net": "GND"},
            {"pin": "2", "x_cm": 13.3, "y_cm": round(sy, 4), "w_cm": 0.18, "h_cm": 0.18, "net": "+3V3_MAIN"},
            {"pin": "3", "x_cm": 13.3, "y_cm": round(sy + 0.5, 4), "w_cm": 0.18, "h_cm": 0.18, "net": "GND"},
        ])

    # LAN / Super-I/O / SupremeFX Audio
    add_comp(comps, "U_LAN", "Intel I226-V", "asus_ic_qfp", -12.4, 2.2, 0.0, 0.0,
             qfp_pins(-12.4, 2.2, 3, 0.65, ["+3V3_MAIN", "GND", "CLK_25M_LAN", "+1V8_PCH", "GND", "+3V3_SB"]))
    add_comp(comps, "U_SIO", "NCT6798D SIO", "asus_ic_qfp", -11.4, 5.8, 0.0, 0.0,
             qfp_pins(-11.4, 5.8, 4, 0.72, ["+3V3_SB", "GND", "PS_ON#", "PWR_OK", "+5V_SB", "RTC_VCC", "VBAT_3V", "CLK_32K_RTC", "GND", "+3V3_MAIN", "SPI_CLK", "GND", "SDA_VRM", "SCL_VRM", "+1V8_PCH", "GND"]))
    add_comp(comps, "U_AUD", "ALC4080 FX", "asus_ic_qfp", -12.4, 9.2, 0.0, 0.0,
             qfp_pins(-12.4, 9.2, 3, 0.65, ["+5V_MAIN", "GND", "+3V3_MAIN", "AUDIO_L", "AUDIO_R", "GND"]))

    for idx, (ax, ay) in enumerate([(-10.4, 8.6), (-10.4, 9.8), (-9.2, 8.6), (-9.2, 9.8)], start=20):
        add_comp(comps, f"PC{idx}", "100uF AUDIO", "asus_solid_cap", ax, ay, 0.0, 0.0,
                 two_pin(ax, ay, 0.18, "AUDIO_L" if idx % 2 == 0 else "+5V_MAIN", "GND", 0.0, 0.14, 0.14))

    # 11. Precision SMD Resistors PR1..PR24
    resistor_specs = [
        ("PR1", "10K", 10000.0, 9.2, -3.4, "+3V3_MAIN", "PS_ON#"),
        ("PR2", "4.7K", 4700.0, 9.2, -2.8, "+3V3_SB", "SDA_VRM"),
        ("PR3", "4.7K", 4700.0, 9.2, -2.2, "+3V3_SB", "SCL_VRM"),
        ("PR4", "1K", 1000.0, 9.2, -1.6, "+5V_MAIN", "PWR_OK"),
        ("PR5", "100", 100.0, 9.2, -1.0, "CLK_100M_BCLK", "GND"),
        ("PR6", "510", 510.0, 9.2, -0.4, "+3V3_MAIN", "EN_VRM"),
        ("PR7", "2.2K", 2200.0, 9.2, 0.2, "+5V_SB", "EN_VRM"),
        ("PR8", "220", 220.0, 9.2, 0.8, "AUDIO_L", "GND"),
        ("PR9", "220", 220.0, 9.2, 1.4, "AUDIO_R", "GND"),
        ("PR10", "10K", 10000.0, 9.2, 2.0, "+1V8_PCH", "SPI_CLK"),
        ("PR11", "1K", 1000.0, 9.2, 2.6, "RTC_VCC", "VBAT_3V"),
        ("PR12", "100K", 100000.0, 2.2, -10.8, "VCORE", "GND"),
        ("PR13", "49.9", 49.9, 2.2, -10.1, "DDR5_DQ0", "GND"),
        ("PR14", "10K", 10000.0, 2.2, -9.4, "+3V3_MAIN", "SDA_VRM"),
        ("PR15", "10K", 10000.0, 2.2, -8.7, "+3V3_MAIN", "SCL_VRM"),
        ("PR16", "2.2K", 2200.0, 2.2, -8.0, "+1V1_VDDQ", "DDR5_DQ0"),
        ("PR17", "100", 100.0, 0.4, 2.8, "CLK_24M_PCH", "GND"),
        ("PR18", "100", 100.0, 0.4, 3.4, "CLK_25M_LAN", "GND"),
        ("PR19", "10K", 10000.0, -9.2, 1.2, "+3V3_SB", "PS_ON#"),
        ("PR20", "4.7K", 4700.0, -9.2, 1.8, "+3V3_MAIN", "PWR_OK"),
        ("PR21", "1K", 1000.0, -9.2, 2.4, "+5V_MAIN", "AUDIO_R"),
        ("PR22", "100", 100.0, -9.2, 3.0, "CLK_32K_RTC", "GND"),
        ("PR23", "10K", 10000.0, 3.4, 10.7, "+3V3_SB", "SPI_CLK"),
        ("PR24", "100", 100.0, 4.6, 10.7, "+1V8_PCH", "GND"),
    ]
    for ref, val, ohms, rx, ry, na, nb in resistor_specs:
        add_comp(comps, ref, val, "asus_smd_resistor", rx, ry, 0.0, ohms,
                 two_pin(rx, ry, 0.22, na, nb, 0.0, 0.14, 0.14))

    # 12. Dense MLCC SMD Capacitors CC1..CC28
    cc_coords = [
        (11.6, -5.0, "+12V_ATX"), (11.6, -4.4, "+12V_ATX"), (11.6, -3.4, "+5V_MAIN"), (11.6, -2.8, "+5V_MAIN"),
        (11.6, -1.8, "+5V_SB"), (11.6, -1.2, "+5V_SB"), (11.6, 0.8, "+3V3_SB"), (11.6, 2.2, "+3V3_MAIN"),
        (11.6, 2.8, "+3V3_MAIN"), (11.6, 3.4, "+3V3_MAIN"), (2.6, -6.2, "+1V1_VDDQ"), (2.6, -5.4, "+1V1_VDDQ"),
        (2.6, -4.6, "+1V1_VDDQ"), (2.6, -3.8, "+1V1_VDDQ"), (2.6, -3.0, "+1V1_VDDQ"), (2.6, -2.2, "+1V1_VDDQ"),
        (0.6, -3.6, "VCORE"), (0.6, -2.8, "VCORE"), (0.6, -2.0, "VCORE"), (0.6, -1.2, "VCORE"),
        (-10.8, 3.8, "+3V3_MAIN"), (-10.8, 4.4, "+3V3_SB"), (-10.8, 7.2, "+5V_MAIN"), (-10.8, 7.8, "+3V3_MAIN"),
        (4.8, 6.2, "+1V8_PCH"), (4.8, 7.0, "+3V3_MAIN"), (6.8, 4.4, "+1V8_PCH"), (7.4, 4.4, "+3V3_MAIN"),
    ]
    for idx, (cx, cy, net_p) in enumerate(cc_coords, start=1):
        val = "10uF" if idx <= 10 else "100nF"
        add_comp(comps, f"CC{idx}", val, "asus_smd_cap", cx, cy, 0.0, 0.0,
                 two_pin(cx, cy, 0.16, net_p, "GND", 0.0, 0.12, 0.12))

    # 13. Realistic F.Cu & B.Cu Traces
    # Power distribution buses (wide traces)
    add_polyline([(12.84, 0.6), (11.6, 0.6), (10.6, -4.2), (10.6, -6.2), (9.6, -5.8), (1.4, -9.0), (-7.2, -9.0), (-9.8, -10.55)], 0.09, "F.Cu", "+12V_ATX")
    add_polyline([(12.84, -6.05), (12.2, -6.05), (12.2, 2.8), (10.8, 2.2), (9.2, 2.2)], 0.08, "F.Cu", "+3V3_MAIN")
    add_polyline([(10.8, 2.2), (10.8, 4.6), (5.8, 4.6), (-3.4, 4.6), (-12.4, 2.2)], 0.07, "B.Cu", "+3V3_MAIN")
    add_polyline([(12.84, -3.8), (11.2, -3.8), (10.6, -2.5), (10.6, -1.2), (1.4, -9.8)], 0.07, "B.Cu", "+5V_MAIN")
    add_polyline([(12.84, -0.1), (12.2, 0.2), (10.6, 0.2)], 0.07, "F.Cu", "+5V_SB")
    add_polyline([(10.6, 0.2), (10.6, 3.8), (12.2, 1.4)], 0.06, "F.Cu", "+3V3_SB")
    add_polyline([(-7.2, -7.45), (-3.0, -6.0), (-0.1, -5.2)], 0.11, "F.Cu", "VCORE")
    add_polyline([(-8.1, -5.8), (-8.1, -0.2), (-5.6, -1.2)], 0.10, "B.Cu", "VCORE")
    add_polyline([(5.8, -10.7), (4.1, -10.7), (3.6, -7.08), (8.1, -7.08)], 0.07, "F.Cu", "+1V1_VDDQ")
    add_polyline([(8.2, 4.2), (9.3, 5.2), (7.4, 10.0), (5.8, 4.4)], 0.06, "F.Cu", "+1V8_PCH")
    add_polyline([(1.8, 5.3), (1.8, 4.4), (5.8, 4.4)], 0.05, "F.Cu", "RTC_VCC")
    add_polyline([(1.8, 5.3), (-4.8, 0.8)], 0.05, "B.Cu", "VBAT_3V")

    # CPU <-> DDR5 parallel high-speed bus (F.Cu & B.Cu)
    for i in range(44):
        y0 = -6.8 + i * 0.13
        jog = 0.28 * ((i % 3) - 1)
        layer = "F.Cu" if i % 2 == 0 else "B.Cu"
        add_polyline([(0.1, y0), (1.0, y0), (1.5, y0 + jog), (3.4, y0 + jog)], 0.032, layer, "DDR5_DQ0")

    # CPU <-> PCIe Gen5 serpentine lanes
    for i in range(36):
        x0 = -6.8 + i * 0.21
        jog = 0.18 if i % 2 == 0 else -0.18
        add_polyline([(x0, -0.8), (x0, 0.2), (x0 + jog, 0.7), (x0 + jog, 1.7), (x0, 2.0)], 0.03, "F.Cu", "CLK_100M_BCLK")
        add_polyline([(x0, 2.7), (x0, 3.3), (x0 - jog, 3.7), (x0, 4.2)], 0.03, "B.Cu", "CLK_100M_BCLK")

    # CPU <-> PCH DMI lanes
    for i in range(20):
        y0 = -2.2 + i * 0.15
        add_polyline([(0.2, y0), (1.8, y0), (4.8, y0 + 5.2), (5.8, 4.4)], 0.032, "B.Cu", "CLK_24M_PCH")

    # Audio isolation split traces
    for i in range(12):
        add_seg(-10.2 - i * 0.18, 6.8, -10.2 - i * 0.18, 10.6, 0.03, "F.Cu", "AUDIO_L" if i % 2 == 0 else "AUDIO_R")

    # Dense extra F.Cu & B.Cu routing fans around PCH, ATX, SIO, LAN
    for i in range(60):
        a = (i / 60.0) * 2.0 * math.pi
        r1 = 1.1
        r2 = 2.6 + (i % 4) * 0.45
        cx, cy = 5.8, 4.4
        add_seg(cx + math.cos(a) * r1, cy + math.sin(a) * r1,
                cx + math.cos(a) * r2, cy + math.sin(a) * r2,
                0.028, "F.Cu" if i % 2 == 0 else "B.Cu", "+1V8_PCH" if i % 3 == 0 else "SPI_CLK")

    for i in range(48):
        y = -5.6 + i * 0.18
        add_seg(9.8, y, 12.6, y, 0.026, "F.Cu" if i % 2 == 0 else "B.Cu", "+3V3_MAIN" if i % 4 == 0 else "GND")

    # 14. Ground stitching & power plane vias (~280+ vias)
    via_nets = ["GND", "GND", "GND", "+3V3_MAIN", "+12V_ATX", "+5V_MAIN", "VCORE", "+1V8_PCH", "+1V1_VDDQ"]
    for gx in range(-13, 14, 2):
        for gy in range(-10, 11, 2):
            vx = float(gx) + 0.35 * math.sin(gy * 1.7)
            vy = float(gy) + 0.35 * math.cos(gx * 1.3)
            # Keep clear of CPU socket center
            if -5.8 < vx < -0.2 and -6.2 < vy < -1.0:
                continue
            net = via_nets[(abs(gx * 7 + gy * 13)) % len(via_nets)]
            add_via(vx, vy, net)
    # Dedicated probeable vias along the power rails & board perimeter stitching
    for i in range(18):
        add_via(-8.5 + i * 0.85, -9.2, "+12V_ATX", 0.11, 0.05)
        add_via(11.2, -5.0 + i * 0.55, "+3V3_MAIN" if i > 9 else "+5V_MAIN", 0.11, 0.05)
    for i in range(16):
        add_via(-6.5 + i * 0.45, -6.9, "VCORE", 0.10, 0.05)
    for i in range(20):
        add_via(-14.2, -10.0 + i * 1.05, "GND", 0.09, 0.045)
        add_via(14.2, -10.0 + i * 1.05, "GND", 0.09, 0.045)
    for i in range(16):
        add_via(-12.0 + i * 1.6, 11.2, "GND", 0.09, 0.045)
        add_via(-12.0 + i * 1.6, -11.3, "GND", 0.09, 0.045)

    # Sanity checks
    all_pins = [p for c in comps for p in c["pins"]]
    f_segs = [s for s in segs if s["layer"] == "F.Cu"]
    b_segs = [s for s in segs if s["layer"] == "B.Cu"]
    assert len(comps) >= 110, f"Expected >= 110 components, got {len(comps)}"
    assert len(all_pins) >= 350, f"Expected >= 350 pins, got {len(all_pins)}"
    assert len(vias) >= 220, f"Expected >= 220 vias, got {len(vias)}"
    assert len(f_segs) >= 200, f"Expected >= 200 F.Cu traces, got {len(f_segs)}"
    assert len(b_segs) >= 150, f"Expected >= 150 B.Cu traces, got {len(b_segs)}"
    for p in all_pins:
        assert XMIN <= p["x_cm"] <= XMAX and YMIN <= p["y_cm"] <= YMAX, f"Pin out of bounds: {p}"

    # Ensure primary fault PC14 is unambiguously present
    pc14 = next(c for c in comps if c["ref"] == "PC14")
    assert pc14["pins"][0]["net"] == "+3V3_MAIN" and pc14["pins"][1]["net"] == "GND"

    payload = {
        "name": "ASUS ROG STRIX Z790-E GAMING WIFI",
        "source": "Procedural ATX Specification (CircuitScraper)",
        "scale_cm_per_mm": 0.1,
        "board_width_cm": W_CM,
        "board_height_cm": H_CM,
        "pcb_thickness_cm": PCB_THICK,
        "standoff_height_cm": STANDOFF_H,
        "bounds_cm": {"xmin": XMIN, "xmax": XMAX, "ymin": YMIN, "ymax": YMAX},
        "outline_cm": make_outline(),
        "components": comps,
        "vias": vias,
        "segments": segs,
    }

    for out_path in (OUT_ASSETS, OUT_CONTENT):
        os.makedirs(os.path.dirname(out_path), exist_ok=True)
        with open(out_path, "w", encoding="utf-8") as f:
            json.dump(payload, f, separators=(",", ":"))
        print(f"Wrote {out_path} ({os.path.getsize(out_path):,} bytes)")

    print(
        f"Summary: {len(comps)} components, {len(all_pins)} pins, {len(vias)} vias, "
        f"{len(f_segs)} F.Cu traces, {len(b_segs)} B.Cu traces"
    )


if __name__ == "__main__":
    generate()
