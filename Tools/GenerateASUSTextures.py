"""
Generates high-resolution PBR textures for the ASUS ROG STRIX Z790-E GAMING WIFI motherboard
directly from Assets/Data/ASUS_ROG_Z790.json using Pillow:
  - T_ASUS_PCB_BaseColor.png   (2048x2048) — matte black solder mask, carbon weave, ROG crimson slashes, real traces/vias/pads/silkscreen
  - T_ASUS_PCB_Roughness.png   (2048x2048)
  - T_ASUS_PCB_Metallic.png    (2048x2048)
  - T_ASUS_PCB_Normal.png      (2048x2048, Sobel height-to-normal)
  - T_ASUS_Heatsink.png        (1024x1024)
  - T_ASUS_SolidCap.png        (512x512)
  - T_ASUS_SolidCapFault.png   (512x512)
  - T_ASUS_IC_Top.png          (512x512)
  - T_ASUS_Choke.png           (512x512)
  - T_ASUS_ScorchMark.png      (512x512)
"""

import json
import math
import os
import random
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JSON_PATH = os.path.join(ROOT, "Assets", "Data", "ASUS_ROG_Z790.json")
OUT_DIR = os.path.join(ROOT, "Assets", "Textures", "ASUS")
os.makedirs(OUT_DIR, exist_ok=True)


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


def height_to_normal(height_img: Image.Image, strength: float = 2.8) -> Image.Image:
    gray = height_img.convert("L")
    sx = gray.filter(ImageFilter.Kernel((3, 3), (-1, 0, 1, -2, 0, 2, -1, 0, 1), scale=1, offset=128))
    sy = gray.filter(ImageFilter.Kernel((3, 3), (-1, -2, -1, 0, 0, 0, 1, 2, 1), scale=1, offset=128))
    w, h = gray.size
    gx_b = sx.tobytes()
    gy_b = sy.tobytes()
    out = bytearray(w * h * 3)
    inv_scale = strength / 128.0
    for i in range(w * h):
        dx = (gx_b[i] - 128.0) * inv_scale
        dy = (gy_b[i] - 128.0) * inv_scale
        nx, ny, nz = -dx, dy, 1.0
        inv_len = 1.0 / math.sqrt(nx * nx + ny * ny + nz * nz)
        j = i * 3
        out[j] = max(0, min(255, int((nx * inv_len * 0.5 + 0.5) * 255.0)))
        out[j + 1] = max(0, min(255, int((ny * inv_len * 0.5 + 0.5) * 255.0)))
        out[j + 2] = max(0, min(255, int((nz * inv_len * 0.5 + 0.5) * 255.0)))
    return Image.frombytes("RGB", (w, h), bytes(out))


