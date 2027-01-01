"""Exercise the saved map's Play In Editor duplication path in an isolated editor.

Launch UnrealEditor-Cmd with the project, /Game/Maps/L_Workbench, -RenderOffscreen,
-unattended, -NoLiveCoding and -ExecCmds="py <absolute path to this script>".
Check for WORKBENCH_PIE_PASS in the log as well as a successful editor exit.
"""

import traceback

import unreal


def check_room(world):
    assert "UEDPIE_" in world.get_path_name(), world.get_path_name()
    bench = unreal.GameplayStatics.get_actor_of_class(world, unreal.WorkbenchBenchActor)
    parts = {c.get_name(): c for c in bench.get_components_by_class(unreal.StaticMeshComponent)}
    assert not any(name.startswith(("Drape", "Curtain")) for name in parts)
    mat = parts["ESDMatBase"].get_world_location()
    assert parts["PCScreen"].get_world_location().x > mat.x
    assert parts["HeatingRiser"].get_world_location().x > mat.x
    assert parts["HeatingRiser"].get_world_location().y > parts["PCScreen"].get_world_location().y
    assert abs(parts["Wardrobe"].get_world_location().y - parts["HallDoor"].get_world_location().y) < 35
    assert parts["PCScreen"].get_material(0).get_name() == "M_PCDisplay"
    for room in (unreal.WorkbenchWorkspace.TOKYO, unreal.WorkbenchWorkspace.LVIV):
        bench.set_workspace(room)
        tokyo = room == unreal.WorkbenchWorkspace.TOKYO
        for name in ("HazardRearLip", "LeftWallHazardDado", "NervConsoleScreen", "TokyoPanorama"):
            assert parts[name].is_visible() == tokyo, name
        for name in ("LvivPanorama", "PCDesktop", "PCScreen", "PCTower", "HeatingRiser", "DeskChairSeat", "PCChairSeatShell"):
            assert parts[name].is_visible() != tokyo, name
        assert parts["ESDMatBase"].is_visible()
    unreal.log(f"Verified both workspaces in {world.get_path_name()}")


def exercise_play():
    level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    assert editor.get_editor_world().get_name() == "L_Workbench"
    for _ in range(2):
        level.editor_request_begin_play()
        for _ in range(30):
            yield
        check_room(editor.get_game_world())
        level.editor_request_end_play()
        for _ in range(30):
            yield
        assert not level.is_in_play_in_editor()


def tick(_delta):
    try:
        next(steps)
        return
    except StopIteration:
        unreal.log("WORKBENCH_PIE_PASS")
    except Exception:
        unreal.log_error(traceback.format_exc())
    unreal.unregister_slate_post_tick_callback(handle)
    unreal.SystemLibrary.quit_editor()


if "-renderoffscreen" in unreal.SystemLibrary.get_command_line().lower():
    steps = exercise_play()
    handle = unreal.register_slate_post_tick_callback(tick)
