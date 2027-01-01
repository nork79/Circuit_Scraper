"""
Blender 5.3.1 headless generator for 23 authentic through-hole NES-001 (NES-CPU-07/11) FBX meshes.
Reads Assets/Data/NES_CPU_07.json for the exact 61-vertex L-shaped Edge.Cuts PCB outline.
1 Blender unit = 1 cm (exported with global_scale=1.0, apply_unit_scale=True).

IMPORTANT Y-AXIS CONVENTION:
UE's FBX importer converts Blender right-handed (X, Y, Z) -> UE left-handed (X, -Y, Z).
For SM_NES_PCB, vertices are written at (x_cm, -y_cm, z) while UVs map directly from (x_cm, y_cm)
so MI_NES_PCB uses FlipV=0.0 and matches every pad & trace 1:1 in UE!
"""

import json
import math
import os
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JSON_PATH = os.path.join(ROOT, "Assets", "Data", "NES_CPU_07.json")
OUT_DIR = os.path.join(ROOT, "Assets", "Meshes", "NES")

# Match ImportOpenTendoKiCad.py SCALE_CM_PER_MM = 0.125
S = 0.125


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name: str):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name)
    return mat


def add_box(bm, center, size, bevel_amt=0.0, bevel_segs=1, mat_idx=0):
    sx, sy, sz = size
    mat = Matrix.Translation(center) @ Matrix.Diagonal((sx, sy, sz, 1.0))
    res = bmesh.ops.create_cube(bm, size=1.0, matrix=mat)
    verts = res["verts"]
    faces = list({f for v in verts for f in v.link_faces})
    for f in faces:
        f.material_index = mat_idx
    if bevel_amt > 0.0:
        edges = list({e for f in faces for e in f.edges})
        b_res = bmesh.ops.bevel(
            bm, geom=edges, offset=bevel_amt, segments=bevel_segs,
            profile=0.5, affect='EDGES', clamp_overlap=True
        )
        for f in b_res.get("faces", []):
            f.material_index = mat_idx


def add_cylinder(bm, center, radius, height, segs=20, bevel_amt=0.0, mat_idx=0, rot_mat=None):
    m = Matrix.Translation(center)
    if rot_mat is not None:
        m = m @ rot_mat
    res = bmesh.ops.create_cone(
        bm, cap_ends=True, cap_tris=False, segments=segs,
        radius1=radius, radius2=radius, depth=height, matrix=m
    )
    verts = res["verts"]
    faces = list({f for v in verts for f in v.link_faces})
    for f in faces:
        f.material_index = mat_idx
    if bevel_amt > 0.0:
        edges = [e for e in {e for f in faces for e in f.edges} if abs(e.verts[0].co.z - e.verts[1].co.z) < 0.01]
        if edges:
            b_res = bmesh.ops.bevel(
                bm, geom=edges, offset=bevel_amt, segments=2,
                profile=0.5, affect='EDGES', clamp_overlap=True
            )
            for f in b_res.get("faces", []):
                f.material_index = mat_idx


def apply_box_uv(bm, scale=0.6):
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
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


def finish_and_export(name: str, bm: bmesh.types.BMesh, mats: list):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for mat in mats:
        mesh.materials.append(mat)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    out_path = os.path.join(OUT_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_ALL',
        axis_forward='-Z',
        axis_up='Y',
        object_types={'MESH'},
        use_mesh_modifiers=True,
        mesh_smooth_type='FACE',
    )
    bpy.data.objects.remove(obj, do_unlink=True)
    bpy.data.meshes.remove(mesh, do_unlink=True)
    print(f"Exported {name}.fbx")


