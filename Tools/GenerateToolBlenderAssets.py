"""
Blender 5.3 headless procedural mesh generator for CircuitScraper workbench tools & upgraded DMM.
Generates 19 high-detail, smooth-shaded, beveled, UV-mapped FBX meshes into Assets/Meshes/Tools/
AND upgrades Assets/Meshes/SM_DMM_Body.fbx, SM_DMM_Dial.fbx, and SM_Probe_Handle.fbx.

Scale & Axis Convention (exact match to Tools/GenerateBlenderAssets.py):
  - 1 Blender unit = 1 cm (scene scale_length = 0.01)
  - Export: global_scale=1.0, apply_scale_options='FBX_SCALE_ALL', axis_forward='-Y', axis_up='Z'
  - Note: Blender (+X, +Y, +Z) -> UE (+X, -Y, +Z).
"""

import math
import os
import bpy
import bmesh
from mathutils import Euler, Matrix, Vector


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS_OUT_DIR = os.path.join(ROOT, "Assets", "Meshes", "Tools")
DMM_OUT_DIR = os.path.join(ROOT, "Assets", "Meshes")
os.makedirs(TOOLS_OUT_DIR, exist_ok=True)
os.makedirs(DMM_OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = 'METRIC'
    bpy.context.scene.unit_settings.scale_length = 0.01


def make_mat(name: str, color=(0.5, 0.5, 0.5, 1.0)):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name=name)
        mat.diffuse_color = color
    return mat


def set_smooth_faces(faces, smooth=True):
    for f in faces:
        f.smooth = smooth


def add_box(bm, center, size, bevel_amt=0.0, bevel_segs=2, mat_idx=0, rot_euler=(0, 0, 0), smooth=False):
    geom = bmesh.ops.create_cube(bm, size=1.0)
    verts = geom["verts"]
    rot_m = Euler(rot_euler, 'XYZ').to_matrix().to_4x4() if rot_euler != (0, 0, 0) else Matrix.Identity(4)
    mat_scale = Matrix.Diagonal((size[0], size[1], size[2], 1.0))
    bmesh.ops.transform(bm, matrix=Matrix.Translation(center) @ rot_m @ mat_scale, verts=verts)

    edges = list({e for v in verts for e in v.link_edges})
    faces = list({f for v in verts for f in v.link_faces})
    for f in faces:
        f.material_index = mat_idx
        f.smooth = smooth

    if bevel_amt > 0.0:
        res = bmesh.ops.bevel(
            bm, geom=edges, offset=bevel_amt, segments=bevel_segs,
            profile=0.5, affect='EDGES', clamp_overlap=True
        )
        for f in res.get("faces", []):
            f.material_index = mat_idx
            f.smooth = smooth
    return verts


def add_cylinder(bm, center, radius, depth, segs=32, rot_euler=(0, 0, 0), bevel_amt=0.0, bevel_segs=2, mat_idx=0, smooth=True, cap_ends=True):
    geom = bmesh.ops.create_cone(
        bm, cap_ends=cap_ends, cap_tris=False, segments=segs,
        radius1=radius, radius2=radius, depth=depth
    )
    verts = geom["verts"]
    rot_m = Euler(rot_euler, 'XYZ').to_matrix().to_4x4() if rot_euler != (0, 0, 0) else Matrix.Identity(4)
    bmesh.ops.transform(bm, matrix=Matrix.Translation(center) @ rot_m, verts=verts)
    faces = list({f for v in verts for f in v.link_faces})
    for f in faces:
        f.material_index = mat_idx
        f.smooth = smooth and (abs(f.normal.z) < 0.92 if rot_euler == (0, 0, 0) else True)
    if bevel_amt > 0.0 and cap_ends:
        # Bevel rim edges between side and cap faces (faces with sharply differing normals)
        rim_edges = []
        for e in {e for v in verts for e in v.link_edges}:
            if len(e.link_faces) == 2:
                dot = e.link_faces[0].normal.dot(e.link_faces[1].normal)
                if dot < 0.45:
                    rim_edges.append(e)
        if rim_edges:
            res = bmesh.ops.bevel(
                bm, geom=rim_edges, offset=bevel_amt, segments=bevel_segs,
                profile=0.5, affect='EDGES', clamp_overlap=True
            )
            for f in res.get("faces", []):
                f.material_index = mat_idx
                f.smooth = smooth
    return verts


def add_lathe(bm, profile_rz, segs=36, mat_idx=0, cap_bottom=True, cap_top=True, smooth=True, center=(0, 0, 0), rot_euler=(0, 0, 0), uv_mode=None, uv_v_range=None):
    """
    Revolves a list of (radius, z) points around the Z axis.
    Supports optional per-ring material index if element is (r, z, m_idx).
    Returns created faces.
    """
    rot_m = Euler(rot_euler, 'XYZ').to_matrix().to_4x4() if rot_euler != (0, 0, 0) else Matrix.Identity(4)
    xf = Matrix.Translation(center) @ rot_m

    rings = []
    ring_mats = []
    for pt in profile_rz:
        if len(pt) == 3:
            r, z, m = pt
        else:
            r, z = pt
            m = mat_idx
        ring_mats.append(m)
        ring = []
        for i in range(segs):
            ang = (2.0 * math.pi * i) / segs
            p = xf @ Vector((r * math.cos(ang), r * math.sin(ang), z))
            ring.append(bm.verts.new(p))
        rings.append(ring)

    z_vals = [pt[1] for pt in profile_rz]
    z_min = uv_v_range[0] if uv_v_range else min(z_vals)
    z_max = uv_v_range[1] if uv_v_range else max(z_vals)
    z_span = max(1e-5, z_max - z_min)

    uv_layer = bm.loops.layers.uv.verify()
    created_faces = []

    for ri in range(len(rings) - 1):
        r0 = rings[ri]
        r1 = rings[ri + 1]
        m = ring_mats[ri]
        v0_uv = max(0.0, min(1.0, (z_vals[ri] - z_min) / z_span))
        v1_uv = max(0.0, min(1.0, (z_vals[ri + 1] - z_min) / z_span))
        for i in range(segs):
            ni = (i + 1) % segs
            try:
                f = bm.faces.new((r0[i], r0[ni], r1[ni], r1[i]))
            except ValueError:
                continue
            f.material_index = m
            f.smooth = smooth
            created_faces.append(f)
            if uv_mode == "cyl":
                u0 = i / segs
                u1 = (i + 1) / segs
                f.loops[0][uv_layer].uv = (u0, v0_uv)
                f.loops[1][uv_layer].uv = (u1, v0_uv)
                f.loops[2][uv_layer].uv = (u1, v1_uv)
                f.loops[3][uv_layer].uv = (u0, v1_uv)

    if cap_bottom and profile_rz[0][0] > 1e-4:
        try:
            fb = bm.faces.new(list(reversed(rings[0])))
            fb.material_index = ring_mats[0]
            fb.smooth = False
            created_faces.append(fb)
        except ValueError:
            pass
    if cap_top and profile_rz[-1][0] > 1e-4:
        try:
            ft = bm.faces.new(rings[-1])
            ft.material_index = ring_mats[-1]
            ft.smooth = False
            created_faces.append(ft)
        except ValueError:
            pass

    return created_faces


