"""
Blender 5.3 headless generator for CircuitScraper Phase 1.1 through-hole pad and lead meshes.
Exports into Assets/Meshes/Pads/ using the exact same scale/axis convention as
GenerateNESBlenderAssets.py:
  - 1 Blender unit = 1 cm (imported in UE with uniform_scale=0.01)
  - global_scale=1.0, apply_unit_scale=True, apply_scale_options='FBX_SCALE_ALL'
  - axis_forward='-Z', axis_up='Y'

Meshes:
  - SM_THT_Pad_Circle: 32-segment beveled circular annular ring + rolled barrel lip
                       + split-vertex flat inner drill cap (r <= 0.50, normal strictly +Z)
  - SM_THT_Pad_Rect:   32-segment rounded-square annular ring + circular rolled barrel lip
                       + split-vertex flat inner drill cap (r <= 0.50, normal strictly +Z)
  - SM_THT_Lead:       16-segment unit cylinder (r=1, z=0..0.82) tapered to clipped chisel tip (z=1.0)
"""

import math
import os

import bmesh
import bpy

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(ROOT, "Assets", "Meshes", "Pads")
SEGS = 32
DRILL_R = 0.50


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name: str):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name)
    return mat


def rounded_square_point(theta: float, half_ext: float, corner_r: float):
    """Intersect ray from origin at angle theta with axis-aligned rounded square [-E, E]^2."""
    dx = math.cos(theta)
    dy = math.sin(theta)
    inner = max(0.0, half_ext - corner_r)

    # First hit bounding square [-E, E]^2
    tx = (half_ext / abs(dx)) if abs(dx) > 1e-8 else 1e9
    ty = (half_ext / abs(dy)) if abs(dy) > 1e-8 else 1e9
    t = min(tx, ty)
    x = dx * t
    y = dy * t

    # If inside a corner quadrant outside the straight edges, intersect that corner arc
    if abs(x) > inner and abs(y) > inner and corner_r > 1e-6:
        cx = math.copysign(inner, dx)
        cy = math.copysign(inner, dy)
        # Solve |(t*dx - cx, t*dy - cy)|^2 = corner_r^2
        # a*t^2 + 2*b*t + c = 0 (a = 1 since dx^2 + dy^2 = 1)
        b = -(cx * dx + cy * dy)
        c = (cx * cx + cy * cy) - corner_r * corner_r
        disc = max(0.0, b * b - c)
        t_arc = -b + math.sqrt(disc)
        x = dx * t_arc
        y = dy * t_arc

    return x, y


def assign_planar_pad_uv(bm: bmesh.types.BMesh):
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            loop[uv_layer].uv = (0.5 + 0.5 * co.x, 0.5 + 0.5 * co.y)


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


def build_annular_pad_mesh(name: str, is_rect: bool):
    bm = bmesh.new()

    if is_rect:
        outer_specs = [
            ("rsq", 1.00, 0.18, 0.000),
            ("rsq", 0.93, 0.15, 0.012),
            ("cir", 0.58, 0.00, 0.012),
            ("cir", 0.525, 0.00, 0.0085),
            ("cir", DRILL_R, 0.00, 0.0025),
        ]
    else:
        outer_specs = [
            ("cir", 1.00, 0.00, 0.000),
            ("cir", 0.93, 0.00, 0.012),
            ("cir", 0.56, 0.00, 0.012),
            ("cir", 0.525, 0.00, 0.0085),
            ("cir", DRILL_R, 0.00, 0.0025),
        ]

    rings = []
    for kind, rad, cr, z in outer_specs:
        ring = []
        for k in range(SEGS):
            theta = (2.0 * math.pi * k) / SEGS
            if kind == "rsq":
                x, y = rounded_square_point(theta, rad, cr)
            else:
                x = rad * math.cos(theta)
                y = rad * math.sin(theta)
            ring.append(bm.verts.new((x, y, z)))
        rings.append(ring)

    # Smooth-shaded outer bevel, flat copper land, and rolled inner barrel shoulder
    for r_idx in range(len(rings) - 1):
        outer_r = rings[r_idx]
        inner_r = rings[r_idx + 1]
        for k in range(SEGS):
            k_next = (k + 1) % SEGS
            f = bm.faces.new((outer_r[k], outer_r[k_next], inner_r[k_next], inner_r[k]))
            f.material_index = 0
            f.smooth = True

    # Split-vertex flat inner drill opening cap (strictly uniform +Z normal!)
    cap_ring = []
    cap_z = 0.0025
    for k in range(SEGS):
        theta = (2.0 * math.pi * k) / SEGS
        x = DRILL_R * math.cos(theta)
        y = DRILL_R * math.sin(theta)
        cap_ring.append(bm.verts.new((x, y, cap_z)))
    center_v = bm.verts.new((0.0, 0.0, cap_z))

    cap_faces = []
    for k in range(SEGS):
        k_next = (k + 1) % SEGS
        f = bm.faces.new((center_v, cap_ring[k], cap_ring[k_next]))
        f.material_index = 0
        f.smooth = False
        cap_faces.append(f)

    bm.normal_update()
    for f in cap_faces:
        if f.normal.z < 0.999:
            raise AssertionError(f"{name}: drill cap face normal not +Z: {f.normal}")

    assign_planar_pad_uv(bm)
    finish_and_export(name, bm, [make_mat("ThroughHolePad")])


