"""
Blender 5.3.1 headless procedural mesh generator for CircuitScraper.
Generates 24 detailed, beveled, properly UV-mapped FBX meshes into Assets/Meshes/
using centimeter scale (1 Blender unit = 1 cm) for exact 1:1 Unreal Engine 5 import.
"""

import math
import os
import bpy
import bmesh
from mathutils import Matrix, Vector


OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Assets", "Meshes")
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = 'METRIC'
    bpy.context.scene.unit_settings.scale_length = 0.01  # 1 unit = 1 cm


def make_mat(name: str, color=(0.5, 0.5, 0.5, 1.0)):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name=name)
        mat.diffuse_color = color
    return mat


def add_box(bm, center, size, bevel_amt=0.0, bevel_segs=1, mat_idx=0):
    geom = bmesh.ops.create_cube(bm, size=1.0)
    verts = geom["verts"]
    mat_scale = Matrix.Diagonal((size[0], size[1], size[2], 1.0))
    mat_trans = Matrix.Translation(center)
    bmesh.ops.transform(bm, matrix=mat_trans @ mat_scale, verts=verts)

    edges = list({e for v in verts for e in v.link_edges})
    faces = list({f for v in verts for f in v.link_faces})
    for f in faces:
        f.material_index = mat_idx

    if bevel_amt > 0.0:
        res = bmesh.ops.bevel(
            bm, geom=edges, offset=bevel_amt, segments=bevel_segs,
            profile=0.5, affect='EDGES', clamp_overlap=True
        )
        for f in res.get("faces", []):
            f.material_index = mat_idx
    return verts


def add_cylinder(bm, center, radius, depth, segs=24, rot_euler=(0, 0, 0), bevel_amt=0.0, mat_idx=0):
    geom = bmesh.ops.create_cone(
        bm, cap_ends=True, cap_tris=False, segments=segs,
        radius1=radius, radius2=radius, depth=depth
    )
    verts = geom["verts"]
    rot_m = Matrix.Identity(4)
    if rot_euler != (0, 0, 0):
        from mathutils import Euler
        rot_m = Euler(rot_euler, 'XYZ').to_matrix().to_4x4()
    bmesh.ops.transform(bm, matrix=Matrix.Translation(center) @ rot_m, verts=verts)
    faces = list({f for v in verts for f in v.link_faces})
    for f in faces:
        f.material_index = mat_idx
    if bevel_amt > 0.0:
        cap_edges = [e for e in {e for v in verts for e in v.link_edges} if len(e.link_faces) == 2]
        top_bot_edges = [e for e in cap_edges if abs(e.verts[0].co.z - e.verts[1].co.z) < 1e-4]
        if top_bot_edges:
            res = bmesh.ops.bevel(bm, geom=top_bot_edges, offset=bevel_amt, segments=2, affect='EDGES', clamp_overlap=True)
            for f in res.get("faces", []):
                f.material_index = mat_idx
    return verts


def add_cone(bm, center, r1, r2, depth, segs=20, mat_idx=0):
    geom = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r1, radius2=r2, depth=depth)
    verts = geom["verts"]
    bmesh.ops.transform(bm, matrix=Matrix.Translation(center), verts=verts)
    for f in {f for v in verts for f in v.link_faces}:
        f.material_index = mat_idx
    return verts


def apply_box_uv(bm, scale=1.0):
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

    out_path = os.path.join(OUT_DIR, f"{name}.fbx")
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


def build_pcb():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.11), (30.0, 24.0, 0.22), bevel_amt=0.04, bevel_segs=2, mat_idx=0)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            u = (co.x + 15.0) / 30.0
            v = 1.0 - (co.y + 12.0) / 24.0
            loop[uv_layer].uv = (u, v)
    finish_and_export("SM_PCB_Substrate", bm, [make_mat("PCB")])