def build_pcb_maps(data: dict):
    W = H = 2048
    bounds = data["bounds_cm"]
    xmin, xmax = bounds["xmin"], bounds["xmax"]
    ymin, ymax = bounds["ymin"], bounds["ymax"]
    bw = xmax - xmin
    bh = ymax - ymin

    def to_px(x_cm: float, y_cm: float):
        return ((x_cm - xmin) / bw * (W - 1), (y_cm - ymin) / bh * (H - 1))

    def scale_px(cm: float) -> float:
        return cm / bw * W

    # Matte charcoal-black gaming PCB solder mask
    bc = Image.new("RGB", (W, H), (18, 20, 24))
    ro = Image.new("L", (W, H), 128)   # ~0.50 matte black mask
    me = Image.new("L", (W, H), 14)    # slight metallic satin sheen
    ht = Image.new("L", (W, H), 116)

    dbc = ImageDraw.Draw(bc)
    dro = ImageDraw.Draw(ro)
    dme = ImageDraw.Draw(me)
    dht = ImageDraw.Draw(ht)

    # Fine diagonal carbon-weave fiberglass texture
    for i in range(-H, W + H, 20):
        dbc.line([(i, 0), (i + H, H)], fill=(22, 24, 29), width=2)
        dbc.line([(i, H), (i + H, 0)], fill=(15, 17, 21), width=2)
        dht.line([(i, 0), (i + H, H)], fill=120, width=1)

    # Subtle gunmetal ground-pour islands
    pours = [
        (-14.2, -11.2, -9.8, 11.2),
        (-9.2, -11.2, 9.6, -6.2),
        (9.8, -11.2, 14.3, 11.2),
        (-9.2, 1.0, 9.6, 11.2),
    ]
    for x0, y0, x1, y1 in pours:
        p0, p1 = to_px(x0, y0), to_px(x1, y1)
        dbc.rectangle([p0, p1], fill=(24, 27, 33), outline=(36, 40, 48), width=3)
        dro.rectangle([p0, p1], fill=112)
        dht.rectangle([p0, p1], fill=122)

    # Iconic ROG geometric diagonal cyber slashes (dark titanium & crimson)
    slash_polys = [
        ([(-14.0, 1.2), (-9.2, 1.2), (-10.6, 3.6), (-14.0, 3.6)], (34, 38, 46)),
        ([(-13.8, 4.1), (-11.0, 4.1), (-11.8, 5.2), (-13.8, 5.2)], (185, 24, 34)),
        ([(1.0, 1.0), (9.2, 1.0), (8.2, 2.0), (0.2, 2.0)], (36, 40, 48)),
        ([(1.8, 2.2), (6.0, 2.2), (5.5, 2.65), (1.3, 2.65)], (185, 24, 34)),
        ([(9.2, 5.8), (13.6, 5.8), (12.8, 6.4), (8.4, 6.4)], (44, 48, 56)),
        ([(-8.8, 10.2), (-1.4, 10.2), (-2.0, 10.8), (-9.4, 10.8)], (185, 24, 34)),
    ]
    for poly, col in slash_polys:
        pts = [to_px(x, y) for x, y in poly]
        dbc.polygon(pts, fill=col)
        dro.polygon(pts, fill=92)

    # SupremeFX audio isolation seam glow line (thin crimson trace along left-bottom corner)
    aud_pts = [to_px(-9.8, 6.6), to_px(-9.8, 11.4)]
    dbc.line(aud_pts, fill=(210, 36, 44), width=8)
    dbc.line([(aud_pts[0][0], aud_pts[0][1]), (aud_pts[1][0], aud_pts[1][1])], fill=(255, 78, 86), width=3)

    # 1. Draw B.Cu traces (subtle dark bronze-charcoal under black mask)
    for seg in data["segments"]:
        if seg["layer"] == "B.Cu":
            p1 = to_px(seg["x1"], seg["y1"])
            p2 = to_px(seg["x2"], seg["y2"])
            lw = max(2, int(round(scale_px(seg["w"]))))
            dbc.line([p1, p2], fill=(40, 44, 52), width=lw)

    # 2. Draw F.Cu traces (crisp dark silver-titanium sheen + highlighted power buses)
    for seg in data["segments"]:
        if seg["layer"] == "F.Cu":
            p1 = to_px(seg["x1"], seg["y1"])
            p2 = to_px(seg["x2"], seg["y2"])
            lw = max(2, int(round(scale_px(seg["w"]) * 1.15)))
            is_pwr = seg.get("net_name") in ("+12V_ATX", "+3V3_MAIN", "VCORE", "+5V_MAIN", "+5V_SB", "+3V3_SB")
            col = (76, 82, 94) if is_pwr else (56, 62, 72)
            dbc.line([p1, p2], fill=col, width=lw)
            dro.line([p1, p2], fill=78, width=lw)
            dht.line([p1, p2], fill=160, width=lw)

    # 3. Draw real untented vias (ENIG gold-rimmed vias with dark center)
    for via in data["vias"]:
        vx, vy = to_px(via["x"], via["y"])
        r_out = max(3, int(round(scale_px(via["size"]) * 0.65)))
        r_in = max(1, int(round(scale_px(via["drill"]) * 0.55)))
        dbc.ellipse([vx - r_out, vy - r_out, vx + r_out, vy + r_out], fill=(198, 166, 86))
        dro.ellipse([vx - r_out, vy - r_out, vx + r_out, vy + r_out], fill=54)
        dme.ellipse([vx - r_out, vy - r_out, vx + r_out, vy + r_out], fill=225)
        dht.ellipse([vx - r_out, vy - r_out, vx + r_out, vy + r_out], fill=174)
        dbc.ellipse([vx - r_in, vy - r_in, vx + r_in, vy + r_in], fill=(8, 9, 12))
        dro.ellipse([vx - r_in, vy - r_in, vx + r_in, vy + r_in], fill=235)
        dme.ellipse([vx - r_in, vy - r_in, vx + r_in, vy + r_in], fill=0)
        dht.ellipse([vx - r_in, vy - r_in, vx + r_in, vy + r_in], fill=56)

    # 4. Draw all component pads (ENIG gold test pads & mounting holes, HASL silver elsewhere)
    for comp in data["components"]:
        is_test = (comp["category"] == "asus_test_pad")
        for pin in comp["pins"]:
            px, py = to_px(pin["x_cm"], pin["y_cm"])
            rw = max(4, int(round(scale_px(pin.get("w_cm", 0.16)) * 0.62)))
            rh = max(4, int(round(scale_px(pin.get("h_cm", 0.16)) * 0.62)))
            if is_test:
                dbc.ellipse([px - rw, py - rh, px + rw, py + rh], fill=(232, 186, 62), outline=(140, 108, 28), width=3)
                dro.ellipse([px - rw, py - rh, px + rw, py + rh], fill=38)
                dme.ellipse([px - rw, py - rh, px + rw, py + rh], fill=250)
                dht.ellipse([px - rw, py - rh, px + rw, py + rh], fill=208)
            else:
                dbc.rectangle([px - rw, py - rh, px + rw, py + rh], fill=(192, 198, 206))
                dro.rectangle([px - rw, py - rh, px + rw, py + rh], fill=52)
                dme.rectangle([px - rw, py - rh, px + rw, py + rh], fill=235)
                dht.rectangle([px - rw, py - rh, px + rw, py + rh], fill=182)

    # 5. Corner ATX mounting holes (gold ring + dark drill)
    for mx, my in [(-14.0, -11.0), (14.0, -11.0), (-14.0, 11.0), (14.0, 11.0), (0.0, -11.0), (0.0, 11.0)]:
        px, py = to_px(mx, my)
        r = 34
        dbc.ellipse([px - r, py - r, px + r, py + r], fill=(212, 174, 62), outline=(120, 96, 30), width=4)
        dro.ellipse([px - r, py - r, px + r, py + r], fill=44)
        dme.ellipse([px - r, py - r, px + r, py + r], fill=248)
        dht.ellipse([px - r, py - r, px + r, py + r], fill=215)
        hr = 18
        dbc.ellipse([px - hr, py - hr, px + hr, py + hr], fill=(8, 9, 12))
        dme.ellipse([px - hr, py - hr, px + hr, py + hr], fill=0)
        dht.ellipse([px - hr, py - hr, px + hr, py + hr], fill=30)

    # 6. Crisp silver-white silkscreen branding & component designators
    f_xl = load_font(42, bold=True)
    f_lg = load_font(28, bold=True)
    f_md = load_font(20, bold=True)
    f_sm = load_font(15, bold=True)
    f_xs = load_font(12, bold=True)
    silk = (224, 228, 234)
    crimson = (232, 52, 62)

    for comp in data["components"]:
        ref = comp["ref"]
        cat = comp["category"]
        cx, cy = to_px(comp["centroid_x_cm"], comp["centroid_y_cm"])
        if cat == "asus_test_pad":
            dbc.text((cx - 24, cy + 16), ref, fill=(242, 200, 88), font=f_xs)
        elif ref == "PC14":
            dbc.ellipse([cx - 32, cy - 32, cx + 32, cy + 32], outline=(255, 72, 60), width=3)
            dbc.text((cx - 22, cy - 50), "PC14 +", fill=(255, 88, 72), font=f_sm)
        elif cat in ("asus_solid_cap", "asus_choke", "asus_smd_fuse"):
            dbc.text((cx - 18, cy - 28), ref, fill=silk, font=f_xs)
        elif cat in ("asus_ic_qfp", "asus_ic_soic8"):
            dbc.rectangle([cx - 44, cy - 44, cx + 44, cy + 44], outline=(140, 146, 158), width=2)
            dbc.text((cx - 22, cy - 60), ref, fill=silk, font=f_xs)
        elif cat == "asus_smd_resistor":
            dbc.text((cx - 12, cy - 16), ref, fill=(178, 186, 198), font=f_xs)

    # Headline modern ROG silkscreen text
    dbc.text((to_px(-8.4, 3.35)), "PCIe 5.0 SAFESLOT", fill=silk, font=f_md)
    dbc.text((to_px(3.2, -9.9)), "DDR5  //  7800+ MT/s", fill=silk, font=f_md)
    dbc.text((to_px(1.2, 1.35)), "ROG STRIX Z790-E GAMING WIFI", fill=silk, font=f_lg)
    dbc.text((to_px(1.8, 2.22)), "REPUBLIC OF GAMERS", fill=crimson, font=f_sm)
    dbc.text((to_px(-13.8, 10.6)), "SUPREMEFX // ALC4080", fill=crimson, font=f_sm)
    dbc.text((to_px(11.6, -7.2)), "ATX_24P", fill=silk, font=f_sm)
    dbc.text((to_px(-11.4, -11.55)), "EPS_12V", fill=silk, font=f_sm)
    dbc.text((to_px(-8.5, 10.25)), "M.2 Q-LATCH", fill=silk, font=f_sm)
    dbc.text((to_px(11.3, -9.7)), "Q-LED", fill=(242, 200, 88), font=f_xs)
    dbc.text((to_px(9.6, 10.9)), "ASUS // REV 1.03", fill=(168, 174, 186), font=f_sm)

    # Faint perimeter frame border
    outline_px = [to_px(x, y) for x, y in data["outline_cm"]]
    if len(outline_px) >= 3:
        dbc.polygon(outline_px, outline=(72, 76, 86))

    normal = height_to_normal(ht, strength=2.8)
    bc.save(os.path.join(OUT_DIR, "T_ASUS_PCB_BaseColor.png"))
    ro.save(os.path.join(OUT_DIR, "T_ASUS_PCB_Roughness.png"))
    me.save(os.path.join(OUT_DIR, "T_ASUS_PCB_Metallic.png"))
    normal.save(os.path.join(OUT_DIR, "T_ASUS_PCB_Normal.png"))
    print("Generated ASUS PCB PBR maps (2048x2048).")