def add_hollow_tube(bm, r_in_bot, r_out_bot, r_in_top, r_out_top, z_bot, z_top, segs=36, mat_idx=0, center=(0, 0, 0)):
    """Closed hollow tapered tube (open bore along Z, thick chamfered lips)."""
    eps = min(0.06, (z_top - z_bot) * 0.08)
    profile = [
        (r_in_bot, z_bot, mat_idx),
        (r_out_bot, z_bot, mat_idx),
        (r_out_bot + (r_out_top - r_out_bot) * 0.05, z_bot + eps, mat_idx),
        (r_out_top, z_top - eps, mat_idx),
        (r_out_top, z_top, mat_idx),
        (r_in_top, z_top, mat_idx),
        (r_in_top, z_top - eps, mat_idx),
        (r_in_bot, z_bot + eps, mat_idx),
        (r_in_bot, z_bot, mat_idx),
    ]
    return add_lathe(bm, profile, segs=segs, mat_idx=mat_idx, cap_bottom=False, cap_top=False, smooth=True, center=center)


def add_knurl_ring(bm, z_center, radius, depth, num_teeth=24, tooth_depth=0.05, mat_idx=0, center_xy=(0, 0)):
    """Builds a real 3D fluted/knurled machined collar ring."""
    segs = num_teeth * 2
    rings = []
    for dz in (-depth * 0.5, -depth * 0.42, depth * 0.42, depth * 0.5):
        chamfer = 0.7 if abs(dz) > depth * 0.45 else 1.0
        ring = []
        for i in range(segs):
            ang = (2.0 * math.pi * i) / segs
            r = radius + (tooth_depth * chamfer if (i % 2 == 0) else 0.0)
            ring.append(bm.verts.new(Vector((center_xy[0] + r * math.cos(ang), center_xy[1] + r * math.sin(ang), z_center + dz))))
        rings.append(ring)
    for ri in range(len(rings) - 1):
        for i in range(segs):
            ni = (i + 1) % segs
            f = bm.faces.new((rings[ri][i], rings[ri][ni], rings[ri + 1][ni], rings[ri + 1][i]))
            f.material_index = mat_idx
            f.smooth = False
    fb = bm.faces.new(list(reversed(rings[0])))
    fb.material_index = mat_idx
    ft = bm.faces.new(rings[-1])
    ft.material_index = mat_idx


def apply_box_uv(bm, scale=0.5, skip_mat_indices=None):
    uv_layer = bm.loops.layers.uv.verify()
    skip = skip_mat_indices or set()
    for f in bm.faces:
        if f.material_index in skip:
            continue
        n = f.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop in f.loops:
            co = loop.vert.co
            if az >= ax and az >= ay:
                loop[uv_layer].uv = (co.x * scale, co.y * scale)
            elif ax >= ay:
                loop[uv_layer].uv = (co.y * scale, co.z * scale)
            else:
                loop[uv_layer].uv = (co.x * scale, co.z * scale)


def apply_cyl_uv_for_mat(bm, mat_idx, z_min, z_max, u_tile=1.0, v_tile=1.0, axis='Z'):
    uv_layer = bm.loops.layers.uv.verify()
    z_span = max(1e-5, z_max - z_min)
    for f in bm.faces:
        if f.material_index != mat_idx:
            continue
        us = []
        vs = []
        for loop in f.loops:
            co = loop.vert.co
            if axis == 'Z':
                ang = math.atan2(co.y, co.x)
                v = (co.z - z_min) / z_span
            else:
                ang = math.atan2(co.z, co.y)
                v = (co.x - z_min) / z_span
            u = (ang + math.pi) / (2.0 * math.pi)
            us.append(u)
            vs.append(v)
        # Fix seam wrap across +-pi
        if max(us) - min(us) > 0.5:
            us = [u + 1.0 if u < 0.5 else u for u in us]
        for loop, u, v in zip(f.loops, us, vs):
            loop[uv_layer].uv = (u * u_tile, v * v_tile)


def finish_and_export(name: str, bm: bmesh.types.BMesh, mats: list, out_dir: str):
    mesh = bpy.data.meshes.new(name)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    for m in mats:
        obj.data.materials.append(m)

    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj

    out_path = os.path.join(out_dir, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=1.0,
        apply_scale_options='FBX_SCALE_ALL',
        axis_forward='-Y',
        axis_up='Z',
        mesh_smooth_type='FACE',
        use_mesh_modifiers=True,
    )
    print(f"Exported {out_path}")
    bpy.data.objects.remove(obj, do_unlink=True)


# ==============================================================================
# TOOL 3: SOLDERING IRON (Hakko FX-888D / TS100 precision iron)
# ==============================================================================
def build_iron_tip():
    bm = bmesh.new()
    # Exact contact tip at (0,0,0), pointing -Z
    profile = [
        (0.015, 0.0),
        (0.065, 0.14),
        (0.145, 0.50),
        (0.220, 0.95),
        (0.235, 1.02),
        (0.235, 2.55),
        (0.295, 2.65),
        (0.295, 2.95),
    ]
    add_lathe(bm, profile, segs=32, mat_idx=0, cap_bottom=True, cap_top=True, smooth=True)
    apply_box_uv(bm, 0.8)
    finish_and_export("SM_Tool_Iron_Tip", bm, [make_mat("SolderTip")], TOOLS_OUT_DIR)


