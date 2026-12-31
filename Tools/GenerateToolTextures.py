"""
Photorealistic PBR texture generator for CircuitScraper workbench tools using Pillow (PIL).
Generates 1024x1024 Albedo/Roughness/Normal maps into Assets/Textures/Tools/:
  - T_Tool_CopperBraid_{D,R,N}.png   : woven diamond herringbone copper desoldering braid
  - T_Tool_Syringe_{D,R,N}.png       : graduated 10cc NC-559-ASM rosin flux syringe barrel
  - T_Tool_GripRubber_{D,R,N}.png    : micro-knurled/stippled dark charcoal silicone grip sleeve
"""

import math
import os
import random
from PIL import Image, ImageDraw, ImageFilter, ImageFont


OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Assets", "Textures", "Tools")
os.makedirs(OUT_DIR, exist_ok=True)


def load_font(size: int, bold: bool = True):
    candidates = [
        r"C:\Windows\Fonts\consolab.ttf" if bold else r"C:\Windows\Fonts\consola.ttf",
        r"C:\Windows\Fonts\arialbd.ttf" if bold else r"C:\Windows\Fonts\arial.ttf",
    ]
    for path in candidates:
        if os.path.exists(path):
            try:
                return ImageFont.truetype(path, size)
            except Exception:
                pass
    return ImageFont.load_default()


def height_to_normal(height_img: Image.Image, strength: float = 3.2) -> Image.Image:
    """Computes a DirectX tangent-space normal map from a grayscale height image."""
    h = height_img.convert("L")
    kx = ImageFilter.Kernel((3, 3), [-1, 0, 1, -2, 0, 2, -1, 0, 1], scale=8.0, offset=128.0)
    ky = ImageFilter.Kernel((3, 3), [-1, -2, -1, 0, 0, 0, 1, 2, 1], scale=8.0, offset=128.0)
    gx_b = h.filter(kx).tobytes()
    gy_b = h.filter(ky).tobytes()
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


def generate_copper_braid() -> None:
    """Tileable 1024x1024 diagonal diamond woven copper desoldering braid."""
    S = 1024
    rng = random.Random(101)
    d_buf = bytearray(S * S * 3)
    r_buf = bytearray(S * S)
    h_buf = bytearray(S * S)

    freq = 16.0 * math.pi * 2.0 / S  # 16 weave repeats across tile
    sub_freq = 4.0  # 4 fine wires per bundle

    for y in range(S):
        for x in range(S):
            # Diagonal weave coordinates (45 deg)
            u = (x + y) * freq
            v = (x - y) * freq

            # Bundle profile
            su = math.sin(u)
            sv = math.sin(v)
            cu = math.cos(u)
            cv = math.cos(v)

            # Over-under alternation
            cell_u = int(math.floor((x + y) * (16.0 / S)))
            cell_v = int(math.floor((x - y) * (16.0 / S)))
            u_on_top = ((cell_u + cell_v) & 1) == 0

            # Fine wire strands inside each ribbon bundle
            strand_u = 0.5 + 0.5 * math.sin(u * sub_freq)
            strand_v = 0.5 + 0.5 * math.sin(v * sub_freq)

            arch_u = max(0.0, abs(cu))
            arch_v = max(0.0, abs(cv))

            if u_on_top:
                wave = 0.55 + 0.45 * math.sin(v * 0.5 + 0.0)
                top_h = (0.35 + 0.65 * arch_u) * (0.72 + 0.28 * strand_u)
                under_h = (0.15 + 0.42 * arch_v) * (0.75 + 0.25 * strand_v)
                h_val = max(top_h, under_h * 0.72)
                is_crest = top_h >= under_h
                strand_var = strand_u if is_crest else strand_v
            else:
                top_h = (0.35 + 0.65 * arch_v) * (0.72 + 0.28 * strand_v)
                under_h = (0.15 + 0.42 * arch_u) * (0.75 + 0.25 * strand_u)
                h_val = max(top_h, under_h * 0.72)
                is_crest = top_h >= under_h
                strand_var = strand_v if is_crest else strand_u

            # Micro grain
            jitter = (rng.random() - 0.5) * 0.04
            h_clamped = max(0.0, min(1.0, h_val + jitter))

            # Dark crevice ambient occlusion between strands
            ao = max(0.18, min(1.0, 0.20 + 0.85 * (h_clamped ** 1.35)))
            # Warm copper-bronze alloy variation
            warm = 0.88 + 0.22 * strand_var
            cr = int(max(0, min(255, 214 * ao * warm)))
            cg = int(max(0, min(255, 118 * ao * (0.94 + 0.12 * strand_var))))
            cb = int(max(0, min(255, 62 * ao * (0.92 + 0.10 * strand_var))))

            # Shiny copper crowns (0.22 -> 56), rougher matte crevices (0.72 -> 184)
            rough = int(max(42, min(200, 184 - (h_clamped ** 1.2) * 128)))

            idx = y * S + x
            j = idx * 3
            d_buf[j] = cr
            d_buf[j + 1] = cg
            d_buf[j + 2] = cb
            r_buf[idx] = rough
            h_buf[idx] = int(h_clamped * 255)

    albedo = Image.frombytes("RGB", (S, S), bytes(d_buf))
    rough_img = Image.frombytes("L", (S, S), bytes(r_buf))
    height_img = Image.frombytes("L", (S, S), bytes(h_buf))
    normal_img = height_to_normal(height_img, strength=4.2)

    albedo.save(os.path.join(OUT_DIR, "T_Tool_CopperBraid_D.png"))
    rough_img.save(os.path.join(OUT_DIR, "T_Tool_CopperBraid_R.png"))
    normal_img.save(os.path.join(OUT_DIR, "T_Tool_CopperBraid_N.png"))
    print("Generated T_Tool_CopperBraid_{D,R,N}.png")