def build_nes_pcb(data: dict):
    bm = bmesh.new()
    bounds = data["bounds_cm"]
    xmin, xmax = bounds["xmin"], bounds["xmax"]
    ymin, ymax = bounds["ymin"], bounds["ymax"]
    bw = xmax - xmin
    bh = ymax - ymin
    thick = data["pcb_thickness_cm"]

    pts = data["outline_cm"]
    # Remove very close duplicate points
    clean = []
    for x, y in pts:
        if not clean or math.hypot(x - clean[-1][0], y - clean[-1][1]) > 0.005:
            clean.append((x, y))
    if len(clean) > 2 and math.hypot(clean[0][0] - clean[-1][0], clean[0][1] - clean[-1][1]) < 0.005:
        clean.pop()

    # Build bottom face at z=0 with Blender Y = -y_cm (so UE import Y = y_cm!)
    bottom_verts = [bm.verts.new((x, -y, 0.0)) for (x, y) in clean]
    bot_face = bm.faces.new(bottom_verts)
    bot_face.material_index = 0
    bmesh.ops.triangulate(bm, faces=[bot_face], quad_method='BEAUTY', ngon_method='EAR_CLIP')

    # Extrude upward by pcb_thickness_cm
    res = bmesh.ops.extrude_face_region(bm, geom=list(bm.faces))
    ext_verts = [g for g in res["geom"] if isinstance(g, bmesh.types.BMVert)]
    bmesh.ops.translate(bm, verts=ext_verts, vec=(0.0, 0.0, thick))
    for f in bm.faces:
        f.material_index = 0

    # Map UV from exact UE coordinates (x_cm = co.x, y_cm = -co.y)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            ue_x = co.x
            ue_y = -co.y
            u = (ue_x - xmin) / bw
            v = 1.0 - (ue_y - ymin) / bh
            loop[uv_layer].uv = (max(0.0, min(1.0, u)), max(0.0, min(1.0, v)))

    finish_and_export("SM_NES_PCB", bm, [make_mat("NES_PCB")])


def build_dip_ic(name: str, pin_count: int, row_spacing_mm: float):
    """Authentic black plastic DIP IC with Pin-1 U-notch and bent metallic silver pins along +Y/-Y?
    Note: in KiCad NES footprints at rot=90 deg, pins run horizontally along X or vertically along Y;
    in UE we orient directly from pad vectors so this mesh always aligns length along X, rows at ±row_spacing/2 along Y."""
    bm = bmesh.new()
    per_side = pin_count // 2
    pitch_cm = 2.54 * S  # 0.3175 cm
    row_cm = row_spacing_mm * S
    body_len = per_side * pitch_cm + 0.16
    body_wid = row_cm - 0.14
    body_h = 0.42
    base_z = 0.16

    # Main matte black epoxy package (slot 0)
    add_box(bm, (0, 0, base_z + body_h * 0.5), (body_len, body_wid, body_h), bevel_amt=0.04, bevel_segs=2, mat_idx=0)
    # Pin-1 U-notch at -X end
    add_cylinder(bm, (-body_len * 0.49, 0, base_z + body_h * 0.92), 0.11, 0.12, segs=12, mat_idx=0)

    # Full rows of bent metallic silver pins (slot 1)
    for i in range(per_side):
        px = (i - (per_side - 1) * 0.5) * pitch_cm
        for sy in (-1.0, 1.0):
            # Shoulder exiting body
            add_box(bm, (px, sy * (body_wid * 0.5 + 0.045), base_z + body_h * 0.45), (0.09, 0.12, 0.07), mat_idx=1)
            # Vertical leg down to PCB hole
            add_box(bm, (px, sy * (row_cm * 0.5), (base_z + body_h * 0.45) * 0.5), (0.075, 0.06, base_z + body_h * 0.45), mat_idx=1)

    # UV top face nicely onto T_NES_DIP_Top.png
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 0 and f.normal.z > 0.7:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + body_len * 0.5) / body_len, (co.y + body_wid * 0.5) / body_wid)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.5 + 0.5, co.y * 0.5 + 0.5)

    finish_and_export(name, bm, [make_mat("DIPBody"), make_mat("SilverMetal")])