def build_cpu_socket():
    bm = bmesh.new()
    # Carrier frame (slot 0: dark polymer)
    add_box(bm, (0, 0, 0.22), (6.6, 6.6, 0.44), bevel_amt=0.06, bevel_segs=2, mat_idx=0)
    # Recessed pin-grid bed
    add_box(bm, (0, 0, 0.45), (5.0, 5.0, 0.08), mat_idx=1)
    # Metallic ILM retention frame rails (slot 1: silver steel)
    add_box(bm, (-2.65, 0, 0.56), (0.65, 6.2, 0.18), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (2.65, 0, 0.56), (0.65, 6.2, 0.18), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0, -2.65, 0.56), (5.6, 0.72, 0.18), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0, 2.65, 0.56), (5.6, 0.72, 0.18), bevel_amt=0.03, mat_idx=1)
    # Hinged center load plate (slightly chamfered metal)
    add_box(bm, (0, 0, 0.62), (4.6, 4.6, 0.14), bevel_amt=0.04, bevel_segs=2, mat_idx=1)
    # Load lever arm along right side
    add_cylinder(bm, (3.42, -0.2, 0.36), 0.11, 5.6, segs=12, rot_euler=(math.pi * 0.5, 0, 0), mat_idx=1)
    add_cylinder(bm, (3.42, 2.7, 0.36), 0.16, 0.7, segs=12, rot_euler=(0, math.pi * 0.5, 0), mat_idx=1)
    apply_box_uv(bm, 0.25)
    finish_and_export("SM_CPU_Socket", bm, [make_mat("Polymer"), make_mat("Steel")])


def build_dimm_slot():
    bm = bmesh.new()
    # Split body walls around central channel
    add_box(bm, (-0.34, 0, 0.52), (0.28, 12.2, 1.04), bevel_amt=0.03, mat_idx=0)
    add_box(bm, (0.34, 0, 0.52), (0.28, 12.2, 1.04), bevel_amt=0.03, mat_idx=0)
    add_box(bm, (0, 0, 0.22), (0.85, 12.2, 0.44), mat_idx=0)
    # Gold contact rail strip inside slot
    add_box(bm, (0, 0, 0.46), (0.14, 11.4, 0.12), mat_idx=1)
    # Center notch keyway
    add_box(bm, (0, 0.5, 0.62), (0.34, 0.22, 0.65), mat_idx=0)
    # Angled end latches
    add_box(bm, (0, -6.28, 0.68), (0.95, 0.55, 1.25), bevel_amt=0.04, mat_idx=0)
    add_box(bm, (0, 6.28, 0.68), (0.95, 0.55, 1.25), bevel_amt=0.04, mat_idx=0)
    apply_box_uv(bm, 0.25)
    finish_and_export("SM_DIMM_Slot", bm, [make_mat("Polymer"), make_mat("Gold")])


def build_pcie_slot():
    bm = bmesh.new()
    # Metallic armored outer shroud (slot 1: steel)
    add_box(bm, (0, -0.45, 0.50), (12.8, 0.26, 1.00), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0, 0.45, 0.50), (12.8, 0.26, 1.00), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0, 0, 0.22), (12.8, 1.05, 0.44), mat_idx=0)
    add_box(bm, (-3.6, 0, 0.60), (0.28, 0.90, 0.62), mat_idx=0)
    # Rear retention wing clip
    add_box(bm, (6.55, 0, 0.56), (0.75, 1.45, 0.65), bevel_amt=0.04, mat_idx=0)
    apply_box_uv(bm, 0.25)
    finish_and_export("SM_PCIe_Slot", bm, [make_mat("Polymer"), make_mat("Steel")])


def build_pch_heatsink():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.28), (5.2, 4.4, 0.56), bevel_amt=0.05, mat_idx=0)
    # 11 thin parallel cooling fins
    for i in range(11):
        fx = -2.3 + i * 0.46
        add_box(bm, (fx, 0, 0.88), (0.22, 4.2, 0.72), bevel_amt=0.02, mat_idx=0)
    # Brushed top accent bar + corner mounting screws
    add_box(bm, (0, 0, 1.24), (2.2, 4.2, 0.08), mat_idx=1)
    add_cylinder(bm, (-2.2, -1.8, 0.62), 0.20, 0.16, segs=12, mat_idx=1)
    add_cylinder(bm, (2.2, 1.8, 0.62), 0.20, 0.16, segs=12, mat_idx=1)
    apply_box_uv(bm, 0.3)
    finish_and_export("SM_PCH_Heatsink", bm, [make_mat("AnodizedDark"), make_mat("Steel")])


