"""
High-resolution PBR texture generator for CircuitScraper using Pillow (PIL).
Generates crisp 2048x2048 motherboard PCB maps (BaseColor, Roughness, Metallic, Normal),
component textures (capacitors, scorch mark, IC epoxy, ferrite choke, SMD resistor),
and a detailed 1024x2048 NERV-DMM 87V digital multimeter faceplate (D/R/N).
"""

import math
import os
import random
from PIL import Image, ImageDraw, ImageFilter, ImageFont


OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Assets", "Textures")
os.makedirs(OUT_DIR, exist_ok=True)


def load_font(size: int, bold: bool = True):
    candidates = [
        r"C:\Windows\Fonts\consolab.ttf" if bold else r"C:\Windows\Fonts\consola.ttf",
        r"C:\Windows\Fonts\arialbd.ttf" if bold else r"C:\Windows\Fonts\arial.ttf",
        r"C:\Windows\Fonts\seguiemj.ttf",
    ]
    for path in candidates:
        if os.path.exists(path):
            try:
                return ImageFont.truetype(path, size)
            except Exception:
                pass
    return ImageFont.load_default()


def height_to_normal(height_img: Image.Image, strength: float = 3.2) -> Image.Image:
    """Computes a tangent-space normal map from a grayscale height image using Pillow Sobel kernels."""
    h = height_img.convert("L")
    # Use float approximation via convolution kernels scaled with offset 128
    # dx = right - left, dy = bottom - top (DirectX / Unreal green-down: invert Y if needed; UE uses -Y / OpenGL? UE uses DirectX Y-down!)
    kx = ImageFilter.Kernel(
        (3, 3),
        [-1, 0, 1, -2, 0, 2, -1, 0, 1],
        scale=8.0,
        offset=128.0,
    )
    ky = ImageFilter.Kernel(
        (3, 3),
        [-1, -2, -1, 0, 0, 0, 1, 2, 1],
        scale=8.0,
        offset=128.0,
    )
    gx = h.filter(kx)
    gy = h.filter(ky)

    # Fast pure-Python/Pillow byte transform via lookup table or bytes
    gx_b = gx.tobytes()
    gy_b = gy.tobytes()
    w, hh = h.size
    out = bytearray(w * hh * 3)
    inv_127 = strength / 127.0

    for i in range(w * hh):
        dx = (gx_b[i] - 128.0) * inv_127
        dy = (gy_b[i] - 128.0) * inv_127
        nx = -dx
        ny = -dy
        nz = 1.0
        inv_len = 1.0 / math.sqrt(nx * nx + ny * ny + nz * nz)
        j = i * 3
        out[j] = max(0, min(255, int((nx * inv_len * 0.5 + 0.5) * 255.0)))
        out[j + 1] = max(0, min(255, int((ny * inv_len * 0.5 + 0.5) * 255.0)))
        out[j + 2] = max(0, min(255, int((nz * inv_len * 0.5 + 0.5) * 255.0)))

    return Image.frombytes("RGB", (w, hh), bytes(out))


def pcb_px(x_cm: float, y_cm: float, size: int = 2048) -> tuple[int, int]:
    """Maps PCB world XY (X in [-15, 15], Y in [-12, 12]) to pixel XY."""
    px = int(((x_cm + 15.0) / 30.0) * size)
    py = int(((y_cm + 12.0) / 24.0) * size)
    return (px, py)