def build_axial_resistor():
    """Peanut-shaped axial resistor with 10.16mm*0.125 = 1.27 cm lead span along X."""
    bm = bmesh.new()
    lead_span = 10.16 * S  # 1.27 cm
    half = lead_span * 0.5
    body_len = 6.3 * S     # 0.7875 cm
    body_r = 1.25 * S      # 0.156 cm
    z_mid = body_r + 0.05

    rot_y90 = Matrix.Rotation(math.pi * 0.5, 4, 'Y')
    # Central barrel (slot 0 — UV.x runs 0..1 along length for 4-band EIA color codes!)
    add_cylinder(bm, (0, 0, z_mid), body_r * 0.90, body_len * 0.68, segs=18, mat_idx=0, rot_mat=rot_y90)
    # Slightly thicker flared end caps (peanut profile)
    add_cylinder(bm, (-body_len * 0.36, 0, z_mid), body_r, body_len * 0.28, segs=18, bevel_amt=0.03, mat_idx=0, rot_mat=rot_y90)
    add_cylinder(bm, (body_len * 0.36, 0, z_mid), body_r, body_len * 0.28, segs=18, bevel_amt=0.03, mat_idx=0, rot_mat=rot_y90)

    # Tinned axial wire leads bending straight down into PCB holes (slot 1)
    for sx in (-1.0, 1.0):
        add_cylinder(bm, (sx * (body_len * 0.5 + (half - body_len * 0.5) * 0.5), 0, z_mid), 0.035, half - body_len * 0.5 + 0.05, segs=8, mat_idx=1, rot_mat=rot_y90)
        add_cylinder(bm, (sx * half, 0, z_mid * 0.5), 0.035, z_mid, segs=8, mat_idx=1)

    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            u = (co.x + body_len * 0.5) / body_len
            v = (math.atan2(co.z - z_mid, co.y) + math.pi) / (2.0 * math.pi)
            loop[uv_layer].uv = (max(0.0, min(1.0, u)), v)

    finish_and_export("SM_NES_AxialResistor", bm, [make_mat("ResistorBody"), make_mat("SilverMetal")])


def build_radial_cap(name: str, bulged: bool = False):
    bm = bmesh.new()
    r = 0.34 if not bulged else 0.38
    h = 0.88 if not bulged else 0.96
    add_cylinder(bm, (0, 0, h * 0.5 + 0.06), r, h, segs=24, bevel_amt=0.03, mat_idx=0)
    # Aluminum top disc (slightly domed when bulged!)
    top_h = 0.05 if not bulged else 0.14
    add_cylinder(bm, (0, 0, h + 0.06 + top_h * 0.5), r * 0.86, top_h, segs=20, bevel_amt=0.02, mat_idx=1)
    # Two radial wire leads
    for sx in (-0.156, 0.156):
        add_cylinder(bm, (sx, 0, 0.05), 0.03, 0.10, segs=8, mat_idx=1)
    # Wrap cylindrical UV on sleeve
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 0 and abs(f.normal.z) < 0.7:
            for loop in f.loops:
                co = loop.vert.co
                u = (math.atan2(co.y, co.x) + math.pi) / (2.0 * math.pi)
                v = (co.z - 0.06) / h
                loop[uv_layer].uv = (u, max(0.0, min(1.0, v)))
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x + 0.5, co.y + 0.5)
    finish_and_export(name, bm, [make_mat("CapSleeve"), make_mat("AluminumTop")])


def add_segment_cylinder(bm, p0, p1, radius, segs=10, mat_idx=1):
    v0 = Vector(p0)
    v1 = Vector(p1)
    delta = v1 - v0
    length = delta.length
    if length < 1e-6:
        return
    mid = (v0 + v1) * 0.5
    rot = Vector((0.0, 0.0, 1.0)).rotation_difference(delta.normalized()).to_matrix().to_4x4()
    add_cylinder(bm, mid, radius, length, segs=segs, mat_idx=mat_idx, rot_mat=rot)


def build_ceramic_disc():
    bm = bmesh.new()
    rot_x90 = Matrix.Rotation(math.pi * 0.5, 4, 'X')
    # Flat orange-tan coated ceramic disc standing on edge (2.50mm pitch -> ±0.15625 cm)
    add_cylinder(bm, (0, 0, 0.44), 0.28, 0.16, segs=18, bevel_amt=0.04, mat_idx=0, rot_mat=rot_x90)
    # Two vertical tinned wire leads landing dead-center in 2.50mm holes
    for sx in (-0.15625, 0.15625):
        add_cylinder(bm, (sx, 0, 0.16), 0.025, 0.32, segs=10, mat_idx=1)
    apply_box_uv(bm, 1.2)
    finish_and_export("SM_NES_CeramicDisc", bm, [make_mat("CeramicDisc"), make_mat("SilverMetal")])