def build_iron_body():
    # Slots: 0=PolymerDark, 1=GripRubber, 2=StainlessSteel, 3=AmberLED
    bm = bmesh.new()
    # Stainless heater barrel with cooling slots & tapered nose cone
    barrel_profile = [
        (0.26, 2.85, 2),
        (0.35, 2.95, 2),
        (0.35, 4.10, 2),
        (0.31, 4.16, 2),
        (0.31, 4.30, 2),
        (0.35, 4.36, 2),
        (0.35, 5.10, 2),
        (0.31, 5.16, 2),
        (0.31, 5.30, 2),
        (0.35, 5.36, 2),
        (0.35, 6.35, 2),
        (0.49, 6.45, 2),
    ]
    add_lathe(bm, barrel_profile, segs=36, mat_idx=2, cap_bottom=True, cap_top=False, smooth=True)
    # 24-flute knurled stainless barrel retaining nut
    add_knurl_ring(bm, z_center=6.78, radius=0.53, depth=0.72, num_teeth=24, tooth_depth=0.055, mat_idx=2)

    # Heat-break collar + recessed amber power indicator ring
    collar_profile = [
        (0.48, 7.14, 0),
        (0.56, 7.22, 0),
        (0.56, 7.36, 3),
        (0.545, 7.37, 3),
        (0.545, 7.47, 3),
        (0.56, 7.48, 0),
        (0.68, 7.56, 0),
    ]
    add_lathe(bm, collar_profile, segs=36, mat_idx=0, cap_bottom=False, cap_top=False, smooth=True)

    # Contoured ergonomic silicone grip + flared finger guard (Slot 1, cyl UV)
    grip_profile = [
        (0.68, 7.56, 1),
        (0.89, 7.72, 1),
        (0.88, 7.98, 1),
        (0.76, 8.20, 1),
    ]
    # 7 sculpted ergonomic grip grooves along sleeve
    z_g = 8.20
    for i in range(7):
        r_hi = 0.785 - i * 0.008
        r_lo = r_hi - 0.048
        grip_profile.extend([
            (r_hi, z_g + 0.16, 1),
            (r_hi, z_g + 0.42, 1),
            (r_lo, z_g + 0.50, 1),
            (r_lo, z_g + 0.56, 1),
        ])
        z_g += 0.58
    grip_profile.append((0.72, 12.40, 1))
    add_lathe(bm, grip_profile, segs=36, mat_idx=1, cap_bottom=False, cap_top=False, smooth=True, uv_mode="cyl", uv_v_range=(7.56, 12.40))

    # Tapered satin polymer rear barrel
    rear_profile = [
        (0.72, 12.40, 0),
        (0.70, 12.50, 0),
        (0.69, 13.75, 0),
        (0.63, 14.85, 0),
        (0.54, 15.20, 0),
    ]
    add_lathe(bm, rear_profile, segs=36, mat_idx=0, cap_bottom=False, cap_top=True, smooth=True)

    # Subtle side flat emblem boss on handle
    add_box(bm, (0.0, 0.67, 13.65), (0.34, 0.12, 1.55), bevel_amt=0.03, bevel_segs=2, mat_idx=2)

    # 6-rib segmented flexible strain-relief boot
    boot_profile = [(0.52, 15.18, 0)]
    for i in range(6):
        zb = 15.22 + i * 0.29
        r_outer = 0.49 - i * 0.040
        r_inner = r_outer - 0.075
        boot_profile.extend([
            (r_outer, zb, 0),
            (r_outer, zb + 0.15, 0),
            (r_inner, zb + 0.18, 0),
            (r_inner, zb + 0.27, 0),
        ])
    boot_profile.append((0.23, 17.02, 0))
    add_lathe(bm, boot_profile, segs=28, mat_idx=0, cap_bottom=False, cap_top=True, smooth=True)

    apply_box_uv(bm, 0.45, skip_mat_indices={1})
    apply_cyl_uv_for_mat(bm, 1, 7.56, 12.40, u_tile=2.0, v_tile=2.0)
    finish_and_export(
        "SM_Tool_Iron_Body",
        bm,
        [make_mat("PolymerDark"), make_mat("GripRubber"), make_mat("StainlessSteel"), make_mat("AmberLED")],
        TOOLS_OUT_DIR,
    )


# ==============================================================================
# TOOL 4: HOT AIR REWORK GUN (Quick 861DW / Atten ST-862D style)
# ==============================================================================
def build_hotair_nozzle():
    bm = bmesh.new()
    # Hollow tapered stainless bayonet air nozzle (Z=0..3.6)
    add_hollow_tube(bm, r_in_bot=0.39, r_out_bot=0.47, r_in_top=0.46, r_out_top=0.55, z_bot=0.0, z_top=2.25, segs=36, mat_idx=0)
    # Flared bayonet mounting collar
    add_hollow_tube(bm, r_in_bot=0.52, r_out_bot=0.80, r_in_top=0.68, r_out_top=0.88, z_bot=2.20, z_top=3.55, segs=36, mat_idx=0)
    # Side clamping screw lug & bolt head
    add_box(bm, (0.94, 0.0, 2.95), (0.36, 0.38, 0.48), bevel_amt=0.04, bevel_segs=2, mat_idx=0)
    add_cylinder(bm, (1.16, 0.0, 2.95), 0.14, 0.18, segs=18, rot_euler=(0, math.pi * 0.5, 0), bevel_amt=0.02, mat_idx=0)
    apply_box_uv(bm, 0.6)
    finish_and_export("SM_Tool_HotAir_Nozzle", bm, [make_mat("HeatBluedSteel")], TOOLS_OUT_DIR)


def build_hotair_heater_core():
    bm = bmesh.new()
    # Ceramic cross-core recessed inside nozzle bore (Z=0.55..2.3)
    add_box(bm, (0, 0, 1.45), (0.58, 0.08, 1.65), mat_idx=0)
    add_box(bm, (0, 0, 1.45), (0.08, 0.58, 1.65), mat_idx=0)
    # 5 glowing helical nichrome coils
    turns = 5
    steps = turns * 18
    r_coil = 0.30
    prev_p = None
    for i in range(steps + 1):
        t = i / steps
        ang = t * turns * 2.0 * math.pi
        z = 0.58 + t * 1.55
        p = Vector((r_coil * math.cos(ang), r_coil * math.sin(ang), z))
        if prev_p is not None:
            mid = (p + prev_p) * 0.5
            d = p - prev_p
            q = Vector((0, 0, 1)).rotation_difference(d.normalized())
            geom = bmesh.ops.create_cone(bm, cap_ends=False, segments=8, radius1=0.036, radius2=0.036, depth=d.length * 1.15)
            bmesh.ops.transform(bm, matrix=Matrix.Translation(mid) @ q.to_matrix().to_4x4(), verts=geom["verts"])
            for f in {f for v in geom["verts"] for f in v.link_faces}:
                f.material_index = 0
                f.smooth = True
        prev_p = p
    apply_box_uv(bm, 1.0)
    finish_and_export("SM_Tool_HotAir_HeaterCore", bm, [make_mat("HeaterGlow")], TOOLS_OUT_DIR)