def build_supporting_textures():
    rng = random.Random(2026)

    # 1. Brushed Anodized Heatsink (1024x1024)
    hs = Image.new("RGB", (1024, 1024), (24, 26, 30))
    dh = ImageDraw.Draw(hs)
    for y in range(0, 1024, 2):
        v = 22 + rng.randint(-5, 8)
        dh.line([(0, y), (1024, y)], fill=(v, v + 2, v + 5), width=2)
    # Angular diagonal cyber stripes
    dh.polygon([(120, 0), (340, 0), (180, 1024), (0, 1024)], fill=(34, 38, 44))
    dh.polygon([(620, 0), (680, 0), (520, 1024), (460, 1024)], fill=(175, 24, 34))
    dh.text((220, 420), "STRIX // Z790", fill=(214, 220, 228), font=load_font(64, bold=True))
    dh.text((220, 505), "REPUBLIC OF GAMERS", fill=(208, 42, 48), font=load_font(34, bold=True))
    hs.save(os.path.join(OUT_DIR, "T_ASUS_Heatsink.png"))

    # 2. Healthy Solid Polymer Capacitor Jacket (512x512)
    cap = Image.new("RGB", (512, 512), (20, 22, 26))
    dc = ImageDraw.Draw(cap)
    dc.rectangle([42, 0, 114, 512], fill=(185, 26, 36))  # crimson ROG polarity band
    f_cap = load_font(38, bold=True)
    f_sm = load_font(26, bold=True)
    for y in (80, 220, 360):
        dc.text((146, y), "560uF 6.3V", fill=(224, 228, 234), font=f_cap)
        dc.text((146, y + 46), "5K  NICHICON FP", fill=(182, 188, 196), font=f_sm)
    cap.save(os.path.join(OUT_DIR, "T_ASUS_SolidCap.png"))

    # 3. Faulted Solid Cap Jacket (512x512)
    fcap = Image.new("RGB", (512, 512), (32, 18, 14))
    df = ImageDraw.Draw(fcap)
    for _ in range(180):
        sx, sy = rng.randint(0, 512), rng.randint(0, 512)
        sr = rng.randint(10, 42)
        v = rng.randint(14, 48)
        df.ellipse([sx - sr, sy - sr, sx + sr, sy + sr], fill=(v + 12, v, max(0, v - 6)))
    df.rectangle([44, 60, 112, 450], fill=(92, 42, 34))
    df.text((146, 190), "560uF 6.3V", fill=(138, 92, 72), font=f_cap)
    df.text((146, 236), "SHORT / VENTED", fill=(215, 62, 42), font=f_sm)
    fcap = fcap.filter(ImageFilter.GaussianBlur(radius=1.0))
    fcap.save(os.path.join(OUT_DIR, "T_ASUS_SolidCapFault.png"))

    # 4. Laser-Etched IC Package Top (512x512)
    ic = Image.new("RGB", (512, 512), (22, 24, 28))
    dic = ImageDraw.Draw(ic)
    for _ in range(3600):
        px, py = rng.randint(0, 511), rng.randint(0, 511)
        v = rng.randint(16, 36)
        dic.point((px, py), fill=(v, v + 1, v + 3))
    dic.ellipse([48, 48, 96, 96], fill=(12, 14, 16), outline=(72, 78, 86), width=3)
    dic.text((92, 188), "ASP2100R", fill=(176, 182, 192), font=load_font(48, bold=True))
    dic.text((112, 256), "DIGI+ VRM", fill=(142, 148, 158), font=load_font(32, bold=True))
    ic.save(os.path.join(OUT_DIR, "T_ASUS_IC_Top.png"))

    # 5. Sintered Ferrite Choke Top (512x512)
    ch = Image.new("RGB", (512, 512), (44, 46, 52))
    dch = ImageDraw.Draw(ch)
    for _ in range(4200):
        px, py = rng.randint(0, 511), rng.randint(0, 511)
        v = rng.randint(32, 62)
        dch.point((px, py), fill=(v, v + 1, v + 3))
    dch.text((120, 178), "R22", fill=(210, 214, 222), font=load_font(126, bold=True))
    dch.text((146, 332), "2648", fill=(156, 162, 172), font=load_font(48, bold=True))
    ch.save(os.path.join(OUT_DIR, "T_ASUS_Choke.png"))

    # 6. Radial Soot Scorch Mark matching matte-black PCB (18, 20, 24)
    sc = Image.new("RGB", (512, 512), (18, 20, 24))
    ds = ImageDraw.Draw(sc)
    for r in range(230, 8, -4):
        t = 1.0 - (r / 230.0)
        cr = int(18 * (1.0 - t) + 12 * t)
        cg = int(20 * (1.0 - t) + 8 * t)
        cb = int(24 * (1.0 - t) + 6 * t)
        ds.ellipse([256 - r, 256 - r, 256 + r, 256 + r], fill=(cr, cg, cb))
    sc = sc.filter(ImageFilter.GaussianBlur(radius=4.0))
    sc.save(os.path.join(OUT_DIR, "T_ASUS_ScorchMark.png"))
    print("Generated 6 supporting ASUS textures.")


def main():
    with open(JSON_PATH, "r", encoding="utf-8") as f:
        data = json.load(f)
    build_pcb_maps(data)
    build_supporting_textures()
    print(f"All 10 ASUS textures saved to {OUT_DIR}")


if __name__ == "__main__":
    main()
