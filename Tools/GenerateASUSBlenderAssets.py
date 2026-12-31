"""
Blender 5.3.1 headless generator for 25 authentic ASUS ROG STRIX Z790-E GAMING WIFI FBX meshes.
Exports into Assets/Meshes/ASUS/ using the EXACT same scale/axis convention as GenerateNESBlenderAssets.py:
  - 1 Blender unit = 1 cm (global_scale=1.0, apply_unit_scale=True, apply_scale_options='FBX_SCALE_ALL')
  - axis_forward='-Z', axis_up='Y'
  - BuildWorkbenchScene.py imports with uniform_scale=0.01 -> exact 1:1 cm in UE!
  - SM_ASUS_PCB writes vertices at (x_cm, -y_cm, z) with UVs from (x_cm, y_cm) so FlipV=0.0 matches 1:1!

Material slot convention:
  Slot 0 = insulated body / matte shroud / solder mask
  Slot 1 = conductive metal (leads, steel shields, brushed aluminum fins, gold pads)
  Slot 2 = ROG crimson / RGB acrylic accent (insulated)
"""

import json
import math
import os

import bmesh
import bpy
from mathutils import Matrix

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
JSON_PATH = os.path.join(ROOT, "Assets", "Data", "ASUS_ROG_Z790.json")
OUT_DIR = os.path.join(ROOT, "Assets", "Meshes", "ASUS")
os.makedirs(OUT_DIR, exist_ok=True)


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


def add_cylinder(bm, center, radius, height, segs=24, bevel_amt=0.0, mat_idx=0, rot_mat=None):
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


def apply_box_uv(bm, scale=0.4):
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


def build_asus_pcb(data: dict):
    bm = bmesh.new()
    bounds = data["bounds_cm"]
    xmin, xmax = bounds["xmin"], bounds["xmax"]
    ymin, ymax = bounds["ymin"], bounds["ymax"]
    bw = xmax - xmin
    bh = ymax - ymin
    thick = data["pcb_thickness_cm"]

    pts = data["outline_cm"]
    bottom_verts = [bm.verts.new((x, -y, 0.0)) for (x, y) in pts]
    bot_face = bm.faces.new(bottom_verts)
    bot_face.material_index = 0
    bmesh.ops.triangulate(bm, faces=[bot_face], quad_method='BEAUTY', ngon_method='EAR_CLIP')

    res = bmesh.ops.extrude_face_region(bm, geom=list(bm.faces))
    ext_verts = [g for g in res["geom"] if isinstance(g, bmesh.types.BMVert)]
    bmesh.ops.translate(bm, verts=ext_verts, vec=(0.0, 0.0, thick))
    for f in bm.faces:
        f.material_index = 0

    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            ue_x = co.x
            ue_y = -co.y
            u = (ue_x - xmin) / bw
            v = 1.0 - (ue_y - ymin) / bh
            loop[uv_layer].uv = (max(0.0, min(1.0, u)), max(0.0, min(1.0, v)))

    finish_and_export("SM_ASUS_PCB", bm, [make_mat("ASUS_PCB")])


def build_lga1700():
    bm = bmesh.new()
    # Matte black polymer base carrier (slot 0)
    add_box(bm, (0, 0, 0.18), (6.0, 6.6, 0.36), bevel_amt=0.06, bevel_segs=2, mat_idx=0)
    # Gold pin array bed hint (recessed slightly inside frame)
    add_box(bm, (0, 0, 0.37), (4.4, 5.0, 0.06), mat_idx=1)
    # Heavy stainless ILM retention rails (slot 1)
    add_box(bm, (-2.38, 0, 0.48), (0.58, 6.2, 0.18), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (2.38, 0, 0.48), (0.58, 6.2, 0.18), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0, -2.75, 0.48), (5.3, 0.68, 0.18), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0, 2.75, 0.48), (5.3, 0.68, 0.18), bevel_amt=0.03, mat_idx=1)
    # Hinged brushed steel load plate (slot 1)
    add_box(bm, (0, 0, 0.56), (4.1, 4.7, 0.12), bevel_amt=0.04, bevel_segs=2, mat_idx=1)
    # Side lever arm (slot 1)
    add_cylinder(bm, (3.12, -0.1, 0.34), 0.095, 5.8, segs=12, rot_mat=Matrix.Rotation(math.pi * 0.5, 4, 'X'), mat_idx=1)
    add_cylinder(bm, (3.12, 2.85, 0.34), 0.14, 0.65, segs=12, rot_mat=Matrix.Rotation(math.pi * 0.5, 4, 'Y'), mat_idx=1)
    # Subtle ROG crimson locking tab indicator (slot 2)
    add_box(bm, (-2.4, -2.75, 0.59), (0.48, 0.48, 0.05), mat_idx=2)
    apply_box_uv(bm, 0.22)
    finish_and_export("SM_ASUS_LGA1700", bm, [make_mat("Polymer"), make_mat("Steel"), make_mat("ROGAccent")])