def build_hotair_body():
    # Slots: 0=PolymerDark, 1=GripRubber, 2=StainlessSteel, 3=RedLED
    bm = bmesh.new()
    # Perforated stainless heat-shield shroud (Z=3.45..6.3)
    shroud_profile = [
        (0.78, 3.40, 2),
        (0.96, 3.55, 2),
        (1.06, 4.10, 2),
        (1.08, 4.75, 2),
        (1.02, 4.82, 2),
        (1.02, 4.98, 2),
        (1.10, 5.05, 2),
        (1.14, 5.55, 2),
        (1.04, 5.62, 2),
        (1.04, 5.76, 2),
        (1.18, 5.86, 2),
        (1.24, 6.32, 2),
    ]
    add_lathe(bm, shroud_profile, segs=40, mat_idx=2, cap_bottom=True, cap_top=False, smooth=True)

    # Thermal caution collar + subtle red ring
    collar_profile = [
        (1.24, 6.32, 0),
        (1.38, 6.40, 0),
        (1.38, 6.50, 3),
        (1.35, 6.51, 3),
        (1.35, 6.66, 3),
        (1.38, 6.67, 0),
        (1.44, 6.78, 0),
    ]
    add_lathe(bm, collar_profile, segs=40, mat_idx=0, cap_bottom=False, cap_top=False, smooth=True)

    # Contoured ergonomic silicone grip sleeve (Z=6.78..12.6)
    grip_profile = [(1.44, 6.78, 1), (1.50, 7.10, 1)]
    zg = 7.20
    for i in range(6):
        r_hi = 1.50 - i * 0.015
        r_lo = r_hi - 0.065
        grip_profile.extend([
            (r_hi, zg + 0.14, 1),
            (r_hi, zg + 0.56, 1),
            (r_lo, zg + 0.64, 1),
            (r_lo, zg + 0.72, 1),
        ])
        zg += 0.78
    grip_profile.extend([(1.36, 12.15, 1), (1.30, 12.60, 1)])
    add_lathe(bm, grip_profile, segs=40, mat_idx=1, cap_bottom=False, cap_top=False, smooth=True, uv_mode="cyl", uv_v_range=(6.78, 12.60))

    # Rear polymer motor housing with intake vent ribs
    rear_profile = [(1.30, 12.60, 0), (1.28, 13.00, 0)]
    for i in range(4):
        zr = 13.05 + i * 0.44
        r_b = 1.27 - i * 0.045
        rear_profile.extend([
            (r_b, zr, 0),
            (r_b - 0.08, zr + 0.08, 0),
            (r_b - 0.08, zr + 0.24, 0),
            (r_b - 0.03, zr + 0.30, 0),
        ])
    rear_profile.extend([(1.06, 14.95, 0), (0.94, 15.40, 0)])
    add_lathe(bm, rear_profile, segs=40, mat_idx=0, cap_bottom=False, cap_top=True, smooth=True)

    # Side rocker power switch boss
    add_box(bm, (0.0, 1.44, 8.85), (0.68, 0.26, 1.35), bevel_amt=0.06, bevel_segs=2, mat_idx=0)
    add_box(bm, (0.0, 1.56, 8.85), (0.44, 0.16, 0.92), bevel_amt=0.03, bevel_segs=2, mat_idx=3)

    # Ribbed hose strain-relief boot (Z=15.38..17.10)
    boot_profile = [(0.92, 15.38, 0)]
    for i in range(6):
        zb = 15.42 + i * 0.28
        ro = 0.88 - i * 0.055
        boot_profile.extend([
            (ro, zb, 0),
            (ro, zb + 0.14, 0),
            (ro - 0.09, zb + 0.17, 0),
            (ro - 0.09, zb + 0.25, 0),
        ])
    boot_profile.append((0.55, 17.12, 0))
    add_lathe(bm, boot_profile, segs=32, mat_idx=0, cap_bottom=False, cap_top=True, smooth=True)

    apply_box_uv(bm, 0.35, skip_mat_indices={1})
    apply_cyl_uv_for_mat(bm, 1, 6.78, 12.60, u_tile=2.5, v_tile=2.5)
    finish_and_export(
        "SM_Tool_HotAir_Body",
        bm,
        [make_mat("PolymerDark"), make_mat("GripRubber"), make_mat("StainlessSteel"), make_mat("RedLED")],
        TOOLS_OUT_DIR,
    )


def build_hotair_ring():
    bm = bmesh.new()
    # Thin circular annulus reticle: outer r=50.0, inner r=45.5, height=1.0
    add_hollow_tube(bm, r_in_bot=45.5, r_out_bot=50.0, r_in_top=45.5, r_out_top=50.0, z_bot=-0.5, z_top=0.5, segs=64, mat_idx=0)
    apply_box_uv(bm, 0.02)
    finish_and_export("SM_Tool_HotAir_Ring", bm, [make_mat("ThermalRing")], TOOLS_OUT_DIR)


# ==============================================================================
# TOOL 5: DESOLDERING PUMP (Engineer SS-02 machined aluminum solder sucker)
# ==============================================================================
def build_pump_nozzle():
    # Slots: 0=PTFEWhite, 1=StainlessSteel
    bm = bmesh.new()
    # Hollow cream-white tapered PTFE silicone tip (Z=0..2.1)
    add_hollow_tube(bm, r_in_bot=0.11, r_out_bot=0.19, r_in_top=0.22, r_out_top=0.46, z_bot=0.0, z_top=2.12, segs=32, mat_idx=0)
    # Machined stainless tapered nose collar (Z=2.0..2.9)
    nose_profile = [
        (0.45, 2.02, 1),
        (0.62, 2.15, 1),
        (0.84, 2.40, 1),
        (0.86, 2.92, 1),
    ]
    add_lathe(bm, nose_profile, segs=36, mat_idx=1, cap_bottom=True, cap_top=True, smooth=True)
    add_knurl_ring(bm, z_center=2.66, radius=0.84, depth=0.38, num_teeth=24, tooth_depth=0.045, mat_idx=1)
    apply_box_uv(bm, 0.6)
    finish_and_export("SM_Tool_Pump_Nozzle", bm, [make_mat("PTFEWhite"), make_mat("StainlessSteel")], TOOLS_OUT_DIR)


def build_pump_body():
    # Slots: 0=AnodizedTeal, 1=PolymerDark, 2=StainlessSteel
    bm = bmesh.new()
    # Anodized teal CNC aluminum vacuum cylinder (Z=2.85..12.15) with twin grip rings & flange
    body_profile = [
        (0.82, 2.85, 0),
        (0.88, 2.95, 0),
        (0.88, 5.20, 0),
        (0.82, 5.28, 0),
        (0.82, 5.42, 0),
        (0.89, 5.50, 0),
        (0.89, 8.10, 0),
        (1.12, 8.20, 0),   # finger-guard flange
        (1.12, 8.46, 0),
        (0.89, 8.56, 0),
        (0.89, 10.60, 0),
        (0.82, 10.68, 0),
        (0.82, 10.82, 0),
        (0.88, 10.90, 0),
        (0.88, 12.15, 0),
    ]
    add_lathe(bm, body_profile, segs=36, mat_idx=0, cap_bottom=True, cap_top=True, smooth=True)

    # 12 subtle longitudinal CNC flutes along upper grip section
    for i in range(12):
        ang = (2.0 * math.pi * i) / 12.0
        fx = 0.875 * math.cos(ang)
        fy = 0.875 * math.sin(ang)
        add_box(bm, (fx, fy, 9.58), (0.10, 0.14, 1.85), bevel_amt=0.02, mat_idx=0, rot_euler=(0, 0, ang))

    # Ergonomic black polymer side trigger housing + textured release button
    add_box(bm, (0.0, 0.90, 6.85), (0.64, 0.34, 1.65), bevel_amt=0.07, bevel_segs=2, mat_idx=1)
    add_cylinder(bm, (0.0, 1.12, 6.85), 0.25, 0.28, segs=24, rot_euler=(math.pi * 0.5, 0, 0), bevel_amt=0.03, mat_idx=2)

    # Threaded matte-black rear end cap (Z=12.12..12.82)
    cap_profile = [
        (0.84, 12.12, 1),
        (0.92, 12.20, 1),
        (0.92, 12.70, 1),
        (0.82, 12.82, 1),
        (0.36, 12.82, 1),
    ]
    add_lathe(bm, cap_profile, segs=36, mat_idx=1, cap_bottom=True, cap_top=True, smooth=True)

    apply_box_uv(bm, 0.4)
    finish_and_export(
        "SM_Tool_Pump_Body",
        bm,
        [make_mat("AnodizedTeal"), make_mat("PolymerDark"), make_mat("StainlessSteel")],
        TOOLS_OUT_DIR,
    )


