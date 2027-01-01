"""
Offscreen screenshot verification script for Phase 1.1:
  - Visible plated barrel & drill opening on through-hole pads and vias
  - Separate component lead inside cleared hole vs empty hole after removal
  - Both NES-CPU-07 and ASUS ROG Z790 boards, both top and flipped bottom faces
  - Bench-distance views & capture timing log

Launch UnrealEditor-Cmd with:
  /Game/Maps/L_Workbench -RenderOffscreen -ExecCmds="py <this script>"
  -nop4 -unattended -nosplash -nosound -noautosave -NoLiveCoding -stdout -FullStdOutLogOutput
"""

import os
import time
import traceback
import unreal

LEVEL_PATH = "/Game/Maps/L_Workbench"
OUT_DIR = os.path.join(
    unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()),
    "Saved", "Screenshots", "Phase1_1",
)


def capture_view(world, actor_sys, name: str, cam_pos: unreal.Vector, target_pos: unreal.Vector, fov: float) -> float:
    t0 = time.perf_counter()
    rot = unreal.MathLibrary.find_look_at_rotation(cam_pos, target_pos)
    cap_actor = actor_sys.spawn_actor_from_class(unreal.SceneCapture2D, cam_pos, rot)
    cap_comp = cap_actor.capture_component2d

    rt = unreal.RenderingLibrary.create_render_target2d(
        world, 1280, 720, unreal.TextureRenderTargetFormat.RTF_RGBA8
    )
    cap_comp.texture_target = rt
    cap_comp.fov_angle = fov
    cap_comp.capture_source = unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR
    cap_comp.capture_every_frame = False
    cap_comp.capture_on_movement = False
    cap_comp.always_persist_rendering_state = True

    cap_comp.capture_scene()
    cap_comp.capture_scene()

    os.makedirs(OUT_DIR, exist_ok=True)
    filename = f"{name}.png"
    unreal.RenderingLibrary.export_render_target(world, rt, OUT_DIR, filename)

    actor_sys.destroy_actor(cap_actor)
    dt_ms = (time.perf_counter() - t0) * 1000.0
    unreal.log(f"[CapturePhase1_1] Exported {name}.png ({dt_ms:.1f} ms)")
    return dt_ms


def hide_frozen_droplets(board):
    for comp in board.get_components_by_class(unreal.StaticMeshComponent):
        if comp.get_name().startswith("SolderDroplet_"):
            comp.set_visibility(False)


def heat_and_clear(board, world_pos: unreal.Vector, tip_temp: float = 360.0, frames: int = 120):
    dt = 1.0 / 60.0
    for _ in range(frames):
        board.apply_soldering_iron_heat(world_pos, tip_temp, dt)
    res = board.trigger_desolder_pump(world_pos)
    hide_frozen_droplets(board)
    unreal.log(f"[CapturePhase1_1] trigger_desolder_pump -> {res}")


def get_pad_pos(board, ref_pin: str) -> unreal.Vector:
    res = board.get_pad_world_location(ref_pin)
    return res[1] if isinstance(res, tuple) else res


