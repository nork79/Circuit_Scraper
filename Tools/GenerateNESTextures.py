"""
Generates authentic high-resolution PBR textures for the complete NES-001 (OpenTendo NES-CPU-07/11)
motherboard directly from Assets/Data/NES_CPU_07.json using Pillow 13:
  - T_NES_PCB_BaseColor.png  (2048x2048) — emerald FR4, B.Cu/F.Cu real 2,644 traces, 387 vias, 607 pads, gold P1 edge fingers, crisp silkscreen
  - T_NES_PCB_Roughness.png  (2048x2048)
  - T_NES_PCB_Metallic.png   (2048x2048)
  - T_NES_PCB_Normal.png     (2048x2048, Sobel height-to-normal)
  - T_NES_DIP_Top.png        (512x512)
  - T_NES_CapHealthy.png     (512x512)
  - T_NES_CapFault.png       (512x512)
  - T_NES_RFBox.png          (1024x1024)
  - T_NES_ScorchMark.png     (512x512)
"""

import json
import math
import os
import random
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JSON_PATH = os.path.join(ROOT, "Assets", "Data", "NES_CPU_07.json")
OUT_DIR = os.path.join(ROOT, "Assets", "Textures", "NES")


def load_font(size: int, bold: bool = True):
    candidates = [
        r"C:\Windows\Fonts\consolab.ttf" if bold else r"C:\Windows\Fonts\consola.ttf",
        r"C:\Windows\Fonts\arialbd.ttf" if bold else r"C:\Windows\Fonts\arial.ttf",
        r"C:\Windows\Fonts\seguisb.ttf",
    ]
    for path in candidates:
        if os.path.exists(path):
            try:
                return ImageFont.truetype(path, size)
            except Exception:
                pass
    return ImageFont.load_default()


def height_to_normal(height_img: Image.Image, strength: float = 2.6) -> Image.Image:
    """Sobel tangent-space normal map from grayscale L image."""
    gray = height_img.convert("L")
    sx = gray.filter(ImageFilter.Kernel((3, 3), (-1, 0, 1, -2, 0, 2, -1, 0, 1), scale=1, offset=128))
    sy = gray.filter(ImageFilter.Kernel((3, 3), (-1, -2, -1, 0, 0, 0, 1, 2, 1), scale=1, offset=128))
    w, h = gray.size
    gx_px = sx.load()
    gy_px = sy.load()
    out = Image.new("RGB", (w, h), (128, 128, 255))
    o_px = out.load()
    inv_scale = strength / 128.0
    for y in range(h):
        for x in range(w):
            dx = (gx_px[x, y] - 128) * inv_scale
            dy = (gy_px[x, y] - 128) * inv_scale
            nx, ny, nz = -dx, dy, 1.0
            inv_len = 1.0 / math.sqrt(nx * nx + ny * ny + nz * nz)
            o_px[x, y] = (
                max(0, min(255, int((nx * inv_len * 0.5 + 0.5) * 255))),
                max(0, min(255, int((ny * inv_len * 0.5 + 0.5) * 255))),
                max(0, min(255, int((nz * inv_len * 0.5 + 0.5) * 255))),
            )
    return out