def build_vrm_heatsink():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.35), (9.5, 2.1, 0.70), bevel_amt=0.05, mat_idx=0)
    for i in range(14):
        fx = -4.2 + i * 0.646
        add_box(bm, (fx, 0, 1.20), (0.26, 2.0, 1.15), bevel_amt=0.02, mat_idx=0)
    add_box(bm, (0, 0.55, 1.78), (9.4, 0.8, 0.10), mat_idx=1)
    apply_box_uv(bm, 0.3)
    finish_and_export("SM_VRM_Heatsink", bm, [make_mat("AnodizedDark"), make_mat("Steel")])


def build_io_cluster():
    bm = bmesh.new()
    # Main brushed steel shield housing
    add_box(bm, (0, 0, 1.50), (4.4, 9.6, 3.0), bevel_amt=0.08, bevel_segs=2, mat_idx=0)
    # Recessed USB-A / RJ45 / HDMI port bays along outer -X face
    for py, ph, pz in [(-3.4, 1.8, 1.4), (-1.4, 1.5, 1.2), (0.6, 1.8, 1.5), (2.4, 1.2, 1.0)]:
        add_box(bm, (-2.22, py, pz), (0.18, ph * 0.9, 1.35), mat_idx=1)
    # Stacked 3.5mm audio jacks
    for dy, dz in [(3.8, 0.8), (3.8, 1.55), (3.8, 2.3)]:
        add_cylinder(bm, (-2.28, dy, dz), 0.28, 0.25, segs=16, rot_euler=(0, math.pi * 0.5, 0), mat_idx=1)
    apply_box_uv(bm, 0.2)
    finish_and_export("SM_IO_Cluster", bm, [make_mat("Steel"), make_mat("Polymer")])


def build_atx24():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.72), (1.8, 9.2, 1.44), bevel_amt=0.04, mat_idx=0)
    # 2x12 pin cells
    for r in range(12):
        py = -4.05 + r * 0.736
        for c in range(2):
            px = -0.36 + c * 0.72
            add_box(bm, (px, py, 1.42), (0.50, 0.50, 0.14), mat_idx=1)
            add_cylinder(bm, (px, py, 1.40), 0.08, 0.22, segs=8, mat_idx=2)
    # Side locking tab
    add_box(bm, (-1.02, 0, 0.85), (0.28, 1.4, 0.95), mat_idx=0)
    apply_box_uv(bm, 0.3)
    finish_and_export("SM_ATX24_Connector", bm, [make_mat("Polymer"), make_mat("DarkRecess"), make_mat("Gold")])


def build_cmos_battery():
    bm = bmesh.new()
    add_cylinder(bm, (0, 0, 0.16), 1.18, 0.32, segs=28, bevel_amt=0.03, mat_idx=0)
    # Silver CR2032 coin cell
    add_cylinder(bm, (0, 0, 0.34), 1.00, 0.26, segs=28, bevel_amt=0.02, mat_idx=1)
    # Retention clip
    add_box(bm, (0, 1.02, 0.44), (0.55, 0.38, 0.14), mat_idx=1)
    apply_box_uv(bm, 0.5)
    finish_and_export("SM_CMOS_Battery", bm, [make_mat("Polymer"), make_mat("Steel")])


def build_sata_header():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.55), (1.6, 3.0, 1.10), bevel_amt=0.04, mat_idx=0)
    add_box(bm, (0.2, -0.7, 1.08), (0.8, 1.1, 0.14), mat_idx=1)
    add_box(bm, (0.2, 0.7, 1.08), (0.8, 1.1, 0.14), mat_idx=1)
    apply_box_uv(bm, 0.4)
    finish_and_export("SM_SATA_Header", bm, [make_mat("Polymer"), make_mat("Gold")])