def build_tht_lead():
    bm = bmesh.new()
    segs = 16
    z_levels = [
        (0.00, 1.00, 1.00),
        (0.82, 1.00, 1.00),
        (1.00, 0.55, 0.28),
    ]
    rings = []
    for z, rx, ry in z_levels:
        ring = []
        for k in range(segs):
            theta = (2.0 * math.pi * k) / segs
            ring.append(bm.verts.new((rx * math.cos(theta), ry * math.sin(theta), z)))
        rings.append(ring)

    # Smooth cylindrical shaft + tapered diagonal-cutter bevel sides
    for r_idx in range(len(rings) - 1):
        r0 = rings[r_idx]
        r1 = rings[r_idx + 1]
        for k in range(segs):
            k_next = (k + 1) % segs
            f = bm.faces.new((r0[k], r0[k_next], r1[k_next], r1[k]))
            f.material_index = 0
            f.smooth = True

    # Split-vertex flat clipped chisel top cap
    top_cap_ring = []
    for k in range(segs):
        theta = (2.0 * math.pi * k) / segs
        top_cap_ring.append(bm.verts.new((0.55 * math.cos(theta), 0.28 * math.sin(theta), 1.00)))
    top_center = bm.verts.new((0.0, 0.0, 1.00))
    for k in range(segs):
        k_next = (k + 1) % segs
        f = bm.faces.new((top_center, top_cap_ring[k], top_cap_ring[k_next]))
        f.material_index = 0
        f.smooth = False

    # Base cap (keeps mesh watertight inside the PCB)
    bot_cap_ring = []
    for k in range(segs):
        theta = (2.0 * math.pi * k) / segs
        bot_cap_ring.append(bm.verts.new((math.cos(theta), math.sin(theta), 0.00)))
    bot_center = bm.verts.new((0.0, 0.0, 0.00))
    for k in range(segs):
        k_next = (k + 1) % segs
        f = bm.faces.new((bot_center, bot_cap_ring[k_next], bot_cap_ring[k]))
        f.material_index = 0
        f.smooth = False

    # Cylindrical UVs on sides, planar on caps
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if abs(f.normal.z) > 0.85:
            for loop in f.loops:
                co = loop.vert.co
                loop[uv_layer].uv = (0.5 + 0.4 * co.x, 0.5 + 0.4 * co.y)
        else:
            for loop in f.loops:
                co = loop.vert.co
                u = (math.atan2(co.y, co.x) + math.pi) / (2.0 * math.pi)
                loop[uv_layer].uv = (u, co.z)

    finish_and_export("SM_THT_Lead", bm, [make_mat("THTLead")])


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    clear_scene()
    build_annular_pad_mesh("SM_THT_Pad_Circle", is_rect=False)
    build_annular_pad_mesh("SM_THT_Pad_Rect", is_rect=True)
    build_tht_lead()
    print(f"All 3 THT pad/lead FBX meshes exported to {OUT_DIR}")


if __name__ == "__main__":
    main()