def build_pcb_maps(data: dict):
    W = H = 2048
    bounds = data["bounds_cm"]
    xmin, xmax = bounds["xmin"], bounds["xmax"]
    ymin, ymax = bounds["ymin"], bounds["ymax"]
    bw = xmax - xmin
    bh = ymax - ymin

    def to_px(x_cm: float, y_cm: float):
        px = (x_cm - xmin) / bw * (W - 1)
        py = (y_cm - ymin) / bh * (H - 1)
        return px, py

    def scale_px(cm: float) -> float:
        return cm / bw * W

    # Base classic 1985 Nintendo emerald-teal solder mask
    bc = Image.new("RGB", (W, H), (14, 72, 46))
    ro = Image.new("L", (W, H), 122)   # ~0.48 solder mask roughness
    me = Image.new("L", (W, H), 10)    # dielectric
    ht = Image.new("L", (W, H), 118)   # base substrate height

    dbc = ImageDraw.Draw(bc)
    dro = ImageDraw.Draw(ro)
    dme = ImageDraw.Draw(me)
    dht = ImageDraw.Draw(ht)

    # Subtle FR4 fiberglass cross-weave texture
    for i in range(0, W, 16):
        dbc.line([(i, 0), (i, H)], fill=(12, 66, 42), width=2)
        dbc.line([(0, i), (W, i)], fill=(16, 78, 50), width=2)
        dht.line([(i, 0), (i, H)], fill=113, width=2)
        dht.line([(0, i), (W, i)], fill=122, width=2)

    # Subtle ground-plane border pour inset inside the L-shaped outline
    poly_px = [to_px(x, y) for x, y in data["outline_cm"]]
    if len(poly_px) >= 3:
        dbc.polygon(poly_px, fill=(16, 82, 52), outline=(28, 118, 72))
        dro.polygon(poly_px, fill=104)

    # 1. Draw real B.Cu (bottom layer) traces slightly darker under solder mask
    for seg in data["segments"]:
        if seg["layer"] == "B.Cu":
            p1 = to_px(seg["x1"], seg["y1"])
            p2 = to_px(seg["x2"], seg["y2"])
            lw = max(2, int(round(scale_px(seg["w"]))))
            dbc.line([p1, p2], fill=(10, 56, 36), width=lw)

    # 2. Draw real F.Cu (top layer) copper traces under bright glossy green solder mask!
    for seg in data["segments"]:
        if seg["layer"] == "F.Cu":
            p1 = to_px(seg["x1"], seg["y1"])
            p2 = to_px(seg["x2"], seg["y2"])
            lw = max(2, int(round(scale_px(seg["w"]) * 1.15)))
            dbc.line([p1, p2], fill=(32, 128, 76), width=lw)
            dro.line([p1, p2], fill=72, width=lw)
            dht.line([p1, p2], fill=158, width=lw)

    # 3. Draw all 387 real vias (tinned metallic ring + dark drill hole)
    for via in data["vias"]:
        vx, vy = to_px(via["x"], via["y"])
        r_out = max(3, int(round(scale_px(via["size"]) * 0.6)))
        r_in = max(1, int(round(scale_px(via["drill"]) * 0.55)))
        dbc.ellipse([vx - r_out, vy - r_out, vx + r_out, vy + r_out], fill=(176, 184, 178))
        dro.ellipse([vx - r_out, vy - r_out, vx + r_out, vy + r_out], fill=58)
        dme.ellipse([vx - r_out, vy - r_out, vx + r_out, vy + r_out], fill=215)
        dht.ellipse([vx - r_out, vy - r_out, vx + r_out, vy + r_out], fill=172)
        dbc.ellipse([vx - r_in, vy - r_in, vx + r_in, vy + r_in], fill=(8, 12, 10))
        dro.ellipse([vx - r_in, vy - r_in, vx + r_in, vy + r_in], fill=235)
        dme.ellipse([vx - r_in, vy - r_in, vx + r_in, vy + r_in], fill=0)
        dht.ellipse([vx - r_in, vy - r_in, vx + r_in, vy + r_in], fill=60)

    # 4. Draw all 607 real component pads (ENIG gold on P1 cart edge fingers, HASL silver elsewhere)
    for comp in data["components"]:
        is_cart = (comp["ref"] == "P1")
        for pin in comp["pins"]:
            px, py = to_px(pin["x_cm"], pin["y_cm"])
            rw = max(4, int(round(scale_px(pin.get("w_cm", 0.16)) * 0.62)))
            rh = max(4, int(round(scale_px(pin.get("h_cm", 0.16)) * 0.62)))
            if is_cart:
                # Iconic individual ENIG gold cartridge connector edge fingers
                fg_w = max(2, int(round(scale_px(pin.get("w_cm", 0.16)) * 0.34)))
                fg_h = max(8, int(round(scale_px(pin.get("h_cm", 0.16)) * 0.48)))
                dbc.rectangle([px - fg_w, py - fg_h, px + fg_w, py + fg_h], fill=(226, 182, 58))
                dro.rectangle([px - fg_w, py - fg_h, px + fg_w, py + fg_h], fill=44)
                dme.rectangle([px - fg_w, py - fg_h, px + fg_w, py + fg_h], fill=248)
                dht.rectangle([px - fg_w, py - fg_h, px + fg_w, py + fg_h], fill=190)
            else:
                dbc.ellipse([px - rw, py - rh, px + rw, py + rh], fill=(198, 204, 198))
                dro.ellipse([px - rw, py - rh, px + rw, py + rh], fill=50)
                dme.ellipse([px - rw, py - rh, px + rw, py + rh], fill=235)
                dht.ellipse([px - rw, py - rh, px + rw, py + rh], fill=185)
                dr = max(2, int(min(rw, rh) * 0.42))
                dbc.ellipse([px - dr, py - dr, px + dr, py + dr], fill=(10, 14, 12))
                dro.ellipse([px - dr, py - dr, px + dr, py + dr], fill=220)
                dme.ellipse([px - dr, py - dr, px + dr, py + dr], fill=0)
                dht.ellipse([px - dr, py - dr, px + dr, py + dr], fill=65)

    # 5. Crisp white silkscreen outlines, component boxes & real designators
    f_lg = load_font(30, bold=True)
    f_md = load_font(20, bold=True)
    f_sm = load_font(15, bold=True)
    f_xs = load_font(12, bold=True)
    silk = (232, 236, 228)

    for comp in data["components"]:
        ref = comp["ref"]
        val = comp["value"]
        pins = comp["pins"]
        if not pins:
            continue
        xs = [to_px(p["x_cm"], p["y_cm"])[0] for p in pins]
        ys = [to_px(p["x_cm"], p["y_cm"])[1] for p in pins]
        bx0, bx1 = min(xs), max(xs)
        by0, by1 = min(ys), max(ys)
        cx, cy = (bx0 + bx1) * 0.5, (by0 + by1) * 0.5

        pad_m = 6
        if comp["category"].startswith("ic_dip") or comp["category"] in ("conn_rf_mod", "conn_exp48"):
            dbc.rectangle([bx0 - pad_m, by0 - pad_m, bx1 + pad_m, by1 + pad_m], outline=silk, width=3)
            dro.rectangle([bx0 - pad_m, by0 - pad_m, bx1 + pad_m, by1 + pad_m], fill=165)
            # Pin 1 dot indicator
            p1x, p1y = xs[0], ys[0]
            dbc.ellipse([p1x - 10, p1y - 10, p1x + 10, p1y + 10], outline=silk, width=2)
            label = f"{ref} {val}" if comp["category"].startswith("ic_dip") else ref
            tw = len(label) * 9
            dbc.text((cx - tw * 0.5, by0 - 24), label, fill=silk, font=f_sm)
        elif comp["category"] == "resistor":
            dbc.rectangle([bx0 - 4, by0 - 4, bx1 + 4, by1 + 4], outline=silk, width=2)
            dbc.text((cx - 12, by0 - 17), ref, fill=silk, font=f_xs)
        elif comp["category"] in ("cap_electrolytic", "cap_trimmer"):
            r = max(14, int(max(bx1 - bx0, by1 - by0) * 0.55))
            dbc.ellipse([cx - r, cy - r, cx + r, cy + r], outline=silk, width=2)
            lbl = f"{ref} +" if ref == "C1" else ref
            col = (255, 130, 50) if ref == "C1" else silk
            dbc.text((cx - 12, cy - r - 17), lbl, fill=col, font=f_xs)
        elif comp["category"] in ("resistor_array", "diode_array", "transistor", "crystal", "resonator", "inductor", "diode"):
            dbc.rectangle([bx0 - 5, by0 - 5, bx1 + 5, by1 + 5], outline=silk, width=2)
            dbc.text((cx - 14, by0 - 17), ref, fill=silk, font=f_xs)
        elif ref == "P1":
            dbc.text((cx - 140, by0 - 28), "P1  72-PIN CARTRIDGE EDGE", fill=(255, 224, 132), font=f_md)
        elif ref in ("P4", "P5", "P6"):
            dbc.rectangle([bx0 - 6, by0 - 6, bx1 + 6, by1 + 6], outline=silk, width=2)
            dbc.text((cx - 12, by0 - 18), ref, fill=silk, font=f_xs)
        else:
            dbc.text((cx - 10, by0 - 15), ref, fill=(205, 214, 202), font=f_xs)

    # Authentic Nintendo / OpenTendo silkscreen branding in open board area near center
    dbc.text((740, 825), "Nintendo", fill=silk, font=f_lg)
    dbc.text((740, 862), "NES-CPU-07 // OPENTENDO REV 1.1", fill=(212, 222, 210), font=f_sm)
    dbc.text((740, 886), "(C) 1985 NINTENDO CO., LTD.  MADE IN JAPAN", fill=(182, 198, 184), font=f_xs)
    dbc.text((1580, 1280), "P3 RF/AV/7805", fill=(255, 196, 86), font=f_sm)
    dbc.text((88, 128), "NTSC 21.477272 MHz  |  5V DC REGULATED", fill=(210, 225, 212), font=f_sm)

    # Subtle edge trim line following polygon
    if len(poly_px) >= 3:
        dbc.line(poly_px + [poly_px[0]], fill=(44, 108, 72), width=6)

    bc.save(os.path.join(OUT_DIR, "T_NES_PCB_BaseColor.png"))
    ro.save(os.path.join(OUT_DIR, "T_NES_PCB_Roughness.png"))
    me.save(os.path.join(OUT_DIR, "T_NES_PCB_Metallic.png"))
    height_to_normal(ht, strength=2.8).save(os.path.join(OUT_DIR, "T_NES_PCB_Normal.png"))
    print("Saved 2048x2048 NES PCB PBR maps (BaseColor/Roughness/Metallic/Normal)")