def build_ceramic_disc_p5():
    bm = bmesh.new()
    rot_x90 = Matrix.Rotation(math.pi * 0.5, 4, 'X')
    # Flat orange-tan coated ceramic disc standing on edge (5.00mm pitch -> ±0.3125 cm)
    add_cylinder(bm, (0, 0, 0.44), 0.28, 0.16, segs=18, bevel_amt=0.04, mat_idx=0, rot_mat=rot_x90)
    # Continuous flared tinned wire legs landing dead-center inside 5.00mm holes
    for sx in (-1.0, 1.0):
        add_segment_cylinder(bm, (sx * 0.14, 0, 0.28), (sx * 0.14, 0, 0.22), 0.025, segs=10, mat_idx=1)
        add_segment_cylinder(bm, (sx * 0.14, 0, 0.22), (sx * 0.3125, 0, 0.12), 0.025, segs=10, mat_idx=1)
        add_segment_cylinder(bm, (sx * 0.3125, 0, 0.12), (sx * 0.3125, 0, 0.00), 0.025, segs=10, mat_idx=1)
    apply_box_uv(bm, 1.2)
    finish_and_export("SM_NES_CeramicDisc_P5", bm, [make_mat("CeramicDisc"), make_mat("SilverMetal")])


def build_trimmer_cap():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.20), (0.64, 0.64, 0.36), bevel_amt=0.04, mat_idx=0)
    add_cylinder(bm, (0, 0, 0.42), 0.22, 0.12, segs=20, mat_idx=1)
    add_box(bm, (0, 0, 0.49), (0.34, 0.06, 0.03), mat_idx=0)
    apply_box_uv(bm, 1.0)
    finish_and_export("SM_NES_TrimmerCap", bm, [make_mat("HeaderWhite"), make_mat("GoldMetal")])


def build_axial_diode():
    bm = bmesh.new()
    rot_y90 = Matrix.Rotation(math.pi * 0.5, 4, 'Y')
    half = 10.16 * S * 0.5
    body_len = 0.48
    z_mid = 0.14
    add_cylinder(bm, (0, 0, z_mid), 0.10, body_len, segs=16, bevel_amt=0.02, mat_idx=0, rot_mat=rot_y90)
    for sx in (-1.0, 1.0):
        add_cylinder(bm, (sx * (body_len * 0.5 + (half - body_len * 0.5) * 0.5), 0, z_mid), 0.03, half - body_len * 0.5 + 0.04, segs=8, mat_idx=1, rot_mat=rot_y90)
        add_cylinder(bm, (sx * half, 0, z_mid * 0.5), 0.03, z_mid, segs=8, mat_idx=1)
    apply_box_uv(bm, 1.0)
    finish_and_export("SM_NES_AxialDiode", bm, [make_mat("DiodeGlass"), make_mat("SilverMetal")])


def build_sip_array(name: str, pin_count: int):
    bm = bmesh.new()
    pitch = 2.54 * S
    body_len = pin_count * pitch + 0.12
    add_box(bm, (0, 0, 0.44), (body_len, 0.28, 0.56), bevel_amt=0.05, bevel_segs=2, mat_idx=0)
    for i in range(pin_count):
        px = (i - (pin_count - 1) * 0.5) * pitch
        add_box(bm, (px, 0, 0.10), (0.06, 0.06, 0.20), mat_idx=1)
    apply_box_uv(bm, 0.6)
    finish_and_export(name, bm, [make_mat("SIPBody"), make_mat("SilverMetal")])