def build_vrm_io_shroud():
    bm = bmesh.new()
    # Integrated rear I/O + massive sculpted left VRM heatsink block (slot 0: dark anodized heatsink)
    add_box(bm, (-0.15, 0, 1.45), (3.8, 10.6, 2.9), bevel_amt=0.14, bevel_segs=2, mat_idx=0)
    # Stepped angular inner cooling fin deck (slot 1: bare metal fins/armor)
    for i in range(13):
        fy = -4.6 + i * 0.76
        add_box(bm, (1.65, fy, 1.15), (1.15, 0.28, 1.85), bevel_amt=0.02, mat_idx=1)
    # Recessed brushed top deck panel
    add_box(bm, (-0.35, 0.0, 2.92), (3.1, 9.8, 0.16), bevel_amt=0.04, mat_idx=0)
    # Glowing RGB polymo strip along top (slot 2: ROG RGB acrylic accent)
    add_box(bm, (0.55, 0.8, 3.01), (0.34, 5.2, 0.06), mat_idx=2)
    add_box(bm, (0.05, 1.4, 3.01), (0.20, 3.6, 0.06), mat_idx=2)
    add_box(bm, (-0.42, -1.8, 3.01), (0.22, 2.2, 0.06), mat_idx=2)
    # Side stainless rear I/O shield bays
    for py, pw in [(-3.4, 1.6), (-1.4, 1.6), (0.6, 1.6), (2.6, 1.6)]:
        add_box(bm, (-2.10, py, 1.25), (0.16, pw, 1.55), mat_idx=1)
    # UV top face 0..1 for T_ASUS_Heatsink.png
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.normal.z > 0.7 and f.material_index == 0:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + 2.0) / 4.0, (co.y + 5.3) / 10.6)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.25 + 0.5, co.y * 0.25 + 0.5)
    finish_and_export("SM_ASUS_VRM_IO_Shroud", bm, [make_mat("Heatsink"), make_mat("Metal"), make_mat("ROGAccent")])


def build_vrm_top_heatsink():
    bm = bmesh.new()
    # Thick anodized base block
    add_box(bm, (0, 0, 0.45), (9.2, 2.1, 0.90), bevel_amt=0.06, mat_idx=0)
    # 15 angular fin ridges
    for i in range(15):
        fx = -4.2 + i * 0.60
        add_box(bm, (fx, 0, 1.25), (0.28, 1.98, 1.15), bevel_amt=0.025, mat_idx=0)
    # Brushed titanium spine bar & heatpipe end cap
    add_box(bm, (0, -0.35, 1.84), (9.0, 0.72, 0.14), bevel_amt=0.03, mat_idx=1)
    add_cylinder(bm, (-4.7, 0.0, 0.95), 0.28, 0.35, segs=16, rot_mat=Matrix.Rotation(math.pi * 0.5, 4, 'Y'), mat_idx=1)
    # Crimson ROG accent stripe
    add_box(bm, (0, 0.58, 1.85), (6.6, 0.18, 0.06), mat_idx=2)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.normal.z > 0.7 and f.material_index == 0:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + 4.6) / 9.2, (co.y + 1.05) / 2.1)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.2 + 0.5, co.z * 0.2 + 0.5)
    finish_and_export("SM_ASUS_VRM_TopHeatsink", bm, [make_mat("Heatsink"), make_mat("Metal"), make_mat("ROGAccent")])