def build_cap(name: str, bulged: bool):
    bm = bmesh.new()
    r = 0.52 if bulged else 0.50
    h = 1.60
    # Crimped rubber base gasket (slot 0: jacket? Wait: make slot 0 = sleeve, slot 1 = metal top/leads)
    add_cylinder(bm, (0, 0, 0.08), r * 0.94, 0.16, segs=28, mat_idx=1)
    # Main cylindrical jacket (slot 0)
    add_cylinder(bm, (0, 0, 0.14 + (h - 0.18) * 0.5), r, h - 0.18, segs=32, bevel_amt=0.04, mat_idx=0)
    # Top aluminum vent disc (slot 1)
    if bulged:
        geom = bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=14, radius=r * 0.88)
        verts = geom["verts"]
        bmesh.ops.transform(bm, matrix=Matrix.Translation((0.03, -0.02, h - 0.06)) @ Matrix.Diagonal((1.0, 1.0, 0.48, 1.0)), verts=verts)
        for f in {f for v in verts for f in v.link_faces}:
            f.material_index = 1
    else:
        add_cylinder(bm, (0, 0, h - 0.01), r * 0.84, 0.08, segs=28, bevel_amt=0.01, mat_idx=1)
        # Subtle K-score cross grooves on top vent
        add_box(bm, (0, 0, h + 0.035), (r * 1.15, 0.035, 0.015), mat_idx=1)
        add_box(bm, (0, 0, h + 0.035), (0.035, r * 1.15, 0.015), mat_idx=1)
    # Cylindrical side UV for crisp printed label wrapping!
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 0 and abs(f.normal.z) < 0.7:
            for loop in f.loops:
                co = loop.vert.co
                ang = math.atan2(co.y, co.x)
                u = (ang + math.pi) / (2.0 * math.pi)
                v = max(0.0, min(1.0, co.z / h))
                loop[uv_layer].uv = (u, v)
        else:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (co.x * 0.5 + 0.5, co.y * 0.5 + 0.5)

    finish_and_export(name, bm, [make_mat("CapSleeve"), make_mat("Aluminum")])


def build_mosfet_dpak():
    bm = bmesh.new()
    add_box(bm, (0, -0.1, 0.16), (1.2, 1.0, 0.32), bevel_amt=0.04, mat_idx=0)
    # Wide upper metallic drain tab
    add_box(bm, (0, 0.56, 0.09), (1.05, 0.45, 0.18), bevel_amt=0.02, mat_idx=1)
    # 2 front gull-wing legs
    for lx in (-0.36, 0.36):
        add_box(bm, (lx, -0.72, 0.06), (0.20, 0.38, 0.10), mat_idx=1)
    apply_box_uv(bm, 0.6)
    finish_and_export("SM_MOSFET_DPAK", bm, [make_mat("Epoxy"), make_mat("Tin")])


def build_regulator_sot223():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.19), (1.8, 1.15, 0.38), bevel_amt=0.04, mat_idx=0)
    add_box(bm, (0, 0.72, 0.08), (1.15, 0.45, 0.16), bevel_amt=0.02, mat_idx=1)
    for lx in (-0.58, 0.0, 0.58):
        add_box(bm, (lx, -0.74, 0.06), (0.22, 0.42, 0.10), mat_idx=1)
    apply_box_uv(bm, 0.5)
    finish_and_export("SM_Regulator_SOT223", bm, [make_mat("Epoxy"), make_mat("Tin")])


def build_choke():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.45), (1.5, 1.5, 0.90), bevel_amt=0.09, bevel_segs=2, mat_idx=0)
    # Side wrap terminals
    add_box(bm, (-0.76, 0, 0.22), (0.08, 0.95, 0.42), mat_idx=1)
    add_box(bm, (0.76, 0, 0.22), (0.08, 0.95, 0.42), mat_idx=1)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            if f.normal.z > 0.7:
                loop[uv_layer].uv = ((co.x + 0.75) / 1.5, 1.0 - (co.y + 0.75) / 1.5)
            else:
                loop[uv_layer].uv = (co.x * 0.4 + 0.5, co.z * 0.4 + 0.5)
    finish_and_export("SM_Choke_Inductor", bm, [make_mat("Ferrite"), make_mat("Tin")])