def build_pump_plunger():
    # Origin (0,0,0) = rear cap exit point (Z=12.6 in PumpRoot)
    # Slots: 0=StainlessSteel, 1=PolymerDark
    bm = bmesh.new()
    shaft_profile = [
        (0.28, -2.20, 0),
        (0.28, 1.85, 0),
        (0.42, 1.95, 0),
        (0.42, 2.38, 0),
        (0.30, 2.48, 0),
    ]
    add_lathe(bm, shaft_profile, segs=28, mat_idx=0, cap_bottom=True, cap_top=False, smooth=True)

    # Sculpted concave thumb cap
    cap_profile = [
        (0.30, 2.45, 1),
        (0.70, 2.60, 1),
        (0.80, 2.75, 1),
        (0.80, 3.16, 1),
        (0.72, 3.28, 1),
        (0.56, 3.28, 1),
        (0.38, 3.12, 1),
        (0.02, 3.08, 1),
    ]
    add_lathe(bm, cap_profile, segs=32, mat_idx=1, cap_bottom=False, cap_top=True, smooth=True)
    add_knurl_ring(bm, z_center=2.96, radius=0.79, depth=0.34, num_teeth=24, tooth_depth=0.04, mat_idx=1)
    apply_box_uv(bm, 0.5)
    finish_and_export("SM_Tool_Pump_Plunger", bm, [make_mat("StainlessSteel"), make_mat("PolymerDark")], TOOLS_OUT_DIR)


# ==============================================================================
# TOOL 6: COPPER DESOLDERING WICK (braid + bobbin + chisel iron assist)
# ==============================================================================
def build_wick_tip():
    bm = bmesh.new()
    # Flat braided copper tip (0.42 x 1.35 x 0.09 cm) with bevel & planar UV
    add_box(bm, (0.0, 0.0, 0.06), (0.42, 1.35, 0.09), bevel_amt=0.02, bevel_segs=2, mat_idx=0, smooth=True)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            loop[uv_layer].uv = ((co.x + 0.21) * 1.4, (co.y + 0.675) * 1.2)
    finish_and_export("SM_Tool_Wick_Tip", bm, [make_mat("CopperBraid")], TOOLS_OUT_DIR)


def build_wick_ribbon():
    bm = bmesh.new()
    # Smoothly S-curved ribbon from tip rear (UE y=-0.62 -> Blender y=+0.62)
    # up to spool exit slot (UE y=-4.45 -> Blender y=+4.45, z=1.38)
    segs = 22
    half_w = 0.205
    half_t = 0.042
    rings = []
    p0 = Vector((0.0, 0.60, 0.06))
    p1 = Vector((0.0, 1.95, 0.14))
    p2 = Vector((0.0, 3.20, 1.15))
    p3 = Vector((0.0, 4.45, 1.38))

    def bezier(t):
        u = 1.0 - t
        return (u**3) * p0 + 3 * (u**2) * t * p1 + 3 * u * (t**2) * p2 + (t**3) * p3

    for i in range(segs + 1):
        t = i / segs
        pos = bezier(t)
        pos_n = bezier(min(1.0, t + 0.02))
        pos_p = bezier(max(0.0, t - 0.02))
        tan = (pos_n - pos_p).normalized()
        right = Vector((1.0, 0.0, 0.0))
        up = right.cross(tan).normalized()
        ring = [
            bm.verts.new(pos - right * half_w + up * half_t),
            bm.verts.new(pos + right * half_w + up * half_t),
            bm.verts.new(pos + right * half_w - up * half_t),
            bm.verts.new(pos - right * half_w - up * half_t),
        ]
        rings.append((t, ring))

    uv_layer = bm.loops.layers.uv.verify()
    for i in range(segs):
        t0, r0 = rings[i]
        t1, r1 = rings[i + 1]
        for k in range(4):
            nk = (k + 1) % 4
            f = bm.faces.new((r0[k], r0[nk], r1[nk], r1[k]))
            f.material_index = 0
            f.smooth = True
            u0 = 0.0 if k in (0, 3) else 0.7
            u1 = 0.7 if k in (0, 3) else 0.0
            f.loops[0][uv_layer].uv = (u0, t0 * 3.5)
            f.loops[1][uv_layer].uv = (u1, t0 * 3.5)
            f.loops[2][uv_layer].uv = (u1, t1 * 3.5)
            f.loops[3][uv_layer].uv = (u0, t1 * 3.5)
    bm.faces.new(list(reversed(rings[0][1]))).material_index = 0
    bm.faces.new(rings[-1][1]).material_index = 0
    finish_and_export("SM_Tool_Wick_Ribbon", bm, [make_mat("CopperBraid")], TOOLS_OUT_DIR)


def build_wick_spool():
    # Slots: 0=PolymerDark, 1=CopperBraid, 2=AmberLabel
    bm = bmesh.new()
    # Spool axis aligned along Z (DesolderToolsActor rotates it Rotator(0,0,90) or side-lying)
    # Wait: let's align bobbin axis along X so it rolls naturally with RelRot=ZeroRotator!
    rot_x = (0.0, math.pi * 0.5, 0.0)
    # Two outer chamfered ESD plastic bobbin flanges (r=1.92, half-width=0.58)
    for sx in (-0.54, 0.54):
        add_cylinder(bm, (sx, 0, 0), 1.92, 0.16, segs=40, rot_euler=rot_x, bevel_amt=0.035, mat_idx=0)
        # Central spindle hub & recessed ring
        add_cylinder(bm, (sx + (0.09 if sx > 0 else -0.09), 0, 0), 0.78, 0.08, segs=32, rot_euler=rot_x, bevel_amt=0.015, mat_idx=2)
        add_cylinder(bm, (sx + (0.11 if sx > 0 else -0.11), 0, 0), 0.38, 0.08, segs=24, rot_euler=rot_x, mat_idx=0)
        # 6 radial structural ribs on outer flange face
        for i in range(6):
            ang = i * (math.pi / 3.0)
            ry = 1.25 * math.cos(ang)
            rz = 1.25 * math.sin(ang)
            add_box(bm, (sx + (0.08 if sx > 0 else -0.08), ry, rz), (0.06, 0.90, 0.10), bevel_amt=0.01, mat_idx=0, rot_euler=(ang, 0, 0))

    # Wound copper braid coil filling core between flanges
    add_cylinder(bm, (0, 0, 0), 1.66, 0.92, segs=40, rot_euler=rot_x, bevel_amt=0.02, mat_idx=1)

    apply_box_uv(bm, 0.5, skip_mat_indices={1})
    apply_cyl_uv_for_mat(bm, 1, -0.46, 0.46, u_tile=4.0, v_tile=1.4, axis='X')
    finish_and_export(
        "SM_Tool_Wick_Spool",
        bm,
        [make_mat("PolymerDark"), make_mat("CopperBraid"), make_mat("AmberLabel")],
        TOOLS_OUT_DIR,
    )