def build_pch_armor():
    bm = bmesh.new()
    # Wide angular Z790 chipset heatsink armor
    add_box(bm, (0, 0, 0.42), (5.6, 5.2, 0.84), bevel_amt=0.10, bevel_segs=2, mat_idx=0)
    add_box(bm, (-0.15, 0.1, 0.88), (4.8, 4.4, 0.24), bevel_amt=0.06, bevel_segs=2, mat_idx=0)
    # Diagonal milled metallic accent blades
    add_box(bm, (0.0, -0.8, 1.02), (4.2, 0.26, 0.08), mat_idx=1)
    add_box(bm, (0.0, 0.8, 1.02), (4.2, 0.26, 0.08), mat_idx=1)
    # Glowing crimson ROG slash
    add_box(bm, (0.0, 0.0, 1.03), (3.8, 0.24, 0.05), mat_idx=2)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.normal.z > 0.7 and f.material_index == 0:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + 2.8) / 5.6, (co.y + 2.6) / 5.2)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.25 + 0.5, co.y * 0.25 + 0.5)
    finish_and_export("SM_ASUS_PCH_Armor", bm, [make_mat("Heatsink"), make_mat("Metal"), make_mat("ROGAccent")])


def build_m2_heatsink():
    bm = bmesh.new()
    # Low-profile brushed dark aluminum M.2 shield
    add_box(bm, (0, 0, 0.22), (9.2, 2.0, 0.44), bevel_amt=0.05, bevel_segs=2, mat_idx=0)
    # Center raised heat-spreader rib
    add_box(bm, (0, 0, 0.48), (8.6, 0.9, 0.14), bevel_amt=0.03, mat_idx=0)
    # Q-Latch metallic end screws
    add_cylinder(bm, (-4.15, 0, 0.48), 0.24, 0.16, segs=16, mat_idx=1)
    add_cylinder(bm, (4.15, 0, 0.48), 0.24, 0.16, segs=16, mat_idx=1)
    # Thin ROG crimson accent bar
    add_box(bm, (-1.2, 0.58, 0.46), (5.0, 0.12, 0.04), mat_idx=2)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.normal.z > 0.7 and f.material_index == 0:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + 4.6) / 9.2, (co.y + 1.0) / 2.0)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.25 + 0.5, co.y * 0.25 + 0.5)
    finish_and_export("SM_ASUS_M2_Heatsink", bm, [make_mat("Heatsink"), make_mat("Metal"), make_mat("ROGAccent")])


def build_ddr5_slot():
    bm = bmesh.new()
    # Sleek matte-black DDR5 dual wall channel (slot 0)
    add_box(bm, (-0.30, 0, 0.48), (0.24, 11.4, 0.96), bevel_amt=0.03, mat_idx=0)
    add_box(bm, (0.30, 0, 0.48), (0.24, 11.4, 0.96), bevel_amt=0.03, mat_idx=0)
    add_box(bm, (0, 0, 0.20), (0.76, 11.4, 0.40), mat_idx=0)
    # Gold contact rail strip inside slot (slot 1)
    add_box(bm, (0, 0, 0.44), (0.14, 10.6, 0.12), mat_idx=1)
    # Keyway notch
    add_box(bm, (0, 0.35, 0.60), (0.32, 0.20, 0.62), mat_idx=0)
    # End latches
    add_box(bm, (0, -5.92, 0.66), (0.86, 0.48, 1.24), bevel_amt=0.04, mat_idx=0)
    add_box(bm, (0, 5.92, 0.66), (0.86, 0.48, 1.24), bevel_amt=0.04, mat_idx=0)
    # Crimson ROG tiny accent latch cap on top end
    add_box(bm, (0, -5.92, 1.29), (0.72, 0.34, 0.08), mat_idx=2)
    apply_box_uv(bm, 0.28)
    finish_and_export("SM_ASUS_DDR5_Slot", bm, [make_mat("Polymer"), make_mat("Gold"), make_mat("ROGAccent")])


def build_pcie_safeslot():
    bm = bmesh.new()
    # Reinforced stainless steel SafeSlot armored outer walls (slot 1: steel)
    add_box(bm, (0, -0.44, 0.49), (12.6, 0.26, 0.98), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0, 0.44, 0.49), (12.6, 0.26, 0.98), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0, 0, 0.22), (12.4, 1.02, 0.44), mat_idx=0)
    add_box(bm, (-3.6, 0, 0.58), (0.28, 0.86, 0.60), mat_idx=0)
    # Rear quick-release latch wing
    add_box(bm, (6.5, 0, 0.56), (0.74, 1.42, 0.64), bevel_amt=0.04, mat_idx=0)
    apply_box_uv(bm, 0.25)
    finish_and_export("SM_ASUS_PCIe_SafeSlot", bm, [make_mat("Polymer"), make_mat("Steel")])