def build_component_maps():
    # 1. DIP IC epoxy top texture
    im = Image.new("RGB", (512, 512), (26, 28, 32))
    d = ImageDraw.Draw(im)
    rng = random.Random(42)
    for _ in range(1800):
        x, y = rng.randint(0, 511), rng.randint(0, 511)
        v = rng.randint(20, 36)
        d.point((x, y), fill=(v, v + 1, v + 3))
    f_ic = load_font(38, bold=True)
    f_sm = load_font(22, bold=False)
    d.text((64, 170), "RICOH / NINTENDO", fill=(168, 172, 176), font=f_ic)
    d.text((64, 232), "NES-001 // 8642", fill=(138, 142, 148), font=f_sm)
    d.text((64, 270), "JAPAN  MATTE EPOXY", fill=(116, 120, 126), font=f_sm)
    d.ellipse([26, 232, 68, 274], fill=(16, 17, 20), outline=(62, 66, 72), width=3)
    im.save(os.path.join(OUT_DIR, "T_NES_DIP_Top.png"))

    # 2. Healthy electrolytic capacitor sleeve (classic dark-blue Nichicon/Panasonic)
    cap_h = Image.new("RGB", (512, 512), (18, 42, 86))
    dh = ImageDraw.Draw(cap_h)
    dh.rectangle([42, 0, 118, 512], fill=(195, 204, 214))
    f_c = load_font(40, bold=True)
    f_cs = load_font(26, bold=True)
    for y in range(48, 480, 120):
        dh.rectangle([58, y, 102, y + 48], fill=(18, 42, 86))
    dh.text((146, 150), "100uF 16V", fill=(216, 224, 232), font=f_c)
    dh.text((146, 218), "NICHICON (M) 105C", fill=(176, 190, 208), font=f_cs)
    cap_h.save(os.path.join(OUT_DIR, "T_NES_CapHealthy.png"))

    # 3. Faulted/leaked C1 electrolytic capacitor sleeve
    cap_f = Image.new("RGB", (512, 512), (46, 26, 18))
    df = ImageDraw.Draw(cap_f)
    rng = random.Random(99)
    for _ in range(320):
        rx, ry = rng.randint(0, 511), rng.randint(0, 511)
        rr = rng.randint(8, 36)
        c = rng.randint(18, 58)
        df.ellipse([rx - rr, ry - rr, rx + rr, ry + rr], fill=(c + 16, int(c * 0.65), int(c * 0.35)))
    df.rectangle([42, 0, 118, 512], fill=(120, 96, 74))
    df.text((142, 160), "100uF 16V", fill=(168, 128, 92), font=f_c)
    df.text((142, 226), "SHORT / LEAKED", fill=(220, 62, 28), font=f_cs)
    cap_f.save(os.path.join(OUT_DIR, "T_NES_CapFault.png"))

    # 4. Galvanized brushed tin RF modulator box texture (Alps MDN3R306A)
    rf = Image.new("RGB", (1024, 1024), (156, 160, 164))
    drf = ImageDraw.Draw(rf)
    rng = random.Random(7)
    for y in range(0, 1024, 3):
        v = rng.randint(-12, 12)
        drf.line([(0, y), (1024, y)], fill=(156 + v, 160 + v, 164 + v), width=2)
    for i in range(0, 1024, 64):
        drf.line([(i, 0), (i, 1024)], fill=(138, 142, 146), width=1)
    # Subtle stamped panel seam
    drf.rectangle([44, 44, 980, 980], outline=(98, 102, 106), width=6)
    drf.text((120, 140), "ALPS  MDN3R306A", fill=(48, 52, 56), font=load_font(56, bold=True))
    drf.text((120, 220), "RF MODULATOR  •  7805 5V REG", fill=(62, 66, 70), font=load_font(32, bold=True))
    drf.text((120, 280), "CH 3 / CH 4   •   VIDEO / AUDIO / 9V", fill=(72, 76, 80), font=load_font(28, bold=True))
    # Stamped ventilation slots
    for row in range(3):
        y0 = 560 + row * 72
        for col in range(8):
            x0 = 130 + col * 96
            drf.rounded_rectangle([x0, y0, x0 + 64, y0 + 26], radius=10, fill=(38, 40, 44), outline=(92, 96, 100), width=3)
    rf.save(os.path.join(OUT_DIR, "T_NES_RFBox.png"))

    # 5. Soft scorch mark blending onto emerald NES PCB
    sc = Image.new("RGB", (512, 512), (14, 72, 46))
    ds = ImageDraw.Draw(sc)
    for r in range(256, 0, -2):
        t = r / 256.0
        col = (
            int(10 + 4 * t),
            int(10 + 62 * (t ** 1.7)),
            int(8 + 38 * (t ** 1.7)),
        )
        ds.ellipse([256 - r, 256 - r, 256 + r, 256 + r], fill=col)
    sc.save(os.path.join(OUT_DIR, "T_NES_ScorchMark.png"))
    print("Saved component textures (DIP_Top, CapHealthy, CapFault, RFBox, ScorchMark)")


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    with open(JSON_PATH, "r", encoding="utf-8") as f:
        data = json.load(f)
    build_pcb_maps(data)
    build_component_maps()
    print(f"All NES PBR textures written to {OUT_DIR}")


if __name__ == "__main__":
    main()