def build_wick_iron_assist():
    # Slots: 0=SolderTip, 1=StainlessSteel
    bm = bmesh.new()
    # Precision bevel-chisel iron tip touching origin (0,0,0), shaft extending +Z
    profile = [
        (0.06, 0.0, 0),
        (0.16, 0.25, 0),
        (0.24, 0.85, 0),
        (0.26, 2.15, 0),
        (0.34, 2.25, 1),
        (0.34, 4.95, 1),
    ]
    add_lathe(bm, profile, segs=28, mat_idx=0, cap_bottom=True, cap_top=True, smooth=True)
    # Flatten chisel tip slightly along X
    for v in bm.verts:
        if v.co.z < 0.7:
            t = 1.0 - max(0.0, v.co.z / 0.7)
            v.co.y *= (1.0 - 0.55 * t)
            v.co.x *= (1.0 + 0.45 * t)
    apply_box_uv(bm, 0.7)
    finish_and_export("SM_Tool_Wick_IronAssist", bm, [make_mat("SolderTip"), make_mat("StainlessSteel")], TOOLS_OUT_DIR)


# ==============================================================================
# TOOL 7: ROSIN FLUX SYRINGE (10cc graduated NC-559-ASM dispenser)
# ==============================================================================
def build_flux_needle():
    # Slots: 0=StainlessSteel, 1=AnodizedTeal
    bm = bmesh.new()
    # Blunt hollow stainless steel dispensing cannula (Z=0..1.78)
    add_hollow_tube(bm, r_in_bot=0.038, r_out_bot=0.068, r_in_top=0.038, r_out_top=0.068, z_bot=0.0, z_top=1.80, segs=24, mat_idx=0)
    # Molded teal Luer-Lock twist hub (Z=1.74..2.58)
    hub_profile = [
        (0.14, 1.74, 1),
        (0.21, 1.82, 1),
        (0.24, 2.16, 1),
        (0.35, 2.24, 1),
        (0.36, 2.52, 1),
        (0.43, 2.56, 1),
        (0.43, 2.66, 1),
    ]
    add_lathe(bm, hub_profile, segs=28, mat_idx=1, cap_bottom=True, cap_top=True, smooth=True)
    # 6 longitudinal ribs on Luer hub
    for i in range(6):
        ang = (2.0 * math.pi * i) / 6.0
        add_box(bm, (0.33 * math.cos(ang), 0.33 * math.sin(ang), 2.38), (0.08, 0.06, 0.30), bevel_amt=0.01, mat_idx=1, rot_euler=(0, 0, ang))
    apply_box_uv(bm, 0.8)
    finish_and_export("SM_Tool_Flux_Needle", bm, [make_mat("StainlessSteel"), make_mat("AnodizedTeal")], TOOLS_OUT_DIR)


def build_flux_body():
    # Slots: 0=SyringePoly, 1=FluxRosin, 2=PolymerDark
    bm = bmesh.new()
    # Tapered Luer neck
    neck_profile = [
        (0.24, 2.58, 2),
        (0.28, 2.86, 2),
        (0.56, 3.04, 0),
    ]
    add_lathe(bm, neck_profile, segs=32, mat_idx=2, cap_bottom=True, cap_top=False, smooth=True)

    # Graduated 10cc barrel (Z=3.04..9.22, Slot 0 cyl UV mapped 1:1 to T_Tool_Syringe)
    barrel_profile = [
        (0.58, 3.04, 0),
        (0.59, 9.18, 0),
        (0.64, 9.24, 0),
    ]
    add_lathe(bm, barrel_profile, segs=40, mat_idx=0, cap_bottom=False, cap_top=True, smooth=True, uv_mode="cyl", uv_v_range=(3.04, 9.24))

    # Sculpted oval ergonomic finger flange wings at Z=9.22..9.44
    add_box(bm, (0.0, 0.0, 9.32), (2.48, 1.18, 0.22), bevel_amt=0.09, bevel_segs=3, mat_idx=2, smooth=True)
    # Center collar around flange opening
    add_cylinder(bm, (0.0, 0.0, 9.32), 0.72, 0.26, segs=32, bevel_amt=0.03, mat_idx=2)

    apply_box_uv(bm, 0.5, skip_mat_indices={0})
    apply_cyl_uv_for_mat(bm, 0, 3.04, 9.24, u_tile=1.0, v_tile=1.0)
    finish_and_export(
        "SM_Tool_Flux_Body",
        bm,
        [make_mat("SyringePoly"), make_mat("FluxRosin"), make_mat("PolymerDark")],
        TOOLS_OUT_DIR,
    )


def build_flux_plunger():
    # Origin (0,0,0) = top of flange (Z=9.35 in FluxRoot)
    # Slots: 0=PolymerDark, 1=MatteRubber
    bm = bmesh.new()
    # Double-lip rubber piston seal inside barrel
    seal_profile = [
        (0.52, -2.35, 1),
        (0.52, -2.10, 1),
        (0.45, -2.02, 1),
        (0.45, -1.80, 1),
        (0.52, -1.72, 1),
        (0.52, -1.48, 1),
        (0.28, -1.40, 1),
    ]
    add_lathe(bm, seal_profile, segs=28, mat_idx=1, cap_bottom=True, cap_top=False, smooth=True)
    # Authentic cruciform (+) molded plunger shaft
    add_box(bm, (0, 0, 0.40), (0.86, 0.14, 3.65), bevel_amt=0.02, mat_idx=0)
    add_box(bm, (0, 0, 0.40), (0.14, 0.86, 3.65), bevel_amt=0.02, mat_idx=0)
    # Concave circular thumb disc
    disc_profile = [
        (0.24, 2.15, 0),
        (0.68, 2.24, 0),
        (0.70, 2.40, 0),
        (0.62, 2.48, 0),
        (0.44, 2.48, 0),
        (0.24, 2.40, 0),
        (0.02, 2.38, 0),
    ]
    add_lathe(bm, disc_profile, segs=32, mat_idx=0, cap_bottom=False, cap_top=True, smooth=True)
    apply_box_uv(bm, 0.5)
    finish_and_export("SM_Tool_Flux_Plunger", bm, [make_mat("PolymerDark"), make_mat("MatteRubber")], TOOLS_OUT_DIR)