def build_pcie_x1():
    bm = bmesh.new()
    add_box(bm, (0, -0.34, 0.44), (2.4, 0.20, 0.88), bevel_amt=0.025, mat_idx=0)
    add_box(bm, (0, 0.34, 0.44), (2.4, 0.20, 0.88), bevel_amt=0.025, mat_idx=0)
    add_box(bm, (0, 0, 0.20), (2.4, 0.82, 0.40), mat_idx=0)
    add_box(bm, (0, 0, 0.42), (2.1, 0.14, 0.10), mat_idx=1)
    apply_box_uv(bm, 0.5)
    finish_and_export("SM_ASUS_PCIe_x1", bm, [make_mat("Polymer"), make_mat("Gold")])


def build_atx24():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.72), (1.7, 9.2, 1.44), bevel_amt=0.04, mat_idx=0)
    for r in range(12):
        py = -4.05 + r * 0.736
        for c in range(2):
            px = -0.36 + c * 0.72
            add_box(bm, (px, py, 1.43), (0.48, 0.48, 0.10), mat_idx=0)
            add_cylinder(bm, (px, py, 1.40), 0.08, 0.22, segs=8, mat_idx=1)
    add_box(bm, (-0.98, 0, 0.85), (0.26, 1.35, 0.92), mat_idx=0)
    apply_box_uv(bm, 0.3)
    finish_and_export("SM_ASUS_ATX24", bm, [make_mat("Polymer"), make_mat("Gold")])


def build_eps8():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.68), (2.8, 1.4, 1.36), bevel_amt=0.04, mat_idx=0)
    for c in range(4):
        px = -0.90 + c * 0.60
        for sy in (-0.32, 0.32):
            add_cylinder(bm, (px, sy, 1.30), 0.08, 0.24, segs=8, mat_idx=1)
    apply_box_uv(bm, 0.4)
    finish_and_export("SM_ASUS_EPS8", bm, [make_mat("Polymer"), make_mat("Gold")])


def build_vrm_choke():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.40), (1.12, 1.12, 0.80), bevel_amt=0.08, bevel_segs=2, mat_idx=0)
    add_box(bm, (-0.57, 0, 0.18), (0.08, 0.72, 0.34), mat_idx=1)
    add_box(bm, (0.57, 0, 0.18), (0.08, 0.72, 0.34), mat_idx=1)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.normal.z > 0.7 and f.material_index == 0:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + 0.56) / 1.12, 1.0 - (co.y + 0.56) / 1.12)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.4 + 0.5, co.z * 0.4 + 0.5)
    finish_and_export("SM_ASUS_VRM_Choke", bm, [make_mat("Ferrite"), make_mat("Tin")])


def build_drmos():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.11), (0.86, 0.86, 0.22), bevel_amt=0.03, mat_idx=0)
    # Exposed solder pads around rim (slot 1)
    for k in range(3):
        ox = -0.26 + k * 0.26
        add_box(bm, (ox, -0.45, 0.045), (0.14, 0.14, 0.09), mat_idx=1)
        add_box(bm, (ox, 0.45, 0.045), (0.14, 0.14, 0.09), mat_idx=1)
    apply_box_uv(bm, 0.8)
    finish_and_export("SM_ASUS_DrMOS", bm, [make_mat("Epoxy"), make_mat("Tin")])