def build_ic_qfp():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.15), (2.4, 2.4, 0.26), bevel_amt=0.04, bevel_segs=2, mat_idx=0)
    # 12 gull-wing pins per side (48 total!)
    for i in range(12):
        off = -0.99 + i * 0.18
        add_box(bm, (off, -1.32, 0.05), (0.08, 0.30, 0.08), mat_idx=1)
        add_box(bm, (off, 1.32, 0.05), (0.08, 0.30, 0.08), mat_idx=1)
        add_box(bm, (-1.32, off, 0.05), (0.30, 0.08, 0.08), mat_idx=1)
        add_box(bm, (1.32, off, 0.05), (0.30, 0.08, 0.08), mat_idx=1)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            if f.normal.z > 0.7:
                loop[uv_layer].uv = ((co.x + 1.2) / 2.4, 1.0 - (co.y + 1.2) / 2.4)
            else:
                loop[uv_layer].uv = (co.x * 0.3 + 0.5, co.y * 0.3 + 0.5)
    finish_and_export("SM_IC_QFP", bm, [make_mat("Epoxy"), make_mat("Tin")])


def build_ic_soic8():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.12), (1.1, 1.3, 0.22), bevel_amt=0.03, mat_idx=0)
    for i in range(4):
        py = -0.45 + i * 0.30
        add_box(bm, (-0.66, py, 0.045), (0.28, 0.10, 0.07), mat_idx=1)
        add_box(bm, (0.66, py, 0.045), (0.28, 0.10, 0.07), mat_idx=1)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            loop[uv_layer].uv = ((co.x + 0.55) / 1.1, 1.0 - (co.y + 0.65) / 1.3)
    finish_and_export("SM_IC_SOIC8", bm, [make_mat("Epoxy"), make_mat("Tin")])


def build_smd_resistor():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.08), (0.72, 0.38, 0.16), bevel_amt=0.02, mat_idx=0)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            loop[uv_layer].uv = ((co.x + 0.36) / 0.72, 1.0 - (co.y + 0.19) / 0.38)
    finish_and_export("SM_SMD_Resistor", bm, [make_mat("SMDRes")])


def build_smd_cap():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.09), (0.44, 0.36, 0.18), bevel_amt=0.02, mat_idx=0)
    add_box(bm, (-0.28, 0, 0.09), (0.16, 0.38, 0.19), bevel_amt=0.02, mat_idx=1)
    add_box(bm, (0.28, 0, 0.09), (0.16, 0.38, 0.19), bevel_amt=0.02, mat_idx=1)
    apply_box_uv(bm, 1.0)
    finish_and_export("SM_SMD_Cap", bm, [make_mat("CeramicTan"), make_mat("Tin")])


def build_smd_fuse():
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.14), (0.70, 0.52, 0.28), bevel_amt=0.03, mat_idx=0)
    add_box(bm, (-0.45, 0, 0.14), (0.24, 0.56, 0.30), bevel_amt=0.03, mat_idx=1)
    add_box(bm, (0.45, 0, 0.14), (0.24, 0.56, 0.30), bevel_amt=0.03, mat_idx=1)
    apply_box_uv(bm, 0.8)
    finish_and_export("SM_SMD_Fuse", bm, [make_mat("CeramicWhite"), make_mat("Tin")])


def build_test_pad():
    bm = bmesh.new()
    add_cylinder(bm, (0, 0, 0.025), 0.50, 0.05, segs=24, bevel_amt=0.01, mat_idx=0)
    add_cylinder(bm, (0, 0, 0.052), 0.28, 0.03, segs=20, bevel_amt=0.01, mat_idx=0)
    apply_box_uv(bm, 1.0)
    finish_and_export("SM_TestPad", bm, [make_mat("Gold")])