def build_flux_drop():
    bm = bmesh.new()
    geom = bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=14, radius=0.115)
    for v in geom["verts"]:
        if v.co.z > 0:
            v.co.z *= 1.35
            t = v.co.z / 0.155
            v.co.x *= max(0.25, 1.0 - 0.55 * (t ** 1.6))
            v.co.y *= max(0.25, 1.0 - 0.55 * (t ** 1.6))
        v.co.z += 0.09
    for f in bm.faces:
        f.material_index = 0
        f.smooth = True
    apply_box_uv(bm, 2.0)
    finish_and_export("SM_Tool_Flux_Drop", bm, [make_mat("FluxRosin")], TOOLS_OUT_DIR)


# ==============================================================================
# TOOL 8: PRECISION ESD TWEEZERS (Hakko CHP 3-SA bowed flat-spring stainless)
# ==============================================================================
def build_tweezer_arm(side: int, name: str):
    """
    side = -1 for ArmL (-X), +1 for ArmR (+X).
    Origin (0,0,0) = rear welded heel (placed at Z=10.6 in TweezersRoot).
    Extends down along -Z to Z=-10.6 (tip contact).
    Slots: 0=ESDCoat (upper handle), 1=StainlessSteel (exposed needle tips).
    """
    bm = bmesh.new()
    # Profile samples from heel (t=0, z=0) to needle tip (t=1, z=-10.6)
    samples = [
        # (z, x_inner_mag, thickness, width_y, mat_idx)
        (0.00, 0.005, 0.11, 0.62, 0),
        (-1.10, 0.04, 0.11, 0.64, 0),
        (-2.60, 0.17, 0.11, 0.66, 0),
        (-4.50, 0.30, 0.115, 0.66, 0),
        (-6.20, 0.28, 0.11, 0.58, 0),
        (-7.60, 0.21, 0.10, 0.42, 0),
        (-8.35, 0.15, 0.09, 0.31, 0),
        (-8.40, 0.145, 0.088, 0.30, 1),
        (-9.40, 0.075, 0.072, 0.18, 1),
        (-10.15, 0.025, 0.052, 0.085, 1),
        (-10.60, 0.002, 0.028, 0.030, 1),
    ]
    rings = []
    for z, xi, thick, wy, mat in samples:
        x0 = side * xi
        x1 = side * (xi + thick)
        xl, xr = (x0, x1) if x0 < x1 else (x1, x0)
        hy = wy * 0.5
        ring = [
            bm.verts.new(Vector((xl, -hy, z))),
            bm.verts.new(Vector((xr, -hy, z))),
            bm.verts.new(Vector((xr, hy, z))),
            bm.verts.new(Vector((xl, hy, z))),
        ]
        rings.append((mat, ring))

    for i in range(len(rings) - 1):
        mat = rings[i][0]
        r0 = rings[i][1]
        r1 = rings[i + 1][1]
        for k in range(4):
            nk = (k + 1) % 4
            f = bm.faces.new((r0[k], r0[nk], r1[nk], r1[k]))
            f.material_index = mat
            f.smooth = (k in (1, 3))
    bm.faces.new(list(reversed(rings[0][1]))).material_index = 0
    bm.faces.new(rings[-1][1]).material_index = 1

    # 9 machined grip serration ridges along outer mid-waist
    for gi in range(9):
        gz = -3.20 - gi * 0.34
        # Approximate curve x_outer at gz
        gx_out = side * (0.415 if -5.6 <= gz <= -3.6 else 0.37)
        add_box(bm, (gx_out, 0.0, gz), (0.045, 0.54, 0.11), bevel_amt=0.01, mat_idx=0)

    apply_box_uv(bm, 0.6)
    finish_and_export(name, bm, [make_mat("ESDCoat"), make_mat("StainlessSteel")], TOOLS_OUT_DIR)


# ==============================================================================
# UPGRADED MULTIMETER (Fluke 87V / NERV-DMM 87V industrial holster + brass jacks)
# ==============================================================================
def build_dmm_body():
    # Slots: 0=DMMFace, 1=DMMHolster, 2=BrassMetal
    bm = bmesh.new()
    # Sculpted heavy-duty outer shock holster
    add_box(bm, (0, 0, 1.92), (11.5, 19.5, 3.84), bevel_amt=0.62, bevel_segs=4, mat_idx=1, smooth=True)
    # 4 corner impact bumpers slightly protruding
    for sx in (-1, 1):
        for sy in (-1, 1):
            add_box(bm, (sx * 5.25, sy * 9.15, 2.02), (1.35, 1.65, 3.68), bevel_amt=0.35, bevel_segs=3, mat_idx=1, smooth=True)
    # Sculpted side elastomer grip ribs along left & right flanks
    for sx in (-1, 1):
        for ri in range(10):
            ry = -4.5 + ri * 1.0
            add_box(bm, (sx * 5.80, ry, 1.95), (0.20, 0.36, 2.75), bevel_amt=0.06, bevel_segs=2, mat_idx=1, smooth=True)

    # Recessed inner faceplate (exact 9.8 x 17.8 cm matching T_DMMFace_D/R/N 1:1!)
    add_box(bm, (0, 0, 3.65), (9.8, 17.8, 0.72), bevel_amt=0.14, bevel_segs=2, mat_idx=0, smooth=False)

    # Subtle raised bezel frame around top LCD pocket (y_ue in [-7.18, -3.55] -> y_bl in [3.55, 7.18])
    for bx, by, sx, sy in [
        (0.0, 7.26, 8.20, 0.24),
        (0.0, 3.46, 8.20, 0.24),
        (-4.06, 5.36, 0.24, 4.02),
        (4.06, 5.36, 0.24, 4.02),
    ]:
        add_box(bm, (bx, by, 4.04), (sx, sy, 0.16), bevel_amt=0.04, bevel_segs=2, mat_idx=1, smooth=True)

    # 4 sculpted tactile 3D rubber function buttons aligned to faceplate row (y_bl = +2.616)
    for bx in (-3.04, -1.01, 1.01, 3.04):
        add_box(bm, (bx, 2.616, 4.04), (1.62, 0.70, 0.16), bevel_amt=0.05, bevel_segs=2, mat_idx=1, smooth=True)

    # 3 deeply shrouded CAT III 4mm banana jack ports aligned to exact faceplate centers (y_bl = -6.81)
    # Matching wire attachment points in MultimeterActor.cpp: (0, 6.81) & (2.57, 6.81)
    for jx in (-2.57, 0.0, 2.57):
        add_hollow_tube(bm, r_in_bot=0.40, r_out_bot=0.78, r_in_top=0.46, r_out_top=0.74, z_bot=3.98, z_top=4.34, segs=32, mat_idx=1, center=(jx, -6.81, 0.0))
        # Machined brass inner banana sleeve
        add_hollow_tube(bm, r_in_bot=0.22, r_out_bot=0.39, r_in_top=0.22, r_out_top=0.39, z_bot=3.96, z_top=4.22, segs=24, mat_idx=2, center=(jx, -6.81, 0.0))

    # Integrated angled rear folding kickstand (cleanly beveled frame on back)
    add_box(bm, (0.0, 4.5, -1.65), (6.6, 0.52, 4.2), bevel_amt=0.12, bevel_segs=2, mat_idx=1, rot_euler=(math.radians(-24.0), 0, 0), smooth=True)

    # Exact faceplate UV mapping (top face of slot 0 matches T_DMMFace_D/R/N with FlipV=1.0)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 0 and f.normal.z > 0.7:
            for loop in f.loops:
                co = loop.vert.co
                u = (co.x + 4.9) / 9.8
                v = 1.0 - (co.y + 8.9) / 17.8
                loop[uv_layer].uv = (max(0.0, min(1.0, u)), max(0.0, min(1.0, v)))
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.1 + 0.5, co.y * 0.1 + 0.5)

    finish_and_export("SM_DMM_Body", bm, [make_mat("DMMFace"), make_mat("DMMHolster"), make_mat("BrassMetal")], DMM_OUT_DIR)