def build_solid_cap(name: str, bulged: bool):
    bm = bmesh.new()
    r = 0.38 if bulged else 0.36
    h = 0.96
    # Base polymer seat + silver leads (slot 1)
    add_box(bm, (0, 0, 0.06), (0.78, 0.78, 0.12), bevel_amt=0.02, mat_idx=0)
    add_box(bm, (-0.30, 0, 0.045), (0.28, 0.18, 0.09), mat_idx=1)
    add_box(bm, (0.30, 0, 0.045), (0.28, 0.18, 0.09), mat_idx=1)
    # Cylindrical matte-black 5K solid polymer sleeve (slot 0)
    add_cylinder(bm, (0, 0, 0.12 + (h - 0.14) * 0.5), r, h - 0.14, segs=28, bevel_amt=0.03, mat_idx=0)
    # Top aluminum vent disc (slot 1)
    if bulged:
        geom = bmesh.ops.create_uvsphere(bm, u_segments=22, v_segments=12, radius=r * 0.90)
        verts = geom["verts"]
        bmesh.ops.transform(bm, matrix=Matrix.Translation((0.02, -0.01, h - 0.05)) @ Matrix.Diagonal((1.0, 1.0, 0.52, 1.0)), verts=verts)
        for f in {f for v in verts for f in v.link_faces}:
            f.material_index = 1
    else:
        add_cylinder(bm, (0, 0, h - 0.01), r * 0.85, 0.06, segs=24, bevel_amt=0.01, mat_idx=1)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 0 and abs(f.normal.z) < 0.7:
            for loop in f.loops:
                co = loop.vert.co
                ang = math.atan2(co.y, co.x)
                loop[uv_layer].uv = ((ang + math.pi) / (2.0 * math.pi), max(0.0, min(1.0, co.z / h)))
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.8 + 0.5, co.y * 0.8 + 0.5)
    finish_and_export(name, bm, [make_mat("SolidCap"), make_mat("Aluminum")])


def build_ic_qfp():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.13), (1.32, 1.32, 0.24), bevel_amt=0.03, bevel_segs=2, mat_idx=0)
    for i in range(8):
        off = -0.52 + i * 0.148
        add_box(bm, (off, -0.78, 0.045), (0.07, 0.26, 0.075), mat_idx=1)
        add_box(bm, (off, 0.78, 0.045), (0.07, 0.26, 0.075), mat_idx=1)
        add_box(bm, (-0.78, off, 0.045), (0.26, 0.07, 0.075), mat_idx=1)
        add_box(bm, (0.78, off, 0.045), (0.26, 0.07, 0.075), mat_idx=1)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.normal.z > 0.7 and f.material_index == 0:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + 0.66) / 1.32, 1.0 - (co.y + 0.66) / 1.32)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.4 + 0.5, co.y * 0.4 + 0.5)
    finish_and_export("SM_ASUS_IC_QFP", bm, [make_mat("Epoxy"), make_mat("Tin")])


def build_ic_soic8():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.11), (1.05, 0.90, 0.22), bevel_amt=0.025, mat_idx=0)
    for i in range(4):
        px = -0.375 + i * 0.25
        add_box(bm, (px, -0.56, 0.04), (0.09, 0.24, 0.07), mat_idx=1)
        add_box(bm, (px, 0.56, 0.04), (0.09, 0.24, 0.07), mat_idx=1)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.normal.z > 0.7 and f.material_index == 0:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = ((co.x + 0.525) / 1.05, 1.0 - (co.y + 0.45) / 0.90)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.5 + 0.5, co.y * 0.5 + 0.5)
    finish_and_export("SM_ASUS_IC_SOIC8", bm, [make_mat("Epoxy"), make_mat("Tin")])


def build_smd_resistor():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.07), (0.36, 0.22, 0.14), bevel_amt=0.015, mat_idx=0)
    add_box(bm, (-0.22, 0, 0.07), (0.12, 0.23, 0.145), bevel_amt=0.01, mat_idx=1)
    add_box(bm, (0.22, 0, 0.07), (0.12, 0.23, 0.145), bevel_amt=0.01, mat_idx=1)
    apply_box_uv(bm, 1.2)
    finish_and_export("SM_ASUS_SMD_Resistor", bm, [make_mat("ResBody"), make_mat("Tin")])


def build_smd_cap():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.07), (0.26, 0.20, 0.14), bevel_amt=0.015, mat_idx=0)
    add_box(bm, (-0.16, 0, 0.07), (0.10, 0.21, 0.145), bevel_amt=0.01, mat_idx=1)
    add_box(bm, (0.16, 0, 0.07), (0.10, 0.21, 0.145), bevel_amt=0.01, mat_idx=1)
    apply_box_uv(bm, 1.4)
    finish_and_export("SM_ASUS_SMD_Cap", bm, [make_mat("CeramicTan"), make_mat("Tin")])