def build_axial_inductor():
    bm = bmesh.new()
    rot_y90 = Matrix.Rotation(math.pi * 0.5, 4, 'Y')
    half = 10.16 * S * 0.5
    body_len = 0.72
    z_mid = 0.20
    add_cylinder(bm, (0, 0, z_mid), 0.17, body_len, segs=18, bevel_amt=0.03, mat_idx=0, rot_mat=rot_y90)
    for sx in (-1.0, 1.0):
        add_cylinder(bm, (sx * (body_len * 0.5 + (half - body_len * 0.5) * 0.5), 0, z_mid), 0.035, half - body_len * 0.5 + 0.04, segs=8, mat_idx=1, rot_mat=rot_y90)
        add_cylinder(bm, (sx * half, 0, z_mid * 0.5), 0.035, z_mid, segs=8, mat_idx=1)
    apply_box_uv(bm, 0.8)
    finish_and_export("SM_NES_AxialInductor", bm, [make_mat("InductorGreen"), make_mat("SilverMetal")])


def build_transistor():
    bm = bmesh.new()
    # Upright TO-126 / TO-92 black transistor package with 3 silver pins (2.54mm pitch -> ±0.3175 cm)
    add_box(bm, (0, 0, 0.58), (0.72, 0.30, 0.66), bevel_amt=0.05, bevel_segs=2, mat_idx=0)
    for px in (-0.3175, 0.0, 0.3175):
        add_box(bm, (px, 0, 0.14), (0.05, 0.05, 0.28), mat_idx=1)
    apply_box_uv(bm, 0.8)
    finish_and_export("SM_NES_TransistorTO92", bm, [make_mat("DIPBody"), make_mat("SilverMetal")])


def build_crystal_hc49():
    bm = bmesh.new()
    # Classic brushed-silver HC-49/U quartz crystal laying flat on PCB
    add_box(bm, (0, 0, 0.26), (1.38, 0.58, 0.42), bevel_amt=0.14, bevel_segs=3, mat_idx=0)
    add_box(bm, (0, 0, 0.04), (1.50, 0.64, 0.06), mat_idx=0)
    apply_box_uv(bm, 0.8)
    finish_and_export("SM_NES_CrystalHC49", bm, [make_mat("SilverMetal")])


def build_resonator_3pin():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.36), (0.98, 0.38, 0.52), bevel_amt=0.06, bevel_segs=2, mat_idx=0)
    for px in (-0.31, 0.0, 0.31):
        add_box(bm, (px, 0, 0.08), (0.06, 0.06, 0.16), mat_idx=1)
    apply_box_uv(bm, 0.8)
    finish_and_export("SM_NES_Resonator3Pin", bm, [make_mat("ResonatorBlue"), make_mat("SilverMetal")])


def build_cart_edge_72():
    """Gold-finger edge guide rim strip for P1 (matches real 72-pin cartridge slot width)."""
    bm = bmesh.new()
    # Thin rear bevel bezel leaving all 72 gold PCB edge fingers clearly visible & probeable!
    add_box(bm, (0, -0.55, 0.12), (11.55, 0.32, 0.22), bevel_amt=0.04, mat_idx=0)
    # 36 subtle gold finger ribs on top
    for i in range(36):
        fx = (i - 17.5) * (2.50 * S)
        add_box(bm, (fx, 0.0, 0.015), (0.14, 0.90, 0.03), mat_idx=1)
    apply_box_uv(bm, 0.3)
    finish_and_export("SM_NES_CartEdge72", bm, [make_mat("SlotPlastic"), make_mat("GoldMetal")])


def build_exp_port_48():
    bm = bmesh.new()
    length = 24 * 2.54 * S + 0.35
    add_box(bm, (0, 0, 0.14), (length, 1.15, 0.22), bevel_amt=0.03, mat_idx=0)
    for i in range(24):
        px = (i - 11.5) * (2.54 * S)
        for sy in (-0.28, 0.28):
            add_box(bm, (px, sy, 0.42), (0.075, 0.075, 0.54), mat_idx=1)
    apply_box_uv(bm, 0.4)
    finish_and_export("SM_NES_ExpPort48", bm, [make_mat("SlotPlastic"), make_mat("GoldMetal")])