def main() -> None:
    try:
        level_sys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
        actor_sys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        if not level_sys.load_level(LEVEL_PATH):
            raise RuntimeError(f"Failed to load {LEVEL_PATH}")
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()

        boards = [a for a in actor_sys.get_all_level_actors() if a.get_class().get_name() == "MotherboardActor"]
        if not boards:
            raise RuntimeError("No MotherboardActor in L_Workbench")
        board = boards[0]

        # Force full shader & asset compilation before capturing NES views.
        board.switch_motherboard(unreal.MotherboardProfile.NES_CPU_07)
        board.reset_all_desolder_states()

        # 1. Bench distance view (NES)
        capture_view(
            world, actor_sys, "nes_bench_distance",
            unreal.Vector(2.0, 42.0, 32.0),
            unreal.Vector(2.0, 2.5, 0.35),
            46.0,
        )

        c14_p1 = get_pad_pos(board, "C14.1")
        c14_p2 = get_pad_pos(board, "C14.2")
        c14_mid = (c14_p1 + c14_p2) * 0.5

        # 2. NES C14 top: C14.1 cleared (with lead) vs C14.2 intact
        heat_and_clear(board, c14_p1, 355.0, 140)
        capture_view(
            world, actor_sys, "nes_c14_top_cleared_vs_intact",
            c14_mid + unreal.Vector(-0.35, 1.35, 1.85),
            c14_mid + unreal.Vector(0.0, 0.0, 0.02),
            38.0,
        )
        capture_view(
            world, actor_sys, "nes_c14_top_p1_closeup",
            c14_p1 + unreal.Vector(0.18, 0.52, 0.95),
            c14_p1 + unreal.Vector(0.0, 0.0, 0.01),
            36.0,
        )

        # 3. NES C14 bottom (flipped): C14.1 cleared (with protruding lead) vs C14.2 intact
        board.set_board_flipped(True, True)
        c14_p1_b = get_pad_pos(board, "C14.1")
        c14_p2_b = get_pad_pos(board, "C14.2")
        c14_mid_b = (c14_p1_b + c14_p2_b) * 0.5
        capture_view(
            world, actor_sys, "nes_c14_bottom_cleared_vs_intact",
            c14_mid_b + unreal.Vector(-0.30, 1.25, 1.75),
            c14_mid_b + unreal.Vector(0.0, 0.0, -0.02),
            38.0,
        )
        capture_view(
            world, actor_sys, "nes_c14_bottom_p1_closeup",
            c14_p1_b + unreal.Vector(0.18, 0.45, 0.92),
            c14_p1_b + unreal.Vector(0.0, 0.0, -0.02),
            36.0,
        )

        # 4. Clear C14.2 and extract C14 -> empty holes on top & bottom
        board.set_board_flipped(False, True)
        heat_and_clear(board, c14_p2, 355.0, 140)
        board.try_extract_component("C14", False)
        capture_view(
            world, actor_sys, "nes_c14_top_empty_holes",
            c14_mid + unreal.Vector(-0.35, 1.35, 1.85),
            c14_mid + unreal.Vector(0.0, 0.0, 0.02),
            38.0,
        )
        board.set_board_flipped(True, True)
        c14_mid_b = (get_pad_pos(board, "C14.1") + get_pad_pos(board, "C14.2")) * 0.5
        capture_view(
            world, actor_sys, "nes_c14_bottom_empty_holes",
            c14_mid_b + unreal.Vector(-0.30, 1.25, 1.75),
            c14_mid_b + unreal.Vector(0.0, 0.0, -0.02),
            38.0,
        )

        # 5. Reinstall C14, clear both, refill (live molten shot!), then flip
        board.set_board_flipped(False, True)
        board.reinstall_removed_component("C14")
        heat_and_clear(board, c14_p1, 355.0, 140)
        heat_and_clear(board, c14_p2, 355.0, 140)
        dt = 1.0 / 60.0
        for p in (c14_p1, c14_p2):
            for _ in range(130):
                board.apply_solder_wire_feed(p, 355.0, dt)
        board.set_board_flipped(True, True)
        c14_mid_b = (get_pad_pos(board, "C14.1") + get_pad_pos(board, "C14.2")) * 0.5
        capture_view(
            world, actor_sys, "nes_c14_bottom_refilled_molten",
            c14_mid_b + unreal.Vector(-0.30, 1.25, 1.75),
            c14_mid_b + unreal.Vector(0.0, 0.0, -0.02),
            38.0,
        )

        # 6. NES VIA1 intact vs cleared (top face)
        board.set_board_flipped(False, True)
        board.reset_all_desolder_states()
        via1_local = unreal.Vector(3.6749, -6.4375, board.get_visible_surface_world_z() - board.get_actor_location().z)
        via1_world = unreal.MathLibrary.transform_location(board.get_actor_transform(), via1_local)
        capture_view(
            world, actor_sys, "nes_via1_intact",
            via1_world + unreal.Vector(0.18, 0.45, 0.85),
            via1_world,
            34.0,
        )
        heat_and_clear(board, via1_world, 360.0, 140)
        capture_view(
            world, actor_sys, "nes_via1_cleared",
            via1_world + unreal.Vector(0.18, 0.45, 0.85),
            via1_world,
            34.0,
        )

        # 7. Switch to ASUS ROG Z790: bench distance + bottom PC14 cleared (with lead) vs empty
        board.switch_motherboard(unreal.MotherboardProfile.ASUS_ROG_Z790)
        capture_view(
            world, actor_sys, "asus_bench_distance",
            unreal.Vector(2.0, 48.0, 36.0),
            unreal.Vector(2.0, 2.5, 0.37),
            48.0,
        )
        pc14_p1 = get_pad_pos(board, "PC14.1")
        pc14_p2 = get_pad_pos(board, "PC14.2")
        heat_and_clear(board, pc14_p1, 375.0, 180)
        board.set_board_flipped(True, True)
        pc14_mid_b = (get_pad_pos(board, "PC14.1") + get_pad_pos(board, "PC14.2")) * 0.5
        capture_view(
            world, actor_sys, "asus_pc14_bottom_cleared_vs_intact",
            pc14_mid_b + unreal.Vector(-0.25, 1.15, 1.55),
            pc14_mid_b,
            38.0,
        )
        board.set_board_flipped(False, True)
        heat_and_clear(board, pc14_p2, 375.0, 180)
        board.try_extract_component("PC14", False)
        board.set_board_flipped(True, True)
        pc14_mid_b = (get_pad_pos(board, "PC14.1") + get_pad_pos(board, "PC14.2")) * 0.5
        capture_view(
            world, actor_sys, "asus_pc14_bottom_empty_holes",
            pc14_mid_b + unreal.Vector(-0.25, 1.15, 1.55),
            pc14_mid_b,
            38.0,
        )

        # Also check refilled solid state on bottom of NES (mirrors cooled refilled joint)
        unreal.log("[CapturePhase1_1] Done. PHASE1_1_CAPTURE_OK")
    except Exception:
        unreal.log_error(traceback.format_exc())
    finally:
        unreal.SystemLibrary.quit_editor()


if __name__ == "__main__":
    main()