def build_dmm_dial():
    # Slots: 0=DialBody, 1=AmberAccent
    bm = bmesh.new()
    # 24-flute scalloped perimeter grip wheel (r=2.55)
    add_knurl_ring(bm, z_center=0.28, radius=2.50, depth=0.56, num_teeth=24, tooth_depth=0.075, mat_idx=0)
    # Smooth chamfered dome crown
    crown_profile = [
        (2.48, 0.54, 0),
        (2.38, 0.62, 0),
        (1.85, 0.70, 0),
        (0.05, 0.72, 0),
    ]
    add_lathe(bm, crown_profile, segs=36, mat_idx=0, cap_bottom=False, cap_top=True, smooth=True)
    # Sculpted tapered thumb selector ridge
    add_box(bm, (0, 0, 0.78), (0.80, 4.78, 0.46), bevel_amt=0.11, bevel_segs=3, mat_idx=0, smooth=True)
    # Sharp indicator pointer inlay aligned to exact original orientation (Y=-1.65)
    add_box(bm, (0, -1.65, 1.02), (0.30, 1.38, 0.08), bevel_amt=0.02, bevel_segs=2, mat_idx=1, smooth=False)
    apply_box_uv(bm, 0.25)
    finish_and_export("SM_DMM_Dial", bm, [make_mat("DialBody"), make_mat("AmberAccent")], DMM_OUT_DIR)


def build_probe_handle():
    # Exact needle tip at (0,0,0) pointing -Z; rear tail at Z=15.1 cm
    # Slots: 0=ProbeRubber (cyl UV), 1=StainlessSteel
    bm = bmesh.new()
    # Micro-sharp stepped stainless steel tip (Z=0..2.45)
    tip_profile = [
        (0.012, 0.0, 1),
        (0.055, 0.22, 1),
        (0.110, 0.88, 1),
        (0.110, 2.38, 1),
        (0.145, 2.46, 1),
    ]
    add_lathe(bm, tip_profile, segs=24, mat_idx=1, cap_bottom=True, cap_top=False, smooth=True)

    # CAT III tapered insulation nose + flared safety finger guard + contoured hourglass grip (Slot 0)
    body_profile = [
        (0.15, 2.44, 0),
        (0.24, 2.65, 0),
        (0.50, 3.30, 0),
        (0.90, 3.44, 0),   # finger guard flange
        (0.92, 3.62, 0),
        (0.86, 3.76, 0),
        (0.62, 3.92, 0),
        (0.60, 4.45, 0),
    ]
    # 9 sculpted elastomer grip rings along contoured hourglass body
    zg = 4.55
    for i in range(9):
        t = i / 8.0
        waist = 0.56 + 0.08 * math.sin(t * math.pi)
        body_profile.extend([
            (waist + 0.065, zg + 0.10, 0),
            (waist + 0.065, zg + 0.52, 0),
            (waist, zg + 0.62, 0),
            (waist, zg + 0.72, 0),
        ])
        zg += 0.88
    body_profile.extend([
        (0.55, 12.60, 0),
        (0.49, 13.05, 0),
    ])
    # 6-rib flexible bellows strain-relief boot (Z=13.05..15.10)
    for i in range(6):
        zb = 13.10 + i * 0.32
        ro = 0.46 - i * 0.036
        body_profile.extend([
            (ro, zb, 0),
            (ro, zb + 0.16, 0),
            (ro - 0.07, zb + 0.20, 0),
            (ro - 0.07, zb + 0.28, 0),
        ])
    body_profile.append((0.23, 15.10, 0))
    add_lathe(bm, body_profile, segs=32, mat_idx=0, cap_bottom=False, cap_top=True, smooth=True, uv_mode="cyl", uv_v_range=(2.44, 15.10))

    # Hexagonal anti-roll bolster band at Z=4.15
    add_cylinder(bm, (0, 0, 4.18), 0.72, 0.48, segs=6, bevel_amt=0.05, mat_idx=0, smooth=False)

    apply_box_uv(bm, 0.6, skip_mat_indices={0})
    apply_cyl_uv_for_mat(bm, 0, 2.44, 15.10, u_tile=2.0, v_tile=2.5)
    finish_and_export("SM_Probe_Handle", bm, [make_mat("ProbeRubber"), make_mat("StainlessSteel")], DMM_OUT_DIR)


def main():
    clear_scene()
    # Rework tools (19 meshes -> Assets/Meshes/Tools/)
    build_iron_tip()
    build_iron_body()
    build_hotair_nozzle()
    build_hotair_heater_core()
    build_hotair_body()
    build_hotair_ring()
    build_pump_nozzle()
    build_pump_body()
    build_pump_plunger()
    build_wick_tip()
    build_wick_ribbon()
    build_wick_spool()
    build_wick_iron_assist()
    build_flux_needle()
    build_flux_body()
    build_flux_plunger()
    build_flux_drop()
    build_tweezer_arm(-1, "SM_Tool_Tweezer_ArmL")
    build_tweezer_arm(1, "SM_Tool_Tweezer_ArmR")

    # Upgraded Multimeter & Probes (3 meshes -> Assets/Meshes/)
    build_dmm_body()
    build_dmm_dial()
    build_probe_handle()
    print("All 19 tool FBX meshes and 3 upgraded DMM/probe FBX meshes exported cleanly.")


if __name__ == "__main__":
    main()