def generate_pcb_textures() -> None:
    S = 2048
    rng = random.Random(42)

    # Base stealth emerald-obsidian solder mask
    base = Image.new("RGB", (S, S), (10, 38, 29))
    rough = Image.new("L", (S, S), 84)   # ~0.33
    metal = Image.new("L", (S, S), 10)   # ~0.04
    height = Image.new("L", (S, S), 100)

    db = ImageDraw.Draw(base)
    dr = ImageDraw.Draw(rough)
    dm = ImageDraw.Draw(metal)
    dh = ImageDraw.Draw(height)

    # Subtle FR4 fiberglass cross-weave texture
    for i in range(0, S, 16):
        c = 42 if (i // 16) % 2 == 0 else 34
        db.line([(i, 0), (i, S)], fill=(9, c, 31), width=2)
        db.line([(0, i), (S, i)], fill=(11, c - 2, 28), width=2)
        dh.line([(i, 0), (i, S)], fill=104, width=1)
        dh.line([(0, i), (S, i)], fill=98, width=1)

    # Slightly lighter buried copper ground-pour islands
    pour_zones = [
        (-14.2, -11.2, -8.5, 11.2),
        (-7.8, -11.2, 11.0, -5.0),
        (2.4, 2.6, 13.8, 11.2),
        (-8.8, 2.2, 1.8, 11.2),
    ]
    for x0, y0, x1, y1 in pour_zones:
        p0, p1 = pcb_px(x0, y0, S), pcb_px(x1, y1, S)
        db.rectangle([p0, p1], fill=(14, 52, 39), outline=(18, 66, 48), width=3)
        dr.rectangle([p0, p1], fill=72)
        dh.rectangle([p0, p1], fill=112)

    def draw_trace(pts_cm, width_px=5, col=(26, 98, 68), bright_copper=False):
        pts = [pcb_px(x, y, S) for x, y in pts_cm]
        if bright_copper:
            col = (146, 112, 48)
        db.line(pts, fill=col, width=width_px, joint="curve")
        dr.line(pts, fill=54 if bright_copper else 62, width=width_px, joint="curve")
        dh.line(pts, fill=190 if bright_copper else 160, width=width_px, joint="curve")
        if bright_copper:
            dm.line(pts, fill=215, width=max(2, width_px - 2), joint="curve")

    def draw_via(x_cm, y_cm, r_px=6):
        px, py = pcb_px(x_cm, y_cm, S)
        db.ellipse([px - r_px, py - r_px, px + r_px, py + r_px], fill=(205, 168, 72))
        dr.ellipse([px - r_px, py - r_px, px + r_px, py + r_px], fill=46)
        dm.ellipse([px - r_px, py - r_px, px + r_px, py + r_px], fill=245)
        dh.ellipse([px - r_px, py - r_px, px + r_px, py + r_px], fill=175)
        ih = max(2, r_px // 2)
        db.ellipse([px - ih, py - ih, px + ih, py + ih], fill=(8, 12, 10))
        dh.ellipse([px - ih, py - ih, px + ih, py + ih], fill=45)

    def draw_gold_pad(x_cm, y_cm, r_cm=0.45):
        px, py = pcb_px(x_cm, y_cm, S)
        r = max(10, int((r_cm / 30.0) * S))
        db.ellipse([px - r, py - r, px + r, py + r], fill=(224, 180, 62), outline=(140, 108, 28), width=3)
        dr.ellipse([px - r, py - r, px + r, py + r], fill=38)
        dm.ellipse([px - r, py - r, px + r, py + r], fill=250)
        dh.ellipse([px - r, py - r, px + r, py + r], fill=225)
        hr = max(3, int(r * 0.28))
        db.ellipse([px - hr, py - hr, px + hr, py + hr], fill=(35, 30, 16))
        dh.ellipse([px - hr, py - hr, px + hr, py + hr], fill=80)

    def draw_silk_rect(x_cm, y_cm, w_cm, h_cm, width=3, col=(215, 224, 218)):
        p0 = pcb_px(x_cm - w_cm * 0.5, y_cm - h_cm * 0.5, S)
        p1 = pcb_px(x_cm + w_cm * 0.5, y_cm + h_cm * 0.5, S)
        db.rectangle([p0, p1], outline=col, width=width)
        dr.rectangle([p0, p1], outline=170, width=width)
        dh.rectangle([p0, p1], outline=140, width=width)

    # 1. Dense CPU <-> DIMM parallel memory bus (32 tracks with 45-degree miters)
    for i in range(32):
        y0 = -4.8 + i * 0.18
        dy = (i % 4 - 1.5) * 0.06
        draw_trace([(0.8, y0), (1.8, y0), (2.3, y0 + dy), (4.2, y0 + dy)], width_px=3, col=(28, 108, 74))

    # 2. Serpentine CPU <-> PCIe lanes (24 tracks)
    for i in range(24):
        x0 = -5.6 + i * 0.22
        jog = 0.25 if i % 2 == 0 else -0.25
        draw_trace([(x0, 1.3), (x0, 2.2), (x0 + jog, 2.6), (x0 + jog, 4.9), (x0, 5.2)], width_px=3, col=(25, 100, 68))

    # 3. CPU <-> PCH DMI bus
    for i in range(14):
        y0 = 0.2 + i * 0.18
        draw_trace([(0.8, y0), (2.2, y0), (3.8, y0 + 6.4), (4.5, y0 + 6.4)], width_px=3, col=(24, 96, 66))

    # 4. Prominent power rails (bright copper/gold-under-mask tracks matching circuit solver!)
    # 12V VRM rail
    draw_trace([(12.2, -5.8), (1.6, -5.8), (-1.4, -6.5), (-3.2, -6.5), (-5.4, -6.5)], width_px=9, bright_copper=True)
    # 5V rail from J1 -> F1 -> C14 -> TP_5V -> U3 -> C12/C13
    draw_trace([(12.2, 0.2), (9.6, 0.2), (7.2, 0.35), (9.2, 2.2), (9.8, 5.2)], width_px=8, bright_copper=True)
    draw_trace([(7.2, 0.35), (5.0, 3.6), (3.0, 3.6)], width_px=7, bright_copper=True)
    # 3.3V rail from U3 -> C15/C16 -> TP_3V3 -> PCH -> R6
    draw_trace([(9.8, 5.2), (11.8, 5.8), (11.8, 7.6)], width_px=7, bright_copper=True)
    draw_trace([(9.8, 5.2), (9.2, 6.8), (8.2, 8.2), (4.6, 8.8)], width_px=6, bright_copper=True)
    # VCORE bus from L1/L2 -> CPU1
    draw_trace([(-5.4, -8.3), (-5.4, -4.5), (-2.5, -2.0)], width_px=10, bright_copper=True)
    draw_trace([(-3.2, -8.3), (-3.2, -4.5), (-2.5, -2.0)], width_px=10, bright_copper=True)
    # Audio / Super-IO bus traces
    for i in range(10):
        x0 = -10.8 + i * 0.22
        draw_trace([(x0, 6.5), (x0, 8.8)], width_px=3, col=(28, 108, 74))
    draw_trace([(-12.2, 6.5), (-12.2, 8.2)], width_px=5, col=(32, 118, 82))
    draw_trace([(-12.2, 4.0), (-9.6, 4.0), (-8.4, 5.2), (-8.4, 7.5)], width_px=4, col=(142, 108, 48), bright_copper=False)

    # 5. Stitching vias across ground planes (160+)
    for _ in range(180):
        vx = rng.uniform(-14.2, 14.0)
        vy = rng.uniform(-11.2, 11.2)
        # Skip right inside CPU socket center
        if -5.5 < vx < 0.5 and -5.0 < vy < 1.0:
            continue
        draw_via(vx, vy, r_px=rng.choice([5, 6, 7]))

    # 6. Corner mounting holes
    for mx, my in [(-13.6, -10.6), (13.6, -10.6), (-13.6, 10.6), (13.6, 10.6)]:
        draw_gold_pad(mx, my, r_cm=0.68)
        px, py = pcb_px(mx, my, S)
        hr = int((0.36 / 30.0) * S)
        db.ellipse([px - hr, py - hr, px + hr, py + hr], fill=(8, 10, 9))
        dm.ellipse([px - hr, py - hr, px + hr, py + hr], fill=0)
        dh.ellipse([px - hr, py - hr, px + hr, py + hr], fill=20)

    # 7. Exposed ENIG test pads
    for tx, ty, r_cm in [
        (11.6, 3.5, 0.52), (1.6, -5.8, 0.48), (10.6, 0.2, 0.46),
        (9.2, 2.2, 0.48), (9.2, 6.8, 0.48), (-1.2, -5.8, 0.48),
        (-3.6, 9.8, 0.48), (10.0, 8.8, 0.46),
        (7.2, 0.35, 0.44), (7.2, 3.25, 0.44),
    ]:
        draw_gold_pad(tx, ty, r_cm=r_cm)

    # 8. Silkscreen courtyards & crisp labels
    draw_silk_rect(-2.5, -2.0, 7.0, 7.0, width=4)
    draw_silk_rect(4.6, -3.4, 1.35, 12.6, width=3)
    draw_silk_rect(6.5, -3.4, 1.35, 12.6, width=3)
    draw_silk_rect(-4.4, 5.8, 13.2, 1.55, width=3)
    draw_silk_rect(-4.6, 3.4, 8.6, 1.9, width=2)
    draw_silk_rect(4.6, 8.8, 5.6, 4.8, width=3)
    draw_silk_rect(12.3, -2.8, 2.1, 9.6, width=3)
    draw_silk_rect(-12.2, -6.2, 4.8, 10.0, width=3)
    draw_silk_rect(9.8, 5.2, 2.1, 1.9, width=2)
    draw_silk_rect(-8.4, 8.8, 2.7, 2.7, width=2)
    draw_silk_rect(-12.2, 8.2, 2.3, 2.3, width=2)
    draw_silk_rect(0.9, 7.2, 1.4, 1.6, width=2)

    # Component courtyard circles for caps + polarity markings
    for cx, cy, r_cm in [(-0.2, -8.4, 0.78), (1.8, -8.4, 0.78), (3.0, 4.4, 0.84), (5.0, 4.4, 0.84), (7.2, 1.8, 0.90), (11.8, 5.8, 0.62), (11.8, 7.6, 0.62), (-1.8, 9.2, 1.25)]:
        px, py = pcb_px(cx, cy, S)
        rr = int((r_cm / 30.0) * S)
        db.ellipse([px - rr, py - rr, px + rr, py + rr], outline=(220, 226, 220), width=3)

    # Subtle diagonal NERV hazard caution box near C14 / 5V rail
    p_hz = pcb_px(6.0, 0.6, S)
    db.rectangle([p_hz[0] - 10, p_hz[1] - 10, p_hz[0] + 10, p_hz[1] + 10], outline=(245, 130, 25), width=2)

    f_lg = load_font(34, bold=True)
    f_md = load_font(22, bold=True)
    f_sm = load_font(17, bold=True)

    labels = [
        (-8.6, 1.6, "NERV-TECH // MB-09X REV 2.4", f_lg, (235, 145, 38)),
        (-8.6, 2.5, "5V / 12V / VCORE DIAGNOSTIC BOARD", f_sm, (195, 210, 200)),
        (-4.5, -5.8, "Q1", f_sm, (225, 232, 226)),
        (-2.5, -5.8, "Q2", f_sm, (225, 232, 226)),
        (-6.2, -9.2, "L1", f_sm, (225, 232, 226)),
        (-4.0, -9.2, "L2", f_sm, (225, 232, 226)),
        (-0.8, -7.2, "C10", f_sm, (225, 232, 226)),
        (1.3, -7.2, "C11", f_sm, (225, 232, 226)),
        (3.8, -10.3, "DIMM_A1 / B1", f_md, (225, 232, 226)),
        (10.6, -7.9, "J1 ATX_24P", f_sm, (225, 232, 226)),
        (8.9, -0.7, "F1 5A", f_sm, (245, 195, 70)),
        (2.3, 5.4, "C12", f_sm, (225, 232, 226)),
        (4.4, 5.4, "C13", f_sm, (225, 232, 226)),
        (6.4, -0.5, "C14 +", f_md, (255, 110, 55)),
        (6.4, 3.8, "C14 -", f_sm, (225, 232, 226)),
        (9.0, 4.0, "U3 3.3V", f_sm, (225, 232, 226)),
        (10.8, 3.9, "TP_GND", f_sm, (245, 210, 80)),
        (0.7, -5.2, "TP_12V", f_sm, (245, 210, 80)),
        (8.3, 1.5, "TP_5V", f_sm, (245, 210, 80)),
        (8.1, 6.2, "TP_3V3", f_sm, (245, 210, 80)),
        (-2.3, -5.2, "TP_VC", f_sm, (245, 210, 80)),
        (-4.7, 9.2, "TP_VBAT", f_sm, (245, 210, 80)),
        (11.1, 8.6, "LED", f_sm, (225, 232, 226)),
        (-2.8, 7.6, "BAT1 CR2032", f_sm, (225, 232, 226)),
        (-9.4, 7.2, "U5 SIO", f_sm, (225, 232, 226)),
        (-13.4, 6.8, "U6 AUD", f_sm, (225, 232, 226)),
        (0.1, 6.0, "U4 BIOS", f_sm, (225, 232, 226)),
        (3.4, 6.0, "PCH1", f_md, (225, 232, 226)),
        (11.8, 10.6, "SATA", f_sm, (225, 232, 226)),
        (-6.0, 2.2, "M.2 NVMe", f_sm, (225, 232, 226)),
        (-7.5, 4.7, "PCIe x16", f_md, (225, 232, 226)),
    ]
    for lx, ly, txt, fnt, col in labels:
        px, py = pcb_px(lx, ly, S)
        db.text((px, py), txt, fill=col, font=fnt)
        dr.text((px, py), txt, fill=175, font=fnt)

    normal = height_to_normal(height, strength=3.4)
    base.save(os.path.join(OUT_DIR, "T_PCB_BaseColor.png"))
    rough.save(os.path.join(OUT_DIR, "T_PCB_Roughness.png"))
    metal.save(os.path.join(OUT_DIR, "T_PCB_Metallic.png"))
    normal.save(os.path.join(OUT_DIR, "T_PCB_Normal.png"))
    print("Generated PCB PBR maps (2048x2048).")


def generate_component_textures() -> None:
    rng = random.Random(7)

    # Healthy electrolytic capacitor jacket (512x512)
    cap = Image.new("RGB", (512, 512), (16, 40, 74))
    dc = ImageDraw.Draw(cap)
    # Metallic sheen bands
    for x in range(0, 512, 4):
        shade = int(4 * math.sin(x * 0.08))
        dc.line([(x, 0), (x, 512)], fill=(max(0, 16 + shade), max(0, 40 + shade), max(0, 74 + shade)), width=4)
    # Negative polarity silver stripe
    dc.rectangle([42, 0, 118, 512], fill=(178, 188, 198))
    f_cap = load_font(38, bold=True)
    f_cap_sm = load_font(26, bold=True)
    for y in range(28, 490, 96):
        dc.rectangle([62, y, 98, y + 48], fill=(18, 40, 74))
    for y in (70, 210, 350):
        dc.text((146, y), "470uF 16V", fill=(228, 234, 240), font=f_cap)
        dc.text((146, y + 44), "105°C  NERV-CAP", fill=(180, 200, 220), font=f_cap_sm)
    cap.save(os.path.join(OUT_DIR, "T_CapHealthy_D.png"))

    # Scorched faulty capacitor C14 jacket (512x512)
    scap = Image.new("RGB", (512, 512), (24, 15, 11))
    ds = ImageDraw.Draw(scap)
    for _ in range(180):
        sx = rng.randint(0, 512)
        sy = rng.randint(0, 512)
        sr = rng.randint(10, 46)
        v = rng.randint(10, 44)
        ds.ellipse([sx - sr, sy - sr, sx + sr, sy + sr], fill=(v + 8, v, max(0, v - 4)))
    # Charred remnant of stripe & label
    ds.rectangle([46, 80, 112, 430], fill=(82, 68, 56))
    ds.text((148, 180), "470uF 16V", fill=(115, 86, 62), font=f_cap)
    ds.text((148, 224), "FAULT / SHORT", fill=(165, 58, 28), font=f_cap_sm)
    # Brown electrolyte drip streaks from top
    for dx in (90, 180, 270, 340, 415):
        ds.line([(dx, 0), (dx + rng.randint(-18, 18), rng.randint(160, 390))], fill=(58, 30, 12), width=rng.randint(6, 14))
    scap = scap.filter(ImageFilter.GaussianBlur(radius=1.0))
    scap.save(os.path.join(OUT_DIR, "T_CapScorched_D.png"))

    # Radial soot scorch mark disc texture (512x512)
    scorch = Image.new("RGB", (512, 512), (10, 36, 27))
    dsc = ImageDraw.Draw(scorch)
    for r in range(240, 10, -4):
        t = 1.0 - (r / 240.0)
        c_r = int(10 * (1.0 - t) + 12 * t)
        c_g = int(36 * (1.0 - t) + 8 * t)
        c_b = int(27 * (1.0 - t) + 6 * t)
        dsc.ellipse([256 - r, 256 - r, 256 + r, 256 + r], fill=(c_r, c_g, c_b))
    scorch = scorch.filter(ImageFilter.GaussianBlur(radius=4.0))
    scorch.save(os.path.join(OUT_DIR, "T_ScorchMark_D.png"))

    # IC epoxy chip texture (512x512)
    ic = Image.new("RGB", (512, 512), (24, 26, 29))
    dic = ImageDraw.Draw(ic)
    for _ in range(4500):
        px = rng.randint(0, 511)
        py = rng.randint(0, 511)
        v = rng.randint(18, 38)
        dic.point((px, py), fill=(v, v + 1, v + 3))
    # Pin-1 dimple
    dic.ellipse([48, 48, 104, 104], fill=(14, 15, 17), outline=(62, 66, 72), width=3)
    f_ic = load_font(44, bold=True)
    f_ic_sm = load_font(28, bold=False)
    dic.text((88, 176), "NERV-M900", fill=(165, 172, 178), font=f_ic)
    dic.text((104, 240), "2648 JAPAN", fill=(132, 138, 144), font=f_ic_sm)
    dic.text((124, 292), "SIO / CTRL", fill=(116, 122, 128), font=f_ic_sm)
    ic.save(os.path.join(OUT_DIR, "T_ICChip_D.png"))

    # Ferrite choke texture (512x512)
    choke = Image.new("RGB", (512, 512), (42, 44, 48))
    dch = ImageDraw.Draw(choke)
    for _ in range(5500):
        px = rng.randint(0, 511)
        py = rng.randint(0, 511)
        v = rng.randint(30, 62)
        dch.point((px, py), fill=(v, v + 1, v + 2))
    dch.text((124, 180), "1R0", fill=(195, 200, 206), font=load_font(120, bold=True))
    dch.text((146, 330), "2648", fill=(145, 150, 156), font=load_font(48, bold=True))
    choke.save(os.path.join(OUT_DIR, "T_Choke_D.png"))

    # SMD Resistor 0805 top texture (256x256)
    res = Image.new("RGB", (256, 256), (18, 20, 24))
    dre = ImageDraw.Draw(res)
    dre.rectangle([0, 0, 54, 256], fill=(185, 192, 198))
    dre.rectangle([202, 0, 256, 256], fill=(185, 192, 198))
    dre.text((64, 86), "103", fill=(224, 228, 232), font=load_font(74, bold=True))
    res.save(os.path.join(OUT_DIR, "T_SMDResistor_D.png"))
    print("Generated component textures.")


def generate_multimeter_faceplate() -> None:
    W, H = 1024, 2048
    base = Image.new("RGB", (W, H), (24, 26, 30))
    rough = Image.new("L", (W, H), 122)  # matte charcoal plastic
    height = Image.new("L", (W, H), 120)

    db = ImageDraw.Draw(base)
    dr = ImageDraw.Draw(rough)
    dh = ImageDraw.Draw(height)

    # Outer tactical amber perimeter accent border & corner hazard blocks
    db.rounded_rectangle([24, 24, W - 24, H - 24], radius=70, fill=(24, 26, 30), outline=(245, 108, 12), width=18)
    dh.rounded_rectangle([24, 24, W - 24, H - 24], radius=70, outline=195, width=18)

    # Top branding header
    f_brand = load_font(62, bold=True)
    f_sub = load_font(34, bold=True)
    f_md = load_font(38, bold=True)
    f_sm = load_font(28, bold=True)
    f_xs = load_font(24, bold=True)

    db.rectangle([76, 68, W - 76, 152], fill=(16, 18, 22), outline=(245, 108, 12), width=4)
    db.text((112, 80), "NERV-DMM 87V", fill=(248, 126, 22), font=f_brand)
    db.text((662, 92), "TRUE RMS", fill=(215, 224, 232), font=f_sub)

    # Recessed LCD bezel & emerald-slate backing
    lcd_box = [96, 198, W - 96, 616]
    db.rounded_rectangle(lcd_box, radius=24, fill=(10, 20, 16), outline=(58, 64, 70), width=14)
    dr.rounded_rectangle(lcd_box, radius=24, fill=48)
    dh.rounded_rectangle(lcd_box, radius=24, fill=60)
    # Subtle analog bar-graph tick scale at bottom of LCD frame
    for i in range(41):
        tx = 148 + int((i / 40.0) * (W - 296))
        th = 24 if i % 10 == 0 else (16 if i % 5 == 0 else 10)
        db.line([(tx, 588), (tx, 588 - th)], fill=(58, 160, 102), width=3)
    for val, idx in [("0", 0), ("10", 10), ("20", 20), ("30", 30), ("40", 40)]:
        tx = 136 + int((idx / 40.0) * (W - 296))
        db.text((tx, 536), val, fill=(75, 195, 125), font=f_xs)

    # Function buttons row
    btn_labels = ["HOLD", "RANGE", "MIN/MAX", "REL"]
    for i, lbl in enumerate(btn_labels):
        bx0 = 104 + i * 212
        by0 = 678
        bx1 = bx0 + 180
        by1 = 768
        db.rounded_rectangle([bx0, by0, bx1, by1], radius=16, fill=(44, 48, 54), outline=(245, 108, 12) if i == 1 else (90, 96, 104), width=4)
        dr.rounded_rectangle([bx0, by0, bx1, by1], radius=16, fill=95)
        dh.rounded_rectangle([bx0, by0, bx1, by1], radius=16, fill=195)
        tw = db.textlength(lbl, font=f_sm)
        db.text((bx0 + (180 - tw) * 0.5, by0 + 28), lbl, fill=(235, 240, 244), font=f_sm)

    # Rotary dial scale legend centered at (512, 1200) matching exact dial angles!
    cx, cy = 512, 1200
    db.ellipse([cx - 295, cy - 295, cx + 295, cy + 295], outline=(68, 74, 82), width=6)
    db.ellipse([cx - 255, cy - 255, cx + 255, cy + 255], fill=(18, 20, 24), outline=(245, 108, 12), width=4)
    dh.ellipse([cx - 255, cy - 255, cx + 255, cy + 255], fill=95)

    # Note: 0 deg = straight UP (-Y). -35 deg = left (DC VOLTS), 0 deg = top (OHM), +35 deg = right (CONT).
    dial_marks = [
        (-95, "OFF", (170, 176, 182)),
        (-65, "V ~", (215, 224, 232)),
        (-35, "V DC", (45, 255, 135)),
        (0, "OHM Ω", (250, 165, 35)),
        (35, "CONT )))", (255, 72, 48)),
        (68, "mV", (215, 224, 232)),
        (98, "mA", (215, 224, 232)),
    ]
    for ang_deg, txt, col in dial_marks:
        rad = math.radians(ang_deg - 90.0)
        x0 = cx + math.cos(rad) * 265
        y0 = cy + math.sin(rad) * 265
        x1 = cx + math.cos(rad) * 312
        y1 = cy + math.sin(rad) * 312
        db.line([(x0, y0), (x1, y1)], fill=col, width=8)
        lx = cx + math.cos(rad) * 380
        ly = cy + math.sin(rad) * 365
        tw = db.textlength(txt, font=f_md)
        db.text((lx - tw * 0.5, ly - 22), txt, fill=col, font=f_md)

    # Lower shrouded jack section
    db.line([(96, 1590), (W - 96, 1590)], fill=(245, 108, 12), width=4)
    db.text((296, 1614), "CAT III 1000V  •  FUSED", fill=(215, 118, 28), font=f_sm)

    jacks = [
        (244, "10A", "FUSED", (220, 168, 52)),
        (512, "COM", "GND (-)", (200, 208, 214)),
        (780, "V Ω )))", "INPUT (+)", (242, 42, 32)),
    ]
    for jx, top_lbl, sub_lbl, col in jacks:
        jy = 1808
        db.ellipse([jx - 78, jy - 78, jx + 78, jy + 78], fill=(12, 14, 17), outline=col, width=10)
        db.ellipse([jx - 42, jy - 42, jx + 42, jy + 42], fill=(6, 7, 9), outline=(140, 148, 156), width=4)
        dh.ellipse([jx - 78, jy - 78, jx + 78, jy + 78], fill=50)
        tw1 = db.textlength(top_lbl, font=f_md)
        tw2 = db.textlength(sub_lbl, font=f_xs)
        db.text((jx - tw1 * 0.5, jy - 134), top_lbl, fill=col, font=f_md)
        db.text((jx - tw2 * 0.5, jy + 92), sub_lbl, fill=(175, 182, 190), font=f_xs)

    normal = height_to_normal(height, strength=3.0)
    base.save(os.path.join(OUT_DIR, "T_DMMFace_D.png"))
    rough.save(os.path.join(OUT_DIR, "T_DMMFace_R.png"))
    normal.save(os.path.join(OUT_DIR, "T_DMMFace_N.png"))
    print("Generated DMM faceplate PBR maps (1024x2048).")


def main() -> None:
    generate_pcb_textures()
    generate_component_textures()
    generate_multimeter_faceplate()
    print(f"All textures saved to {OUT_DIR}")


if __name__ == "__main__":
    main()
