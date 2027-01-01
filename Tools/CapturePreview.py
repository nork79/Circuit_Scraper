"""
Offscreen screenshot capture script for CircuitScraper L_Workbench.
Captures the standing room, window and ceiling views plus bench and macro shots.
"""

import os
import unreal


LEVEL_PATH = "/Game/Maps/L_Workbench"
OUT_DIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Saved", "Screenshots")


def capture_view(world, actor_sys, name: str, cam_pos: unreal.Vector, target_pos: unreal.Vector, fov: float) -> str:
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
    out_path = os.path.join(OUT_DIR, filename)
    unreal.log(f"[CapturePreview] Exported {out_path} (exists={os.path.exists(out_path)})")
    return out_path


def capture_room(world, actor_sys):
    # Same eye height, starting pitch and horizontal FOV as the walk camera.
    for name, position, target, fov in [
        ("preview_room", (86, 222, 87), (86, 122, 48.61), 100),
        ("preview_window", (124, -28, 87), (124, -128, 87), 85),
        ("preview_ceiling", (86, 222, 87), (86, 220.25, 187), 85),
        ("preview_aisle", (140, 130, 78), (-20, 25, 18), 85),
        ("preview_pc", (110, 95, 62), (248, 8, 8), 74),
        ("preview_heater", (130, 115, 58), (272, 185, -24), 78),
        ("preview_back_door", (95, 25, 78), (45, 235, 28), 95),
    ]:
        capture_view(world, actor_sys, name, unreal.Vector(*position), unreal.Vector(*target), fov)


def main() -> None:
    level_sys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if not level_sys.load_level(LEVEL_PATH):
        raise RuntimeError(f"Failed to load {LEVEL_PATH}")

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()

    capture_room(world, actor_sys)

    # 1. Full L-shaped NES-001 Motherboard Hero View
    capture_view(
        world, actor_sys, "preview_hero",
        unreal.Vector(1.5, 29.5, 25.0),
        unreal.Vector(1.8, 2.2, 0.35),
        46.0,
    )

    # 2. Macro Close-up (CPU/PPU/RAM/4-band resistors/ceramic discs/crystal/RF-box)
    capture_view(
        world, actor_sys, "preview_nes_macro",
        unreal.Vector(5.5, 16.5, 11.8),
        unreal.Vector(5.8, 3.2, 0.38),
        44.0,
    )

    # 3. Bench + Multimeter Wide Shot (entire NES-001 + full NERV-DMM 87V + Red/Black probes)
    capture_view(
        world, actor_sys, "preview_bench_dmm",
        unreal.Vector(20.0, 52.0, 38.0),
        unreal.Vector(20.0, 4.0, 1.0),
        52.0,
    )

    # 4. Burn Damage VFX close-up on NES-001 (default C1 Easy burn damage + organic scorch halo + ember glow)
    boards = [a for a in actor_sys.get_all_level_actors() if a.get_class().get_name() == "MotherboardActor"]
    if boards:
        board = boards[0]
        board.get_editor_property("circuit_graph").set_default_board_problem()
        board.set_board_powered(True)
        res = board.get_active_fault_world_location()
        fault_loc = res[1] if isinstance(res, tuple) else res
        if isinstance(fault_loc, unreal.Vector):
            capture_view(
                world, actor_sys, "preview_nes_burn_closeup",
                fault_loc + unreal.Vector(-10.0, 14.0, 13.5),
                fault_loc + unreal.Vector(0.0, 0.0, 0.35),
                22.0,
            )

    # 5. Switch in-memory to ASUS ROG STRIX Z790-E GAMING WIFI and capture 3 views + burn close-up (no save!)
    if boards:
        boards[0].switch_motherboard(unreal.MotherboardProfile.ASUS_ROG_Z790)
        boards[0].get_editor_property("circuit_graph").set_default_board_problem()
        boards[0].set_board_powered(True)
        res = boards[0].get_active_fault_world_location()
        asus_fault = res[1] if isinstance(res, tuple) else res
        if isinstance(asus_fault, unreal.Vector):
            capture_view(
                world, actor_sys, "preview_asus_burn_closeup",
                asus_fault + unreal.Vector(-8.0, 14.0, 12.5),
                asus_fault + unreal.Vector(0.0, 0.0, 0.35),
                22.0,
            )
        boards[0].reset_board_to_working_condition()

    capture_view(
        world, actor_sys, "preview_asus_hero",
        unreal.Vector(1.5, 34.0, 29.0),
        unreal.Vector(2.0, 2.0, 0.45),
        46.0,
    )
    capture_view(
        world, actor_sys, "preview_asus_macro",
        unreal.Vector(8.5, 16.5, 13.5),
        unreal.Vector(6.5, 1.5, 0.45),
        46.0,
    )
    capture_view(
        world, actor_sys, "preview_asus_dmm",
        unreal.Vector(21.0, 54.0, 39.0),
        unreal.Vector(18.0, 3.0, 1.0),
        52.0,
    )

    # 6. Realistic Blender Tool Close-ups (re-load NES view so board stays clear of tools)
    capture_view(
        world, actor_sys, "preview_tools_left_cluster",
        unreal.Vector(-14.0, 32.0, 26.0),
        unreal.Vector(-33.0, 6.0, 2.5),
        46.0,
    )
    capture_view(
        world, actor_sys, "preview_tools_rework_macro",
        unreal.Vector(-10.5, 21.5, 17.5),
        unreal.Vector(-26.5, 5.5, 0.9),
        46.0,
    )
    capture_view(
        world, actor_sys, "preview_tools_dmm_macro",
        unreal.Vector(29.0, 27.5, 19.5),
        unreal.Vector(39.0, 6.0, 5.5),
        46.0,
    )

    unreal.log("[CapturePreview] Done.")


if __name__ == "__main__":
    main()