def generate_syringe_barrel() -> None:
    """
    1024x1024 cylindrical wrap for 10cc rosin flux syringe barrel.
    V=0..1 maps bottom (Luer neck) to top (finger flange).
    """
    S = 1024
    rng = random.Random(202)
    albedo = Image.new("RGB", (S, S), (206, 208, 210))
    rough = Image.new("L", (S, S), 74)  # glossy molded polypropylene (~0.29)
    height = Image.new("L", (S, S), 128)

    da = ImageDraw.Draw(albedo)
    dr = ImageDraw.Draw(rough)
    dh = ImageDraw.Draw(height)

    # Note: top of image (y=0) is V=1 (finger flange end); bottom (y=S) is V=0 (needle neck).
    # Fill rich amber rosin paste in lower 72% of barrel, frosted translucent headspace in upper 28%.
    fill_line_y = int(S * 0.28)
    for y in range(S):
        if y >= fill_line_y:
            # Rich warm amber honey-rosin gradient through translucent barrel wall
            t = (y - fill_line_y) / max(1, S - fill_line_y)
            r = int(172 - 22 * t)
            g = int(96 - 18 * t)
            b = int(20 - 8 * t)
            # Meniscus band near top of fill
            if abs(y - fill_line_y) < 10:
                m = 1.0 - abs(y - fill_line_y) / 10.0
                r = int(r * (1.0 - 0.25 * m) + 210 * 0.25 * m)
                g = int(g * (1.0 - 0.25 * m) + 150 * 0.25 * m)
                b = int(b * (1.0 - 0.25 * m) + 55 * 0.25 * m)
            da.line([(0, y), (S, y)], fill=(r, g, b))
            dr.line([(0, y), (S, y)], fill=64)
        else:
            # Frosted semi-clear polypropylene upper barrel
            t = y / max(1, fill_line_y)
            v = int(196 - 18 * t)
            da.line([(0, y), (S, y)], fill=(v, v + 2, v + 4))
            dr.line([(0, y), (S, y)], fill=86)

    # Subtle vertical molding seam lines tucked away from label panels
    for sx in (24, int(S * 0.5) + 24):
        da.line([(sx, 0), (sx, S)], fill=(140, 120, 96), width=2)
        dh.line([(sx, 0), (sx, S)], fill=148, width=2)

    # Fine surface micro-variation
    for _ in range(9000):
        px = rng.randint(0, S - 1)
        py = rng.randint(0, S - 1)
        cur = albedo.getpixel((px, py))
        dv = rng.randint(-6, 6)
        albedo.putpixel((px, py), (max(0, min(255, cur[0] + dv)), max(0, min(255, cur[1] + dv)), max(0, min(255, cur[2] + dv))))

    # Printed volumetric graduation scale (0..10 mL) along front & side faces
    f_num = load_font(34, bold=True)
    f_lbl = load_font(38, bold=True)
    f_sm = load_font(26, bold=True)
    ink = (20, 22, 26)
    ink_light = (232, 234, 236)

    scale_y0 = int(S * 0.12)
    scale_y1 = int(S * 0.90)
    span = scale_y1 - scale_y0

    for x_anchor in (140, 652):
        # Vertical spine line
        da.line([(x_anchor, scale_y0), (x_anchor, scale_y1)], fill=ink, width=4)
        for step in range(51):
            frac = step / 50.0  # 0 at top (10cc), 1 at bottom (0cc)
            yy = int(scale_y0 + frac * span)
            val = 10 - (step / 5.0)
            if step % 5 == 0:
                tick_len = 56
                da.line([(x_anchor, yy), (x_anchor + tick_len, yy)], fill=ink, width=5)
                dh.line([(x_anchor, yy), (x_anchor + tick_len, yy)], fill=152, width=3)
                if int(val) > 0:
                    da.text((x_anchor + 66, yy - 18), f"{int(val)}", fill=ink, font=f_num)
            else:
                da.line([(x_anchor, yy), (x_anchor + 28, yy)], fill=ink, width=3)
        da.text((x_anchor + 60, scale_y0 - 46), "cc / mL", fill=ink, font=f_sm)

    # Technical label print strip on the two opposite sides
    for lx in (350, 862):
        lbl_img = Image.new("RGBA", (720, 180), (0, 0, 0, 0))
        ld = ImageDraw.Draw(lbl_img)
        ld.rounded_rectangle([8, 8, 712, 172], radius=14, fill=(18, 22, 28, 248), outline=(245, 138, 22, 255), width=5)
        ld.text((34, 24), "NC-559-ASM", fill=(248, 152, 28, 255), font=f_lbl)
        ld.text((34, 78), "NO-CLEAN ROSIN FLUX", fill=ink_light + (255,), font=f_sm)
        ld.text((34, 118), "TACKY PASTE  •  10cc  •  HALOGEN-FREE", fill=(185, 194, 202, 255), font=load_font(22, bold=True))
        # Rotate vertical along syringe barrel
        rot = lbl_img.rotate(90, expand=True)
        albedo.paste(rot, (lx - rot.width // 2, int(S * 0.52) - rot.height // 2), rot)

    normal_img = height_to_normal(height, strength=2.0)
    albedo.save(os.path.join(OUT_DIR, "T_Tool_Syringe_D.png"))
    rough.save(os.path.join(OUT_DIR, "T_Tool_Syringe_R.png"))
    normal_img.save(os.path.join(OUT_DIR, "T_Tool_Syringe_N.png"))
    print("Generated T_Tool_Syringe_{D,R,N}.png")


def generate_grip_rubber() -> None:
    """Tileable 1024x1024 micro-diamond knurled dark charcoal elastomer grip."""
    S = 1024
    rng = random.Random(303)
    d_buf = bytearray(S * S * 3)
    r_buf = bytearray(S * S)
    h_buf = bytearray(S * S)

    freq = 48.0 * math.pi * 2.0 / S
    for y in range(S):
        for x in range(S):
            u = (x + y) * freq
            v = (x - y) * freq
            # Crisp diamond knurl pyramid
            pu = abs((u / math.pi) % 2.0 - 1.0)
            pv = abs((v / math.pi) % 2.0 - 1.0)
            knurl = max(0.0, min(1.0, 1.0 - max(pu, pv)))
            # Micro-stipple noise
            stip = (rng.random() - 0.5) * 0.14
            h = max(0.0, min(1.0, 0.18 + 0.72 * (knurl ** 0.85) + stip))

            # Subtle charcoal albedo AO (dark matte rubber RGB ~14..28)
            base = 12 + int(h * 16)
            cr = base
            cg = base + 2
            cb = base + 5

            # Matte EPDM/silicone rubber roughness 0.65..0.85 (166..218)
            rough = int(218 - h * 52)

            idx = y * S + x
            j = idx * 3
            d_buf[j] = max(0, min(255, cr))
            d_buf[j + 1] = max(0, min(255, cg))
            d_buf[j + 2] = max(0, min(255, cb))
            r_buf[idx] = max(145, min(230, rough))
            h_buf[idx] = int(h * 255)

    albedo = Image.frombytes("RGB", (S, S), bytes(d_buf))
    rough_img = Image.frombytes("L", (S, S), bytes(r_buf))
    height_img = Image.frombytes("L", (S, S), bytes(h_buf))
    normal_img = height_to_normal(height_img, strength=3.6)

    albedo.save(os.path.join(OUT_DIR, "T_Tool_GripRubber_D.png"))
    rough_img.save(os.path.join(OUT_DIR, "T_Tool_GripRubber_R.png"))
    normal_img.save(os.path.join(OUT_DIR, "T_Tool_GripRubber_N.png"))
    print("Generated T_Tool_GripRubber_{D,R,N}.png")


def main() -> None:
    generate_copper_braid()
    generate_syringe_barrel()
    generate_grip_rubber()
    print(f"All tool PBR textures generated in {OUT_DIR}")


if __name__ == "__main__":
    main()