def build_dmm_body():
    bm = bmesh.new()
    # Sculpted outer shock holster (slot 1: tactical dark rubber / hazard)
    add_box(bm, (0, 0, 1.9), (11.2, 19.2, 3.8), bevel_amt=0.45, bevel_segs=3, mat_idx=1)
    # Recessed inner faceplate (slot 0: UV-mapped 1:1 to T_DMMFace_D/R/N!)
    add_box(bm, (0, 0, 3.65), (9.8, 17.8, 0.72), bevel_amt=0.14, bevel_segs=2, mat_idx=0)
    # Rear kickstand wedge
    add_box(bm, (0, -3.5, 0.2), (6.8, 0.8, 0.4), mat_idx=1)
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
    finish_and_export("SM_DMM_Body", bm, [make_mat("DMMFace"), make_mat("DMMHolster")])


def build_dmm_dial():
    bm = bmesh.new()
    add_cylinder(bm, (0, 0, 0.28), 2.55, 0.56, segs=32, bevel_amt=0.06, mat_idx=0)
    # Tapered ergonomic selector ridge (slot 1: amber accent)
    add_box(bm, (0, 0, 0.72), (0.76, 4.75, 0.46), bevel_amt=0.08, bevel_segs=2, mat_idx=0)
    add_box(bm, (0, -1.65, 0.96), (0.34, 1.35, 0.09), mat_idx=1)
    apply_box_uv(bm, 0.25)
    finish_and_export("SM_DMM_Dial", bm, [make_mat("DialBody"), make_mat("AmberAccent")])


def build_probe_handle():
    bm = bmesh.new()
    # Exact needle tip at (0, 0, 0) pointing -Z, handle extends along +Z!
    add_cone(bm, (0, 0, 0.45), 0.015, 0.11, 0.90, segs=16, mat_idx=1)
    add_cylinder(bm, (0, 0, 1.75), 0.11, 1.75, segs=16, mat_idx=1)
    # Tapered insulated collar
    add_cone(bm, (0, 0, 3.05), 0.16, 0.52, 0.95, segs=20, mat_idx=0)
    # Safety finger guard flange
    add_cylinder(bm, (0, 0, 3.65), 0.88, 0.34, segs=24, bevel_amt=0.06, mat_idx=0)
    # Main ergonomic fluted grip
    add_cylinder(bm, (0, 0, 8.6), 0.56, 9.6, segs=20, bevel_amt=0.06, mat_idx=0)
    # Rubber grip rings
    for rz in (4.8, 5.7, 6.6, 7.5, 8.4):
        add_cylinder(bm, (0, 0, rz), 0.63, 0.30, segs=20, bevel_amt=0.04, mat_idx=0)
    # Rear flexible cable strain-relief boot
    add_cone(bm, (0, 0, 14.3), 0.46, 0.24, 1.9, segs=16, mat_idx=0)
    apply_box_uv(bm, 0.4)
    finish_and_export("SM_Probe_Handle", bm, [make_mat("ProbeRubber"), make_mat("Stainless")])


def main():
    clear_scene()
    build_pcb()
    build_cpu_socket()
    build_dimm_slot()
    build_pcie_slot()
    build_pch_heatsink()
    build_vrm_heatsink()
    build_io_cluster()
    build_atx24()
    build_cmos_battery()
    build_sata_header()
    build_cap("SM_Cap_Electrolytic", bulged=False)
    build_cap("SM_Cap_Bulged", bulged=True)
    build_mosfet_dpak()
    build_regulator_sot223()
    build_choke()
    build_ic_qfp()
    build_ic_soic8()
    build_smd_resistor()
    build_smd_cap()
    build_smd_fuse()
    build_test_pad()
    build_dmm_body()
    build_dmm_dial()
    build_probe_handle()
    print(f"All 24 FBX meshes exported to {OUT_DIR}")


if __name__ == "__main__":
    main()