def build_rf_module():
    """Iconic Alps MDN3R306A brushed-tin RF/AV/Power shield box with Yellow Video, Red Audio, 9V Barrel & RF Coax!"""
    bm = bmesh.new()
    w, d, h = 4.25, 4.95, 2.35
    add_box(bm, (0, 0, h * 0.5), (w, d, h), bevel_amt=0.08, bevel_segs=2, mat_idx=0)
    # Rear connectors extending toward +X/-Y (mapped for NES right-rear edge)
    rot_x90 = Matrix.Rotation(math.pi * 0.5, 4, 'X')
    # Yellow RCA Composite Video jack (slot 2 = gold/accent plastic)
    add_cylinder(bm, (-1.10, -d * 0.5 - 0.38, 0.85), 0.42, 0.78, segs=18, mat_idx=2, rot_mat=rot_x90)
    add_cylinder(bm, (-1.10, -d * 0.5 - 0.72, 0.85), 0.22, 0.22, segs=14, mat_idx=1, rot_mat=rot_x90)
    # Red RCA Audio jack (slot 1 = dark sleeve / silver ring)
    add_cylinder(bm, (0.20, -d * 0.5 - 0.38, 0.85), 0.42, 0.78, segs=18, mat_idx=1, rot_mat=rot_x90)
    # 9V AC/DC barrel power jack
    add_box(bm, (1.35, -d * 0.5 - 0.28, 0.85), (0.85, 0.56, 0.90), bevel_amt=0.05, mat_idx=1)
    # CH3 / CH4 slide switch on side
    add_box(bm, (w * 0.5 + 0.14, 0.7, 1.15), (0.28, 0.60, 0.40), mat_idx=1)
    # Top UV mapped 1:1 to T_NES_RFBox.png
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 0 and f.normal.z > 0.7:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + w * 0.5) / w, (co.y + d * 0.5) / d)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.22 + 0.5, co.y * 0.22 + 0.5)
    finish_and_export("SM_NES_RFModule", bm, [make_mat("RFBoxTin"), make_mat("SlotPlastic"), make_mat("GoldMetal")])


def build_jst_header(name: str, pins: int, pitch_mm: float = 2.0):
    bm = bmesh.new()
    pitch = pitch_mm * S
    length = pins * pitch + 0.34
    add_box(bm, (0, 0, 0.34), (length, 0.72, 0.66), bevel_amt=0.04, mat_idx=0)
    for i in range(pins):
        px = (i - (pins - 1) * 0.5) * pitch
        add_box(bm, (px, 0, 0.48), (0.06, 0.06, 0.44), mat_idx=1)
    apply_box_uv(bm, 0.8)
    finish_and_export(name, bm, [make_mat("HeaderWhite"), make_mat("SilverMetal")])


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    with open(JSON_PATH, "r", encoding="utf-8") as f:
        data = json.load(f)

    clear_scene()
    build_nes_pcb(data)
    build_dip_ic("SM_NES_DIP40", 40, 15.24)
    build_dip_ic("SM_NES_DIP24", 24, 15.24)
    build_dip_ic("SM_NES_DIP20", 20, 7.62)
    build_dip_ic("SM_NES_DIP16", 16, 7.62)
    build_dip_ic("SM_NES_DIP14", 14, 7.62)
    build_axial_resistor()
    build_radial_cap("SM_NES_RadialCap", bulged=False)
    build_radial_cap("SM_NES_RadialCapBulged", bulged=True)
    build_ceramic_disc()
    build_ceramic_disc_p5()
    build_trimmer_cap()
    build_axial_diode()
    build_sip_array("SM_NES_SIP5", 5)
    build_sip_array("SM_NES_SIP7", 7)
    build_sip_array("SM_NES_SIP13", 13)
    build_axial_inductor()
    build_transistor()
    build_crystal_hc49()
    build_resonator_3pin()
    build_cart_edge_72()
    build_exp_port_48()
    build_rf_module()
    build_jst_header("SM_NES_JST7", 7, 2.0)
    build_jst_header("SM_NES_PwrRst5", 5, 2.54)
    print(f"All 24 NES FBX meshes exported to {OUT_DIR}")


if __name__ == "__main__":
    main()