def build_smd_fuse():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.11), (0.52, 0.36, 0.22), bevel_amt=0.025, mat_idx=0)
    add_box(bm, (-0.34, 0, 0.11), (0.18, 0.38, 0.23), bevel_amt=0.02, mat_idx=1)
    add_box(bm, (0.34, 0, 0.11), (0.18, 0.38, 0.23), bevel_amt=0.02, mat_idx=1)
    apply_box_uv(bm, 0.9)
    finish_and_export("SM_ASUS_SMD_Fuse", bm, [make_mat("CeramicWhite"), make_mat("Tin")])


def build_cmos_battery():
    bm = bmesh.new()
    add_cylinder(bm, (0, 0, 0.14), 1.16, 0.28, segs=28, bevel_amt=0.03, mat_idx=0)
    add_cylinder(bm, (0, 0, 0.30), 0.98, 0.24, segs=28, bevel_amt=0.02, mat_idx=1)
    add_box(bm, (0, -0.96, 0.42), (0.50, 0.34, 0.12), mat_idx=1)
    apply_box_uv(bm, 0.45)
    finish_and_export("SM_ASUS_CMOS_Battery", bm, [make_mat("Polymer"), make_mat("Steel")])


def build_sata_port():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.48), (1.7, 1.45, 0.96), bevel_amt=0.04, mat_idx=0)
    add_box(bm, (0.28, 0, 0.95), (0.95, 1.05, 0.10), mat_idx=1)
    apply_box_uv(bm, 0.5)
    finish_and_export("SM_ASUS_SATA_Port", bm, [make_mat("Polymer"), make_mat("Gold")])


def build_usb_header():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.32), (1.45, 0.65, 0.64), bevel_amt=0.03, mat_idx=0)
    for k in range(3):
        px = -0.45 + k * 0.45
        add_cylinder(bm, (px, 0, 0.64), 0.055, 0.36, segs=8, mat_idx=1)
    apply_box_uv(bm, 0.6)
    finish_and_export("SM_ASUS_USB_Header", bm, [make_mat("Polymer"), make_mat("Gold")])


def build_crystal_smd():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.09), (0.48, 0.30, 0.18), bevel_amt=0.02, mat_idx=1)
    add_box(bm, (-0.22, 0, 0.04), (0.14, 0.28, 0.08), mat_idx=1)
    add_box(bm, (0.22, 0, 0.04), (0.14, 0.28, 0.08), mat_idx=1)
    apply_box_uv(bm, 1.2)
    finish_and_export("SM_ASUS_Crystal_SMD", bm, [make_mat("Polymer"), make_mat("Steel")])


def build_test_pad():
    bm = bmesh.new()
    add_cylinder(bm, (0, 0, 0.02), 0.36, 0.04, segs=24, bevel_amt=0.01, mat_idx=1)
    add_cylinder(bm, (0, 0, 0.042), 0.22, 0.025, segs=20, bevel_amt=0.008, mat_idx=1)
    apply_box_uv(bm, 1.2)
    finish_and_export("SM_ASUS_TestPad", bm, [make_mat("Polymer"), make_mat("Gold")])


def main():
    clear_scene()
    with open(JSON_PATH, "r", encoding="utf-8") as f:
        data = json.load(f)

    build_asus_pcb(data)
    build_lga1700()
    build_vrm_io_shroud()
    build_vrm_top_heatsink()
    build_pch_armor()
    build_m2_heatsink()
    build_ddr5_slot()
    build_pcie_safeslot()
    build_pcie_x1()
    build_atx24()
    build_eps8()
    build_vrm_choke()
    build_drmos()
    build_solid_cap("SM_ASUS_SolidCap", bulged=False)
    build_solid_cap("SM_ASUS_SolidCap_Fault", bulged=True)
    build_ic_qfp()
    build_ic_soic8()
    build_smd_resistor()
    build_smd_cap()
    build_smd_fuse()
    build_cmos_battery()
    build_sata_port()
    build_usb_header()
    build_crystal_smd()
    build_test_pad()
    print(f"All 25 ASUS ROG Z790 FBX meshes exported to {OUT_DIR}")


if __name__ == "__main__":
    main()
