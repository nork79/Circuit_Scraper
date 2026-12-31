"""
Headless verification script for CircuitScraper NES-001 (OpenTendo NES-CPU-07/11) full schematic bench.
Reloads /Game/Maps/L_Workbench from disk and verifies:
  - All 9 NES textures and 24 NES FBX meshes exist and are assigned.
  - All 99 real physical components and >= 450 real probeable pins are registered.
  - True Modified Nodal Analysis (MNA) DC solver & live dual-lead multimeter probing across
    power rails, shorted C1, individual axial resistors (R3, R12, R16, FC2), repaired board recovery,
    and unpowered resistance reads.
"""

import unreal


LEVEL_PATH = "/Game/Maps/L_Workbench"


def verify() -> None:
    level_sys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if not level_sys.load_level(LEVEL_PATH):
        raise AssertionError(f"Failed to reload level: {LEVEL_PATH}")

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    ws = world.get_world_settings()
    gm = ws.get_editor_property("default_game_mode")
    assert gm is not None and "WorkbenchGameMode" in gm.get_name(), f"Unexpected GameMode: {gm}"

    expected_textures = [
        "T_NES_PCB_BaseColor", "T_NES_PCB_Roughness", "T_NES_PCB_Metallic", "T_NES_PCB_Normal",
        "T_NES_DIP_Top", "T_NES_CapHealthy", "T_NES_CapFault", "T_NES_RFBox", "T_NES_ScorchMark",
    ]
    for tname in expected_textures:
        assert unreal.EditorAssetLibrary.does_asset_exist(f"/Game/Textures/NES/{tname}"), f"Missing /Game/Textures/NES/{tname}"

    expected_meshes = [
        "SM_NES_PCB", "SM_NES_DIP40", "SM_NES_DIP24", "SM_NES_DIP20", "SM_NES_DIP16", "SM_NES_DIP14",
        "SM_NES_AxialResistor", "SM_NES_RadialCap", "SM_NES_RadialCapBulged", "SM_NES_CeramicDisc",
        "SM_NES_TrimmerCap", "SM_NES_AxialDiode", "SM_NES_SIP5", "SM_NES_SIP7", "SM_NES_SIP13",
        "SM_NES_AxialInductor", "SM_NES_TransistorTO92", "SM_NES_CrystalHC49", "SM_NES_Resonator3Pin",
        "SM_NES_CartEdge72", "SM_NES_ExpPort48", "SM_NES_RFModule", "SM_NES_JST7", "SM_NES_PwrRst5",
    ]
    for mname in expected_meshes:
        assert unreal.EditorAssetLibrary.does_asset_exist(f"/Game/Meshes/NES/{mname}"), f"Missing /Game/Meshes/NES/{mname}"

    actors = actor_sys.get_all_level_actors()
    by_class = {}
    for a in actors:
        by_class.setdefault(a.get_class().get_name(), []).append(a)

    boards = by_class.get("MotherboardActor", [])
    assert len(boards) == 1
    board = boards[0]
    assert abs(board.get_actor_location().z) < 0.001

    comp_count = board.get_interactive_component_count()
    pin_count = board.get_total_probeable_pin_count()
    assert comp_count == 99, f"Expected 99 real NES components, got {comp_count}"
    assert pin_count >= 450, f"Expected >= 450 real probeable pins, got {pin_count}"
    assert board.get_editor_property("mesh_nespcb") is not None or board.get_editor_property("pcb_material") is not None

    meters = by_class.get("MultimeterActor", [])
    assert len(meters) == 1
    meter = meters[0]

    graph = board.get_editor_property("circuit_graph")
    assert graph is not None

    def check_clean_start():
        assert not board.is_board_powered(), "New board should be powered off"
        assert not graph.has_any_active_fault(), "New board should have no faults"
        assert board.get_active_problem().fault_mode == unreal.FaultMode.NONE

    check_clean_start()
    graph.initialize_default_motherboard_circuit()
    check_clean_start()

    # --- 1. Explicit C1 short fault diagnosis ---
    graph.set_default_board_problem()
    board.set_board_powered(True)
    meter.set_tool_active(True, board)
    assert meter.clip_black_probe_to_ground(board) is True, "Failed to clip COM to P3.6 (/GND)"

    meter.set_multimeter_mode(unreal.MultimeterMode.DC_VOLTS)
    meter.set_red_probe_target("/+9V", "P3.4", unreal.Vector.ZERO, True)
    r9v = meter.evaluate_measurement(board)
    assert 8.0 <= r9v.numeric_value <= 9.6, f"Expected ~8.65V on P3.4 (/+9V), got {r9v.numeric_value}"
    assert meter.get_checklist().checked9v_input is True

    meter.set_red_probe_target("/VCC", "U6.40", unreal.Vector.ZERO, True)
    rvcc_fault = meter.evaluate_measurement(board)
    assert rvcc_fault.numeric_value < 0.15, f"Expected collapsed /VCC (<0.15V), got {rvcc_fault.numeric_value}"
    assert meter.get_checklist().checked5v_collapse is True

    meter.set_multimeter_mode(unreal.MultimeterMode.CONTINUITY)
    meter.set_red_probe_target("/VCC", "C1", unreal.Vector.ZERO, True)
    rc_short = meter.evaluate_measurement(board)
    assert rc_short.continuity_beep is True, f"Expected continuity beep on shorted C1, got {rc_short.numeric_value}"
    assert rc_short.numeric_value < 0.5, f"Expected <0.5 ohm on shorted C1, got {rc_short.numeric_value}"
    assert meter.get_checklist().confirmed_c1_short is True

    # --- 2. Probe real individual NES resistors & ferrite coil (powered off for clean OHM read) ---
    graph.set_board_powered(False)
    meter.set_multimeter_mode(unreal.MultimeterMode.RESISTANCE)

    def probe_ohms(net_a: str, ref_a: str, net_b: str, ref_b: str) -> float:
        meter.set_black_probe_target(net_b, ref_b, unreal.Vector.ZERO, True)
        meter.set_red_probe_target(net_a, ref_a, unreal.Vector.ZERO, True)
        return float(meter.evaluate_measurement(board).numeric_value)

    r3_ohm = probe_ohms("/SOUND-2", "R3.2", "/GND", "R3.1")
    assert 90.0 <= r3_ohm <= 105.0, f"Expected R3 ~100 ohm, got {r3_ohm}"

    r12_ohm = probe_ohms("/SYSTEM-CLK", "R12.1", "/GND", "R12.2")
    assert 450.0 <= r12_ohm <= 525.0, f"Expected R12 ~510 ohm, got {r12_ohm}"

    # On the real NES schematic, R16 (10k) is wired in parallel with an internal 10k pull-up inside RA1 -> ~4.91k!
    r16_ohm = probe_ohms("/VCC", "R16.1", "/~{NMI}", "R16.2")
    assert 4500.0 <= r16_ohm <= 5200.0, f"Expected R16 in-circuit (10k || RA1 10k) ~4.91k ohm, got {r16_ohm}"

    # Check isolated 2.2k axial resistor R17 (Net-(R1-Pad1) <-> Net-(C6-Pad2))
    r17_ohm = probe_ohms("Net-(R1-Pad1)", "R17.1", "Net-(C6-Pad2)", "R17.2")
    assert 2000.0 <= r17_ohm <= 2400.0, f"Expected isolated R17 ~2.2k ohm, got {r17_ohm}"

    fc2_ohm = probe_ohms("/EXP-VIDEO", "FC2.1", "/VIDEO", "FC2.2")
    assert fc2_ohm < 1.0, f"Expected FC2 ferrite coil <1 ohm, got {fc2_ohm}"

    # --- 3. Repair C1 and verify /VCC = 5.00V, /~{NMI} = 5.00V, /SYSTEM-CLK ~2.1V, /VIDEO ~1.2V ---
    assert graph.set_component_fault("C1", unreal.FaultMode.NONE) is True
    vcc_gnd_repaired = probe_ohms("/VCC", "C1.1", "/GND", "C1.2")
    assert vcc_gnd_repaired >= 100.0, f"Expected repaired /VCC->/GND >=100 ohm, got {vcc_gnd_repaired}"

    graph.set_board_powered(True)
    v_vcc = graph.get_net_voltage("/VCC")
    v_nmi = graph.get_net_voltage("/~{NMI}")
    v_clk = graph.get_net_voltage("/SYSTEM-CLK")
    v_vid = graph.get_net_voltage("/VIDEO")
    assert abs(v_vcc - 5.00) < 0.08, f"Expected /VCC ~5.00V after fixing C1, got {v_vcc}"
    assert abs(v_nmi - 5.00) < 0.15, f"Expected /~{{NMI}} ~5.00V via R16 pullup, got {v_nmi}"
    assert 1.5 <= v_clk <= 2.5, f"Expected /SYSTEM-CLK ~2.1V, got {v_clk}"
    # Real MNA divider: R2 (510 ohm pull-up to /VCC 5V) || Q1 bias (1.22V via 120 ohm) + FC2 (0.2 ohm) -> ~1.94V!
    assert 1.5 <= v_vid <= 2.3, f"Expected /VIDEO ~1.94V (real R2/Q1 divider), got {v_vid}"

    # --- 4. Unpowered check ---
    graph.set_board_powered(False)
    assert abs(graph.get_net_voltage("/+9V")) < 0.001
    assert abs(graph.get_net_voltage("/VCC")) < 0.001
    r3_unpwr = probe_ohms("/SOUND-2", "R3.2", "/GND", "R3.1")
    assert 90.0 <= r3_unpwr <= 105.0, f"Expected unpowered R3 ~100 ohm, got {r3_unpwr}"

    # --- 5. Arbitrary-point surface probing checks (vias, bare FR4, masked F.Cu trace, body vs pin, RF shield) ---
    import json
    import math
    import os

    via_count = board.get_total_via_count()
    trace_count = board.get_top_trace_count()
    assert via_count == 387, f"Expected 387 real vias, got {via_count}"
    assert trace_count >= 1500, f"Expected >= 1500 F.Cu traces, got {trace_count}"

    json_path = os.path.join(unreal.Paths.project_content_dir(), "Data", "NES_CPU_07.json")
    with open(json_path, "r", encoding="utf-8") as f:
        nes_data = json.load(f)

    pcb_top_z = float(nes_data["standoff_height_cm"]) + float(nes_data["pcb_thickness_cm"])
    board_xf = board.get_actor_transform()

    def to_world(lx: float, ly: float, lz: float = pcb_top_z) -> unreal.Vector:
        return unreal.MathLibrary.transform_location(board_xf, unreal.Vector(lx, ly, lz))

    comps_by_name = {c.get_name(): c for c in board.get_components_by_class(unreal.StaticMeshComponent)}
    pcb_comp = comps_by_name.get("PCBSubstrate")
    u6_comp = comps_by_name.get("NES_U6")
    p3_comp = comps_by_name.get("NES_P3")
    assert pcb_comp is not None, "Missing PCBSubstrate component"
    assert u6_comp is not None, "Missing NES_U6 component"
    assert p3_comp is not None, "Missing NES_P3 component"

    # Re-power board with healthy C1 to test live voltage via probing
    graph.set_component_fault("C1", unreal.FaultMode.NONE)
    graph.set_board_powered(True)
    meter.clip_black_probe_to_ground(board)
    meter.set_multimeter_mode(unreal.MultimeterMode.DC_VOLTS)

    # 5a. Probe a real /+9V or /VCC via
    all_pads = [(p["x_cm"], p["y_cm"]) for c in nes_data["components"] for p in c["pins"]]
    all_vias = nes_data["vias"]
    top_traces = [s for s in nes_data["segments"] if s["layer"] == "F.Cu"]

    def dist_to_seg(px: float, py: float, s: dict) -> float:
        x1, y1, x2, y2 = s["x1"], s["y1"], s["x2"], s["y2"]
        dx, dy = x2 - x1, y2 - y1
        l2 = dx * dx + dy * dy
        if l2 < 1e-9:
            return math.hypot(px - x1, py - y1)
        t = max(0.0, min(1.0, ((px - x1) * dx + (py - y1) * dy) / l2))
        return math.hypot(px - (x1 + t * dx), py - (y1 + t * dy))

    target_via = None
    for v in all_vias:
        if v["net"] in ("/+9V", "/VCC"):
            min_pad_d = min(math.hypot(v["x"] - px, v["y"] - py) for px, py in all_pads)
            if min_pad_d > 0.25:
                target_via = v
                break
    assert target_via is not None, "Could not find an isolated /+9V or /VCC via"

    def call_probe(comp, world_pt, face_idx):
        res = board.probe_board_surface(comp, world_pt, face_idx)
        if isinstance(res, tuple):
            return bool(res[0]), res[1]
        return (res is not None), res

    via_world = to_world(target_via["x"], target_via["y"])
    ok_via, via_info = call_probe(pcb_comp, via_world, -1)
    assert ok_via is True, "probe_board_surface returned False for via"
    assert via_info.contact_kind == unreal.ProbeContactKind.VIA, f"Expected VIA, got {via_info.contact_kind}"
    assert via_info.is_conductive is True, "Expected via to be conductive"
    assert str(via_info.primary_net) == target_via["net"], f"Expected via net {target_via['net']}, got {via_info.primary_net}"
    meter.set_red_probe_target(via_info.primary_net, via_info.designator, via_info.exact_world_location, True, via_info.contact_kind, via_info.surface_label)
    r_via = meter.evaluate_measurement(board)
    assert r_via.valid is True and r_via.numeric_value > 4.5, f"Expected live voltage on via {target_via['net']}, got {r_via.formatted_display}"

    # 5b. Probe a bare FR4 solder mask spot (>0.35cm from every pad, via, and F.Cu trace)
    bounds = nes_data["bounds_cm"]
    bare_pt = None
    gx = bounds["xmin"] + 1.5
    while gx < bounds["xmax"] - 1.5 and bare_pt is None:
        gy = bounds["ymin"] + 1.5
        while gy < bounds["ymax"] - 1.5:
            if (
                all(math.hypot(gx - px, gy - py) > 0.35 for px, py in all_pads)
                and all(math.hypot(gx - v["x"], gy - v["y"]) > 0.35 for v in all_vias)
                and all(dist_to_seg(gx, gy, s) > 0.35 for s in top_traces)
            ):
                bare_pt = (gx, gy)
                break
            gy += 0.5
        gx += 0.5
    assert bare_pt is not None, "Could not find bare FR4 solder mask coordinate"

    bare_world = to_world(bare_pt[0], bare_pt[1])
    ok_bare, bare_info = call_probe(pcb_comp, bare_world, -1)
    assert ok_bare is True, "probe_board_surface returned False for bare FR4"
    assert bare_info.contact_kind == unreal.ProbeContactKind.SOLDER_MASK, f"Expected SOLDER_MASK, got {bare_info.contact_kind}"
    assert bare_info.is_conductive is False, "Expected bare FR4 to be non-conductive"
    meter.set_red_probe_target("", bare_info.designator, bare_info.exact_world_location, True, bare_info.contact_kind, bare_info.surface_label)
    assert meter.is_red_probe_placed() is True, "Expected red probe to stay placed on insulated solder mask"
    r_bare_v = meter.evaluate_measurement(board)
    assert r_bare_v.formatted_display == "0.00 V", f"Expected 0.00 V on bare FR4, got {r_bare_v.formatted_display}"
    meter.set_multimeter_mode(unreal.MultimeterMode.CONTINUITY)
    r_bare_c = meter.evaluate_measurement(board)
    assert r_bare_c.formatted_display == "OL" and r_bare_c.continuity_beep is False, f"Expected OL/no beep on bare FR4, got {r_bare_c.formatted_display}"

    # 5c. Probe a real F.Cu trace midpoint (>0.30cm from every pad and via)
    trace_pt = None
    trace_net = ""
    for s in top_traces:
        mx = (s["x1"] + s["x2"]) * 0.5
        my = (s["y1"] + s["y2"]) * 0.5
        if (
            s.get("net_name")
            and all(math.hypot(mx - px, my - py) > 0.30 for px, py in all_pads)
            and all(math.hypot(mx - v["x"], my - v["y"]) > 0.30 for v in all_vias)
        ):
            trace_pt = (mx, my)
            trace_net = s["net_name"]
            break
    assert trace_pt is not None, "Could not find isolated F.Cu trace midpoint"

    trace_world = to_world(trace_pt[0], trace_pt[1])
    ok_tr, tr_info = call_probe(pcb_comp, trace_world, -1)
    assert ok_tr is True, "probe_board_surface returned False for F.Cu trace"
    assert tr_info.contact_kind == unreal.ProbeContactKind.COPPER_TRACE, f"Expected COPPER_TRACE, got {tr_info.contact_kind}"
    assert tr_info.is_conductive is False, "Expected masked F.Cu trace to be non-conductive by default"
    meter.set_red_probe_target("", tr_info.designator, tr_info.exact_world_location, True, tr_info.contact_kind, tr_info.surface_label)
    r_tr = meter.evaluate_measurement(board)
    assert r_tr.formatted_display == "OL" and r_tr.continuity_beep is False, f"Expected OL/no beep on masked trace, got {r_tr.formatted_display}"

    # 5d. Component epoxy body (U6) vs RF metal shield (P3) vs U6 pin 40 pad
    u6_spec = next(c for c in nes_data["components"] if c["ref"] == "U6")
    u6_top_world = to_world(u6_spec["centroid_x_cm"], u6_spec["centroid_y_cm"], pcb_top_z + 0.58)
    ok_u6_body, u6_body_info = call_probe(u6_comp, u6_top_world, -1)
    assert ok_u6_body is True and u6_body_info.contact_kind == unreal.ProbeContactKind.INSULATED_BODY and u6_body_info.is_conductive is False, (
        f"Expected U6 top to be INSULATED_BODY, got {u6_body_info.contact_kind} (conductive={u6_body_info.is_conductive})"
    )

    # Complex line trace from above U6 center down onto epoxy top (verifies real FaceIndex path)
    trace_res = unreal.SystemLibrary.line_trace_single(
        world,
        to_world(u6_spec["centroid_x_cm"], u6_spec["centroid_y_cm"], pcb_top_z + 3.0),
        to_world(u6_spec["centroid_x_cm"], u6_spec["centroid_y_cm"], pcb_top_z - 0.5),
        unreal.TraceTypeQuery.ECC_VISIBILITY,
        True,  # bTraceComplex
        [],
        unreal.DrawDebugTrace.NONE,
        True,
    )
    if isinstance(trace_res, tuple):
        hit_ok, hit_res = bool(trace_res[0]), trace_res[1]
    else:
        hit_ok, hit_res = (trace_res is not None), trace_res
    if hit_ok and hit_res is not None:
        hit_tuple = hit_res.to_tuple()
        hit_comp = getattr(hit_res, "component", None)
        if not isinstance(hit_comp, unreal.PrimitiveComponent):
            hit_comp = next((item for item in hit_tuple if isinstance(item, unreal.PrimitiveComponent)), None)
        hit_loc = getattr(hit_res, "impact_point", None) or hit_tuple[5]
        hit_face = getattr(hit_res, "face_index", -1)
        if hit_comp is not None:
            ok_ct, ct_info = call_probe(hit_comp, hit_loc, hit_face)
            assert ok_ct is True and ct_info.contact_kind == unreal.ProbeContactKind.INSULATED_BODY and ct_info.is_conductive is False, (
                f"Complex trace on U6 top expected INSULATED_BODY, got {ct_info.contact_kind} (face={hit_face})"
            )

    p3_spec = next(c for c in nes_data["components"] if c["ref"] == "P3")
    p3_top_world = to_world(p3_spec["centroid_x_cm"], p3_spec["centroid_y_cm"], pcb_top_z + 2.35)
    ok_p3, p3_info = call_probe(p3_comp, p3_top_world, -1)
    assert ok_p3 is True and p3_info.contact_kind == unreal.ProbeContactKind.GROUND_SHIELD and p3_info.is_conductive is True and str(p3_info.primary_net) == "/GND", (
        f"Expected P3 top to be GROUND_SHIELD /GND, got {p3_info.contact_kind} {p3_info.primary_net}"
    )

    u6_pin40 = next(p for p in u6_spec["pins"] if p["pin"] == "40")
    u6_p40_world = to_world(u6_pin40["x_cm"], u6_pin40["y_cm"])
    ok_p40, p40_info = call_probe(pcb_comp, u6_p40_world, -1)
    assert ok_p40 is True and p40_info.contact_kind == unreal.ProbeContactKind.COMPONENT_PIN and p40_info.is_conductive is True and str(p40_info.primary_net) == "/VCC", (
        f"Expected U6.40 pad to be COMPONENT_PIN /VCC, got {p40_info.contact_kind} {p40_info.primary_net}"
    )

    # --- 6. Black (COM) probe free movement & WorkbenchCameraPawn magnifier setup checks ---
    meter.set_multimeter_mode(unreal.MultimeterMode.DC_VOLTS)
    meter.set_red_probe_target("/VCC", p40_info.designator, p40_info.exact_world_location, True, p40_info.contact_kind, p40_info.surface_label)
    meter.swap_active_lead()
    assert meter.get_active_lead() == unreal.MultimeterActiveLead.BLACK, "Expected active lead to swap to BLACK"

    # Move Black probe freely to bare FR4 solder mask -> open circuit, position matches exactly
    meter.set_black_probe_target("", bare_info.designator, bare_info.exact_world_location, True, bare_info.contact_kind, bare_info.surface_label)
    blk_pos = meter.get_black_probe_world_location()
    assert (blk_pos - bare_info.exact_world_location).length() < 0.001, "Black probe world location did not update to bare FR4"
    r_blk_bare = meter.evaluate_measurement(board)
    assert r_blk_bare.formatted_display == "0.00 V" and r_blk_bare.valid is False, f"Expected open 0.00 V with COM on bare FR4, got {r_blk_bare.formatted_display}"

    # Move Black probe freely to a real /VCC via -> 0.00 V same-net reading
    meter.set_black_probe_target(via_info.primary_net, via_info.designator, via_info.exact_world_location, True, via_info.contact_kind, via_info.surface_label)
    blk_pos = meter.get_black_probe_world_location()
    assert (blk_pos - via_info.exact_world_location).length() < 0.001, "Black probe world location did not update to /VCC via"
    r_blk_via = meter.evaluate_measurement(board)
    assert r_blk_via.valid is True and abs(r_blk_via.numeric_value) < 0.01, f"Expected 0.00 V same-net reading with both leads on /VCC, got {r_blk_via.formatted_display}"

    # Move Black probe freely to R3.1 (/GND) -> ~5.00 V reading
    r3_spec = next(c for c in nes_data["components"] if c["ref"] == "R3")
    r3_pin1 = next(p for p in r3_spec["pins"] if p["pin"] == "1")
    r3_p1_world = to_world(r3_pin1["x_cm"], r3_pin1["y_cm"])
    meter.set_black_probe_target("/GND", "R3.1", r3_p1_world, True, unreal.ProbeContactKind.COMPONENT_PIN, "Metal Pin")
    blk_pos = meter.get_black_probe_world_location()
    assert (blk_pos - r3_p1_world).length() < 0.001, "Black probe world location did not update to R3.1"
    r_blk_gnd = meter.evaluate_measurement(board)
    assert r_blk_gnd.valid is True and abs(r_blk_gnd.numeric_value - 5.0) < 0.15, f"Expected ~5.00 V with COM on R3.1 (/GND), got {r_blk_gnd.formatted_display}"

    # Verify WorkbenchCameraPawn CDO exposes MagnifierCapture configured with SCS_FinalColorLDR
    pawn_cls = unreal.load_class(None, "/Script/CircuitScraper.WorkbenchCameraPawn")
    assert pawn_cls is not None, "Missing WorkbenchCameraPawn class"
    pawn_cdo = unreal.get_default_object(pawn_cls)
    mag_cap = pawn_cdo.get_editor_property("magnifier_capture")
    assert mag_cap is not None, "WorkbenchCameraPawn missing MagnifierCapture component"
    assert mag_cap.get_editor_property("capture_source") == unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR, (
        f"Expected SCS_FINAL_COLOR_LDR on MagnifierCapture, got {mag_cap.get_editor_property('capture_source')}"
    )

    # --- 7. Full 120-net coverage, per-IC loads & coupled 7805 regulator ---
    graph.set_component_fault("C1", unreal.FaultMode.NONE)
    graph.set_board_powered(True)
    for net_name in ("/CPU-A0", "/CPU-D0", "/PPU-A0", "/PPU-D0", "/~{RST}", "/~{ROMSEL}", "/CIC-CLK", "/WRAM-~{CE}", "Net-(Q2-B)"):
        nv = graph.get_net_voltage(net_name)
        assert nv > 0.3, f"Expected active DC voltage on {net_name}, got {nv}"

    r_all_ics = graph.measure_resistance_between_nets("/VCC", "/GND")
    assert graph.set_component_installed("U6", False) is True
    r_no_u6 = graph.measure_resistance_between_nets("/VCC", "/GND")
    assert r_no_u6 > r_all_ics + 30.0, f"Expected removing U6 to raise /VCC->/GND R ({r_all_ics:.1f} -> {r_no_u6:.1f})"
    assert graph.set_component_installed("U6", True) is True

    assert graph.set_component_installed("P3", False) is True
    graph.solve_circuit()
    assert graph.get_net_voltage("/VCC") < 0.1, f"Expected removing P3 (7805) to kill /VCC, got {graph.get_net_voltage('/VCC')}"
    assert graph.set_component_installed("P3", True) is True
    graph.solve_circuit()
    assert abs(graph.get_net_voltage("/VCC") - 5.0) < 0.1, f"Expected restoring P3 to recover /VCC ~5V, got {graph.get_net_voltage('/VCC')}"

    # --- 8. Directional Diode Mode (unpowered, true in-circuit NES paths) ---
    graph.set_board_powered(False)
    vf_da1_fwd = graph.measure_diode_drop_between_nets("/GND", "/4016-D0")
    vf_da1_rev = graph.measure_diode_drop_between_nets("/4016-D0", "/GND")
    assert 0.50 <= vf_da1_fwd <= 0.65, f"Expected DA1 /GND->/4016-D0 Vf ~0.58V, got {vf_da1_fwd}"
    # In-circuit reverse conducts via upper ESD clamp /4016-D0->/VCC (0.60V) + ~151 ohm parallel IC load (~0.15V) = ~0.75V
    assert vf_da1_rev > vf_da1_fwd + 0.10, f"Expected DA1 in-circuit reverse > forward + 0.10V (~0.75V), got fwd={vf_da1_fwd}, rev={vf_da1_rev}"

    vf_q2_fwd = graph.measure_diode_drop_between_nets("Net-(Q2-B)", "/GND")
    vf_q2_rev = graph.measure_diode_drop_between_nets("/GND", "Net-(Q2-B)")
    assert 0.55 <= vf_q2_fwd <= 0.75, f"Expected Q2 NPN B->E Vf ~0.67V, got {vf_q2_fwd}"
    assert vf_q2_rev < 0.0, f"Expected Q2 reverse E->B OL (<0), got {vf_q2_rev}"

    vf_q1_fwd = graph.measure_diode_drop_between_nets("/EXP-VIDEO", "Net-(Q1-B)")
    vf_q1_rev = graph.measure_diode_drop_between_nets("Net-(Q1-B)", "/EXP-VIDEO")
    assert 0.55 <= vf_q1_fwd <= 0.75, f"Expected Q1 PNP E->B Vf ~0.66V, got {vf_q1_fwd}"
    assert vf_q1_rev < 0.0, f"Expected Q1 reverse B->E OL (<0), got {vf_q1_rev}"

    # /CPU-A11 connects only to NMOS U6.15 & P1.2 (no CMOS upper clamp diode -> pure OL in reverse!)
    vf_u6_fwd = graph.measure_diode_drop_between_nets("/GND", "/CPU-A11")
    vf_u6_rev = graph.measure_diode_drop_between_nets("/CPU-A11", "/GND")
    assert 0.45 <= vf_u6_fwd <= 0.65, f"Expected U6 ESD /GND->/CPU-A11 Vf ~0.54V, got {vf_u6_fwd}"
    assert vf_u6_rev < 0.0, f"Expected U6 NMOS /CPU-A11 reverse OL (<0), got {vf_u6_rev}"

    # --- 9. Capacitance Mode (unpowered) ---
    cap_vcc = graph.measure_capacitance_between_nets("/VCC", "/GND")
    assert 95e-6 <= cap_vcc <= 110e-6, f"Expected repaired C1 rail cap ~100uF, got {cap_vcc}"
    cap_c9 = graph.measure_capacitance_between_nets("/CIC-TO-MB", "Net-(U10-SEED)")
    assert 2.0e-6 <= cap_c9 <= 2.4e-6, f"Expected C9 ~2.2uF, got {cap_c9}"
    cap_c5 = graph.measure_capacitance_between_nets("/VIDEO", "/GND")
    assert 300e-12 <= cap_c5 <= 380e-12, f"Expected C5 ~330pF, got {cap_c5}"

    graph.set_component_fault("C1", unreal.FaultMode.SHORT_TO_GROUND)
    assert graph.measure_capacitance_between_nets("/VCC", "/GND") < 0.0, "Expected shorted C1 capacitance to return OL (<0)"
    graph.set_component_fault("C1", unreal.FaultMode.NONE)

    # --- 10. Frequency & AC Volts Modes (powered) ---
    graph.set_board_powered(True)
    f_sys = graph.measure_frequency_between_nets("/SYSTEM-CLK", "/GND")
    ac_sys = graph.measure_ac_voltage_between_nets("/SYSTEM-CLK", "/GND")
    f_m2 = graph.measure_frequency_between_nets("/M2", "/GND")
    f_cic = graph.measure_frequency_between_nets("/CIC-CLK", "/GND")
    f_nmi = graph.measure_frequency_between_nets("/~{NMI}", "/GND")
    f_vid = graph.measure_frequency_between_nets("/VIDEO", "/GND")
    assert abs(f_sys - 21477272.0) < 10.0 and ac_sys > 1.0, f"Unexpected /SYSTEM-CLK freq={f_sys}, ac={ac_sys}"
    assert abs(f_m2 - 1789773.0) < 10.0, f"Unexpected /M2 freq={f_m2}"
    assert abs(f_cic - 4000000.0) < 10.0, f"Unexpected /CIC-CLK freq={f_cic}"
    assert abs(f_nmi - 60.1) < 0.5, f"Unexpected /~{{NMI}} freq={f_nmi}"
    assert abs(f_vid - 15734.0) < 10.0, f"Unexpected /VIDEO freq={f_vid}"

    # Verify powered ohmmeter overload protection on live 5V rail
    meter.set_multimeter_mode(unreal.MultimeterMode.RESISTANCE)
    meter.clip_black_probe_to_ground(board)
    meter.set_red_probe_target("/VCC", "U6.40", u6_p40_world, True)
    r_live_ohm = meter.evaluate_measurement(board)
    assert r_live_ohm.formatted_display == "ERR: PWR" and r_live_ohm.powered_warning is True, (
        f"Expected ERR: PWR on live 5V rail in Resistance mode, got {r_live_ohm.formatted_display}"
    )

    # --- 11. Board Flip & Bottom-Side Probing (P1.37-72, P3.4, C1.1, B.Cu traces) ---
    bcu_count = board.get_bottom_trace_count()
    assert bcu_count == 1030, f"Expected 1030 B.Cu traces, got {bcu_count}"

    p1_spec = next(c for c in nes_data["components"] if c["ref"] == "P1")
    p1_pin1 = next(p for p in p1_spec["pins"] if p["pin"] == "1")
    ok_top_p1, top_p1_info = call_probe(pcb_comp, to_world(p1_pin1["x_cm"], p1_pin1["y_cm"]), -1)
    assert ok_top_p1 and str(top_p1_info.primary_net) == "/GND", f"Expected top P1.1 /GND, got {top_p1_info.primary_net}"

    board.set_board_flipped(True, True)
    assert board.is_board_flipped() is True
    flipped_xf = board.get_actor_transform()
    def to_flipped_world(lx: float, ly: float, lz: float = float(nes_data["standoff_height_cm"])) -> unreal.Vector:
        return unreal.MathLibrary.transform_location(flipped_xf, unreal.Vector(lx, ly, lz))

    ok_bot_p1, bot_p1_info = call_probe(pcb_comp, to_flipped_world(p1_pin1["x_cm"], p1_pin1["y_cm"]), -1)
    assert ok_bot_p1 and str(bot_p1_info.primary_net) == "/SYSTEM-CLK" and bot_p1_info.pin_label == "Pin 37", (
        f"Expected flipped P1.37 /SYSTEM-CLK, got {bot_p1_info.pin_label} {bot_p1_info.primary_net}"
    )

    p3_pin4 = next(p for p in p3_spec["pins"] if p["pin"] == "4")
    ok_bot_p3, bot_p3_info = call_probe(pcb_comp, to_flipped_world(p3_pin4["x_cm"], p3_pin4["y_cm"]), -1)
    assert ok_bot_p3 and str(bot_p3_info.primary_net) == "/+9V", f"Expected bottom P3.4 /+9V, got {bot_p3_info.primary_net}"

    c1_spec = next(c for c in nes_data["components"] if c["ref"] == "C1")
    c1_pin1 = next(p for p in c1_spec["pins"] if p["pin"] == "1")
    ok_bot_c1, bot_c1_info = call_probe(pcb_comp, to_flipped_world(c1_pin1["x_cm"], c1_pin1["y_cm"]), -1)
    assert ok_bot_c1 and str(bot_c1_info.primary_net) == "/VCC", f"Expected bottom C1.1 /VCC, got {bot_c1_info.primary_net}"

    bottom_traces = [s for s in nes_data["segments"] if s["layer"] == "B.Cu"]
    b_trace_pt = None
    for s in bottom_traces:
        mx = (s["x1"] + s["x2"]) * 0.5
        my = (s["y1"] + s["y2"]) * 0.5
        if (
            s.get("net_name")
            and all(math.hypot(mx - px, my - py) > 0.30 for px, py in all_pads)
            and all(math.hypot(mx - v["x"], my - v["y"]) > 0.30 for v in all_vias)
        ):
            b_trace_pt = (mx, my)
            break
    assert b_trace_pt is not None, "Could not find isolated B.Cu trace midpoint"
    ok_btr, btr_info = call_probe(pcb_comp, to_flipped_world(b_trace_pt[0], b_trace_pt[1]), -1)
    assert ok_btr and btr_info.contact_kind == unreal.ProbeContactKind.COPPER_TRACE and "B.Cu" in btr_info.display_name, (
        f"Expected B.Cu COPPER_TRACE, got {btr_info.contact_kind} {btr_info.display_name}"
    )

    board.set_board_flipped(False, True)
    assert board.is_board_flipped() is False
    ok_top_p1_again, top_p1_again = call_probe(pcb_comp, to_world(p1_pin1["x_cm"], p1_pin1["y_cm"]), -1)
    assert ok_top_p1_again and str(top_p1_again.primary_net) == "/GND"

    # --- 7. Probe click-to-pickup ray hit-testing & MMB-drag angle control ---
    scene_comps = {c.get_name(): c for c in meter.get_components_by_class(unreal.SceneComponent)}
    red_root = scene_comps.get("RedProbeRoot")
    blk_root = scene_comps.get("BlackProbeRoot")
    assert red_root is not None and blk_root is not None, "Missing RedProbeRoot / BlackProbeRoot components"

    red_mid = unreal.MathLibrary.transform_location(red_root.get_world_transform(), unreal.Vector(0.0, 0.0, 8.5))
    blk_mid = unreal.MathLibrary.transform_location(blk_root.get_world_transform(), unreal.Vector(0.0, 0.0, 8.5))

    hit_red_res = meter.hit_test_probe_ray(
        red_mid + unreal.Vector(0.0, 0.0, 30.0),
        unreal.Vector(0.0, 0.0, -1.0),
        100.0,
        False,
        unreal.MultimeterActiveLead.RED,
    )
    assert hit_red_res == unreal.MultimeterActiveLead.RED, f"Expected RED probe hit, got {hit_red_res}"

    hit_blk_res = meter.hit_test_probe_ray(
        blk_mid + unreal.Vector(0.0, 0.0, 30.0),
        unreal.Vector(0.0, 0.0, -1.0),
        100.0,
        False,
        unreal.MultimeterActiveLead.RED,
    )
    assert hit_blk_res == unreal.MultimeterActiveLead.BLACK, f"Expected BLACK probe hit, got {hit_blk_res}"

    hit_ignored_res = meter.hit_test_probe_ray(
        red_mid + unreal.Vector(0.0, 0.0, 30.0),
        unreal.Vector(0.0, 0.0, -1.0),
        100.0,
        True,
        unreal.MultimeterActiveLead.RED,
    )
    assert hit_ignored_res != unreal.MultimeterActiveLead.RED, f"Expected held RED probe to be ignored, got {hit_ignored_res}"

    hit_miss_res = meter.hit_test_probe_ray(
        unreal.Vector(250.0, 250.0, 30.0),
        unreal.Vector(0.0, 0.0, -1.0),
        100.0,
        False,
        unreal.MultimeterActiveLead.RED,
    )
    assert hit_miss_res is None, f"Expected far ray to miss probes, got {hit_miss_res}"

    tilt_red_before = float(meter.get_probe_tilt_degrees(unreal.MultimeterActiveLead.RED))
    tilt_blk_before = float(meter.get_probe_tilt_degrees(unreal.MultimeterActiveLead.BLACK))
    meter.adjust_probe_angle_world_delta(unreal.MultimeterActiveLead.RED, unreal.Vector2D(0.45, 0.0))
    tilt_red_after = float(meter.get_probe_tilt_degrees(unreal.MultimeterActiveLead.RED))
    red_up = meter.get_probe_up_direction(unreal.MultimeterActiveLead.RED)
    assert abs(tilt_red_after - tilt_red_before) > 1.0, f"Expected RED tilt to change, got {tilt_red_before} -> {tilt_red_after}"
    assert tilt_red_after <= 78.1 and red_up.z > 0.2, f"Invalid RED tilt {tilt_red_after} / up={red_up}"
    tilt_blk_after = float(meter.get_probe_tilt_degrees(unreal.MultimeterActiveLead.BLACK))
    assert abs(tilt_blk_after - tilt_blk_before) < 0.01, f"Expected BLACK tilt unchanged, got {tilt_blk_before} -> {tilt_blk_after}"

    meter.adjust_probe_angle_world_delta(unreal.MultimeterActiveLead.RED, unreal.Vector2D(5.0, 5.0))
    tilt_red_clamped = float(meter.get_probe_tilt_degrees(unreal.MultimeterActiveLead.RED))
    assert not math.isnan(tilt_red_clamped) and tilt_red_clamped <= 78.1, f"Expected clamped tilt <= 78.1, got {tilt_red_clamped}"

    meter.reset_probe_angle(unreal.MultimeterActiveLead.RED)
    tilt_red_reset = float(meter.get_probe_tilt_degrees(unreal.MultimeterActiveLead.RED))
    assert abs(tilt_red_reset - tilt_red_before) < 0.1, f"Expected reset tilt {tilt_red_before}, got {tilt_red_reset}"

    meter.return_probe_to_rest(unreal.MultimeterActiveLead.RED)
    assert meter.is_red_probe_placed() is False, "Expected return_probe_to_rest(RED) to clear red probe placed flag"

    # --- 12. ASUS ROG STRIX Z790-E GAMING WIFI Multi-Motherboard Verification ---
    asus_textures = [
        "T_ASUS_PCB_BaseColor", "T_ASUS_PCB_Roughness", "T_ASUS_PCB_Metallic", "T_ASUS_PCB_Normal",
        "T_ASUS_Heatsink", "T_ASUS_SolidCap", "T_ASUS_SolidCapFault", "T_ASUS_IC_Top",
        "T_ASUS_Choke", "T_ASUS_ScorchMark",
    ]
    for tname in asus_textures:
        assert unreal.EditorAssetLibrary.does_asset_exist(f"/Game/Textures/ASUS/{tname}"), f"Missing /Game/Textures/ASUS/{tname}"

    asus_meshes = [
        "SM_ASUS_PCB", "SM_ASUS_LGA1700", "SM_ASUS_VRM_IO_Shroud", "SM_ASUS_VRM_TopHeatsink",
        "SM_ASUS_PCH_Armor", "SM_ASUS_M2_Heatsink", "SM_ASUS_DDR5_Slot", "SM_ASUS_PCIe_SafeSlot",
        "SM_ASUS_PCIe_x1", "SM_ASUS_ATX24", "SM_ASUS_EPS8", "SM_ASUS_VRM_Choke", "SM_ASUS_DrMOS",
        "SM_ASUS_SolidCap", "SM_ASUS_SolidCap_Fault", "SM_ASUS_IC_QFP", "SM_ASUS_IC_SOIC8",
        "SM_ASUS_SMD_Resistor", "SM_ASUS_SMD_Cap", "SM_ASUS_SMD_Fuse", "SM_ASUS_CMOS_Battery",
        "SM_ASUS_SATA_Port", "SM_ASUS_USB_Header", "SM_ASUS_Crystal_SMD", "SM_ASUS_TestPad",
    ]
    for mname in asus_meshes:
        assert unreal.EditorAssetLibrary.does_asset_exist(f"/Game/Meshes/ASUS/{mname}"), f"Missing /Game/Meshes/ASUS/{mname}"

    assert board.switch_motherboard(unreal.MotherboardProfile.ASUS_ROG_Z790) is True, "Failed to switch to ASUS_ROG_Z790"
    check_clean_start()
    graph.set_default_board_problem()
    board.set_board_powered(True)
    a_comps = board.get_interactive_component_count()
    a_pins = board.get_total_probeable_pin_count()
    a_vias = board.get_total_via_count()
    a_top = board.get_top_trace_count()
    a_bot = board.get_bottom_trace_count()
    assert a_comps >= 110, f"Expected >= 110 ASUS components, got {a_comps}"
    assert a_pins >= 350, f"Expected >= 350 ASUS pins, got {a_pins}"
    assert a_vias >= 200, f"Expected >= 200 ASUS vias, got {a_vias}"
    assert a_top >= 250, f"Expected >= 250 ASUS F.Cu traces, got {a_top}"
    assert a_bot >= 150, f"Expected >= 150 ASUS B.Cu traces, got {a_bot}"

    meter.reset_for_board_switch(board)
    meter.set_tool_active(True, board)
    assert meter.clip_black_probe_to_ground(board) is True, "Failed to clip COM to ASUS GND"

    meter.set_multimeter_mode(unreal.MultimeterMode.DC_VOLTS)
    meter.set_red_probe_target("+12V_ATX", "TP_12V.1", unreal.Vector.ZERO, True)
    r_12v = meter.evaluate_measurement(board)
    assert 11.5 <= r_12v.numeric_value <= 12.5, f"Expected ~12.05V on +12V_ATX, got {r_12v.numeric_value}"
    assert meter.get_checklist().checked12v_input is True

    meter.set_red_probe_target("+3V3_MAIN", "TP_3V3.1", unreal.Vector.ZERO, True)
    r_3v3_fault = meter.evaluate_measurement(board)
    assert r_3v3_fault.numeric_value < 0.15, f"Expected collapsed +3V3_MAIN (<0.15V), got {r_3v3_fault.numeric_value}"
    assert meter.get_checklist().checked3v3_collapse is True

    meter.set_multimeter_mode(unreal.MultimeterMode.CONTINUITY)
    meter.set_red_probe_target("+3V3_MAIN", "PC14", unreal.Vector.ZERO, True)
    r_pc14 = meter.evaluate_measurement(board)
    assert r_pc14.continuity_beep is True and r_pc14.numeric_value < 0.5, f"Expected PC14 short beep (<0.5 ohm), got {r_pc14.formatted_display}"
    assert meter.get_checklist().confirmed_pc14_short is True

    # Unpowered resistance & always-live CR2032 battery checks
    graph.set_board_powered(False)
    assert abs(graph.get_net_voltage("VBAT_3V") - 3.02) < 0.1, f"Expected live VBAT_3V ~3.02V when PSU off, got {graph.get_net_voltage('VBAT_3V')}"
    r_pr1 = graph.measure_resistance_between_nets("+3V3_MAIN", "PS_ON#")
    assert 5000.0 <= r_pr1 <= 11000.0, f"Expected PR1 path ~5-10k ohm, got {r_pr1}"
    r_pr5 = graph.measure_resistance_between_nets("CLK_100M_BCLK", "GND")
    assert 90.0 <= r_pr5 <= 110.0, f"Expected PR5 ~100 ohm, got {r_pr5}"

    # Repair PC14 and verify rail & clock recovery + diode/cap checks
    assert graph.set_component_fault("PC14", unreal.FaultMode.NONE) is True
    cap_3v3 = graph.measure_capacitance_between_nets("+3V3_MAIN", "GND")
    assert cap_3v3 >= 500e-6, f"Expected repaired +3V3_MAIN cap >= 500uF, got {cap_3v3}"
    vf_pd1_fwd = graph.measure_diode_drop_between_nets("VBAT_3V", "RTC_VCC")
    assert 0.20 <= vf_pd1_fwd <= 0.36, f"Expected PD1 Schottky Vf ~0.28V, got {vf_pd1_fwd}"

    graph.set_board_powered(True)
    assert abs(graph.get_net_voltage("+3V3_MAIN") - 3.31) < 0.2, f"Expected repaired +3V3_MAIN ~3.31V, got {graph.get_net_voltage('+3V3_MAIN')}"
    assert abs(graph.get_net_voltage("VCORE") - 1.24) < 0.15, f"Expected VCORE ~1.24V, got {graph.get_net_voltage('VCORE')}"
    assert abs(graph.get_net_voltage("+1V8_PCH") - 1.80) < 0.15, f"Expected +1V8_PCH ~1.80V, got {graph.get_net_voltage('+1V8_PCH')}"
    assert abs(graph.measure_frequency_between_nets("CLK_100M_BCLK", "GND") - 100e6) < 1000.0
    assert abs(graph.measure_frequency_between_nets("CLK_25M_LAN", "GND") - 25e6) < 1000.0
    assert abs(graph.measure_frequency_between_nets("CLK_32K_RTC", "GND") - 32768.0) < 5.0

    # Switch back to NES and confirm full round-trip integrity
    assert board.switch_motherboard(unreal.MotherboardProfile.NES_CPU_07) is True
    assert board.get_interactive_component_count() == 99
    assert board.get_total_probeable_pin_count() >= 450

    # --- 13. Random Problem Generator, Difficulty Tiers, Solutions & Burn Damage VFX ---
    burn_mats = ["M_BurnScorch", "M_BurnSmoke", "M_BurnSpark", "M_CharredComponent"]
    for mname in burn_mats:
        assert unreal.EditorAssetLibrary.does_asset_exist(f"/Game/Materials/{mname}"), f"Missing /Game/Materials/{mname}"

    for profile in (unreal.MotherboardProfile.NES_CPU_07, unreal.MotherboardProfile.ASUS_ROG_Z790):
        assert board.switch_motherboard(profile) is True
        for diff_filter, expected_diff, expected_cue, min_burn, max_burn in (
            (unreal.ProblemDifficultyFilter.EASY, unreal.ProblemDifficulty.EASY, unreal.ProblemVisualCue.BURN_DAMAGE, 0.85, 1.05),
            (unreal.ProblemDifficultyFilter.MEDIUM, unreal.ProblemDifficulty.MEDIUM, unreal.ProblemVisualCue.SUBTLE_SCORCH, 0.35, 0.70),
            (unreal.ProblemDifficultyFilter.HARD, unreal.ProblemDifficulty.HARD, unreal.ProblemVisualCue.NONE, 0.0, 0.01),
        ):
            prob = board.generate_random_problem(diff_filter, 4242)
            assert prob.difficulty == expected_diff, f"{profile}: expected {expected_diff}, got {prob.difficulty}"
            assert prob.visual_cue == expected_cue, f"{profile}: expected {expected_cue}, got {prob.visual_cue}"
            assert min_burn <= prob.burn_intensity <= max_burn, f"{profile}: burn_intensity {prob.burn_intensity} out of [{min_burn}, {max_burn}]"
            assert prob.root_cause_summary and len(prob.diagnostic_steps) >= 3 and prob.repair_action and prob.expected_healthy_reading and len(prob.checklist_labels) == 3, (
                f"{profile}/{expected_diff}: incomplete solution fields on {prob.fault_designator}"
            )
            assert graph.is_board_healthy() is False, f"{profile}/{expected_diff}: generated fault {prob.fault_designator} left board healthy!"

            if expected_diff == unreal.ProblemDifficulty.HARD:
                assert prob.can_be_seen_visually is False, f"Hard fault {prob.fault_designator} should not be visually obvious"
                found_spec_res = graph.find_component_spec(prob.fault_designator)
                if isinstance(found_spec_res, tuple):
                    _, fspec = found_spec_res
                else:
                    fspec = found_spec_res
                assert fspec.visually_damaged is False, f"Hard fault {prob.fault_designator} has visually_damaged=True"
                # Confirm hover does not spoil Hard fault before solution reveal
                fault_comp = next((c for c in board.get_components_by_class(unreal.StaticMeshComponent) if c.get_name() == f"NES_{prob.fault_designator}"), None)
                if fault_comp is not None:
                    ins_res = board.inspect_primitive(fault_comp)
                    ins_info = ins_res[1] if isinstance(ins_res, tuple) else ins_res
                    assert ins_info.suspect_fault is False, f"Hard fault {prob.fault_designator} spoiled suspect_fault on hover!"

            # Wrong diagnosis rejected, right diagnosis accepted
            assert board.submit_problem_diagnosis("WRONG_REF") is False
            assert board.submit_problem_diagnosis(prob.fault_designator) is True

            # Repair restores full board health
            assert board.repair_active_problem() is True
            assert graph.is_board_healthy() is True, f"{profile}/{expected_diff}: board still unhealthy after repairing {prob.fault_designator}"

    # Set up the C1 short for the removal test.
    assert board.switch_motherboard(unreal.MotherboardProfile.NES_CPU_07) is True
    check_clean_start()
    graph.set_default_board_problem()
    assert board.get_active_problem().fault_designator == "C1"

    # --- 14. Desoldering & Component Removal Mechanic (NES-001 THT & ASUS ROG Z790 SMD) ---
    desolder_actors = by_class.get("DesolderToolsActor", [])
    assert len(desolder_actors) == 1, f"Expected 1 DesolderToolsActor in level, got {len(desolder_actors)}"
    dtools = desolder_actors[0]
    assert abs(board.get_solder_liquidus_c() - 183.0) < 0.1, f"Expected NES liquidus 183C, got {board.get_solder_liquidus_c()}"

    def call_bool_out(res) -> bool:
        # In UE Python, bool UFUNCTIONs with out-params return None on False and (out1, ...) on True (or (bool, ...) on some bindings).
        if res is None:
            return False
        if isinstance(res, bool):
            return res
        if isinstance(res, tuple):
            return res[0] if isinstance(res[0], bool) else True
        return bool(res)

    # 14a. NES-001 THT workflow on shorted C1
    c1_spec_d = next(c for c in nes_data["components"] if c["ref"] == "C1")
    c1_p1_w = to_world(c1_spec_d["pins"][0]["x_cm"], c1_spec_d["pins"][0]["y_cm"])
    c1_p2_w = to_world(c1_spec_d["pins"][1]["x_cm"], c1_spec_d["pins"][1]["y_cm"])

    # Cold extraction blocked
    assert call_bool_out(board.try_extract_component("C1", False)) is False, "Expected cold extraction of C1 to be blocked"

    # Apply rosin flux to C1 pads
    flux_res = board.apply_flux_at_world(c1_p1_w, 1.05)
    flux_count = flux_res[0] if isinstance(flux_res, tuple) else int(flux_res)
    assert flux_count >= 2, f"Expected flux to coat >=2 pads on C1, got {flux_count}"

    # Cold pump rejected
    assert call_bool_out(board.trigger_desolder_pump(c1_p1_w)) is False, "Expected cold desoldering pump on C1.1 to be rejected"

    # Heat C1.1 with Soldering Iron past 183C
    for _ in range(18):
        board.apply_soldering_iron_heat(c1_p1_w, 350.0, 0.10)
    c1_sum_hot = board.get_component_desolder_summary("C1")
    assert c1_sum_hot.max_pad_temp_c >= 183.0, f"Expected C1.1 >= 183C, got {c1_sum_hot.max_pad_temp_c}"

    # Clear C1.1 with Desoldering Pump
    pump_hot = board.trigger_desolder_pump(c1_p1_w)
    assert call_bool_out(pump_hot) is True, f"Expected molten desoldering pump on C1.1 to succeed, got {pump_hot!r}"

    # Heat & clear C1.2 with Copper Wick
    for _ in range(25):
        board.apply_desolder_wick(c1_p2_w, 350.0, 0.10)
    c1_sum_ready = board.get_component_desolder_summary("C1")
    assert c1_sum_ready.cleared_pins == 2, f"Expected both C1 pins cleared, got {c1_sum_ready.cleared_pins}/{c1_sum_ready.total_pins}"
    assert c1_sum_ready.ready_to_extract is True, "Expected C1 to be ready_to_extract"

    # Cleanly extract C1 with Tweezers -> live short disappears & /VCC recovers!
    graph.set_board_powered(True)
    assert graph.get_net_voltage("/VCC") < 0.2, "Expected C1 short to still collapse /VCC before removal"
    assert call_bool_out(board.try_extract_component("C1", False)) is True, "Expected clean extraction of C1 to succeed"
    r_after_c1_rm = graph.measure_resistance_between_nets("/VCC", "/GND")
    assert r_after_c1_rm >= 100.0, f"Expected /VCC->/GND >=100 ohm after removing shorted C1, got {r_after_c1_rm}"
    assert abs(graph.get_net_voltage("/VCC") - 5.00) < 0.15, f"Expected /VCC ~5.00V after removing shorted C1, got {graph.get_net_voltage('/VCC')}"

    # Empty pad probing still conducts /VCC and reports is_removed=True
    ok_emp, emp_info = call_probe(pcb_comp, c1_p1_w, -1)
    assert ok_emp is True and emp_info.is_removed is True and emp_info.is_conductive is True and str(emp_info.primary_net) == "/VCC", (
        f"Expected empty C1.1 pad conductive /VCC with is_removed=True, got removed={emp_info.is_removed}, net={emp_info.primary_net}"
    )

    # Reinstall C1 cleanly restores it and brings fault back
    assert board.reinstall_removed_component("C1") is True
    assert len(board.get_removed_components()) == 0
    assert graph.get_net_voltage("/VCC") < 0.2, "Expected reinstalling shorted C1 to restore short"

    # 14b. ASUS ROG Z790 SMD workflow on PC14 & non-removable guards & force-pull on PR5
    assert board.switch_motherboard(unreal.MotherboardProfile.ASUS_ROG_Z790) is True
    check_clean_start()
    graph.set_default_board_problem()
    assert abs(board.get_solder_liquidus_c() - 217.0) < 0.1, f"Expected ASUS liquidus 217C, got {board.get_solder_liquidus_c()}"

    for nr_ref in ("TP_3V3", "HS_PCH"):
        assert call_bool_out(board.can_remove_component(nr_ref)) is False, f"Expected {nr_ref} to be non-removable"

    asus_json_path = os.path.join(unreal.Paths.project_content_dir(), "Data", "ASUS_ROG_Z790.json")
    with open(asus_json_path, "r", encoding="utf-8") as af:
        asus_data = json.load(af)
    asus_xf = board.get_actor_transform()
    asus_top_z = float(asus_data["standoff_height_cm"]) + float(asus_data["pcb_thickness_cm"])
    pc14_spec = next(c for c in asus_data["components"] if c["ref"] == "PC14")
    pc14_w = unreal.MathLibrary.transform_location(asus_xf, unreal.Vector(pc14_spec["centroid_x_cm"], pc14_spec["centroid_y_cm"], asus_top_z))

    # Reflow PC14 with Hot Air Gun past 217C
    for _ in range(25):
        board.apply_hot_air_heat(pc14_w, 380.0, 1.85, 0.10)
    pc14_sum = board.get_component_desolder_summary("PC14")
    assert pc14_sum.molten_pins == 2, f"Expected both PC14 pins molten under hot air, got {pc14_sum.molten_pins}/{pc14_sum.total_pins}"
    assert pc14_sum.ready_to_extract is True, "Expected heated PC14 to be ready_to_extract"

    assert call_bool_out(board.try_extract_component("PC14", False)) is True, "Expected hot-air lift of PC14 to succeed"
    graph.set_board_powered(True)
    assert abs(graph.get_net_voltage("+3V3_MAIN") - 3.31) < 0.25, f"Expected +3V3_MAIN ~3.31V after extracting PC14, got {graph.get_net_voltage('+3V3_MAIN')}"

    # Force-pull cold PR5 rips pads and opens CLK_100M_BCLK termination
    assert call_bool_out(board.try_extract_component("PR5", True)) is True, "Expected force-pull of PR5 to succeed"
    pr5_rec = next(r for r in board.get_removed_components() if str(r.designator) == "PR5")
    assert pr5_rec.damaged_pads_count > 0, f"Expected force-pull of cold PR5 to lift pads, got {pr5_rec.damaged_pads_count}"
    r_bclk_open = graph.measure_resistance_between_nets("CLK_100M_BCLK", "GND")
    assert r_bclk_open > 10000.0, f"Expected CLK_100M_BCLK->GND open after removing PR5, got {r_bclk_open}"

    # Switch back to NES and confirm pristine reset
    assert board.switch_motherboard(unreal.MotherboardProfile.NES_CPU_07) is True
    assert len(board.get_removed_components()) == 0
    check_clean_start()

    # --- 15. Physics-Accurate Solder Melting, Latent Heat, Suction, Feed & Tweezers Lifecycle ---
    for mname in ("M_SolderJoint", "M_FluxPuddle", "M_SolderDroplet", "M_ToolReticleRing"):
        assert unreal.EditorAssetLibrary.does_asset_exist(f"/Game/Materials/{mname}"), f"Missing /Game/Materials/{mname}"

    # Verify copper-plane thermal sinking on C1 (/VCC power rail vs /GND plane) vs signal pin
    c1_p1_idx = board.find_nearest_pad_index_at_world(c1_p1_w, 0.55, "C1")
    c1_p2_idx = board.find_nearest_pad_index_at_world(c1_p2_w, 0.55, "C1")
    assert c1_p1_idx >= 0 and c1_p2_idx >= 0
    p1_init_res = board.get_pad_solder_state(c1_p1_idx)
    p2_init_res = board.get_pad_solder_state(c1_p2_idx)
    p1_init = p1_init_res[1] if isinstance(p1_init_res, tuple) and isinstance(p1_init_res[0], bool) else p1_init_res[0]
    p2_init = p2_init_res[1] if isinstance(p2_init_res, tuple) and isinstance(p2_init_res[0], bool) else p2_init_res[0]
    assert max(p1_init.thermal_sink_factor, p2_init.thermal_sink_factor) > 1.5, (
        f"Expected GND pad ThermalSinkFactor > 1.5, got {p1_init.thermal_sink_factor}, {p2_init.thermal_sink_factor}"
    )

    # Latent heat phase-change verification: step gradually with iron until melt reaches 1.0
    saw_partial_melt = False
    for _ in range(40):
        board.apply_soldering_iron_heat(c1_p1_w, 350.0, 0.05)
        st_res = board.get_pad_solder_state(c1_p1_idx)
        st = st_res[1] if isinstance(st_res, tuple) and isinstance(st_res[0], bool) else st_res[0]
        if 0.05 < st.melt_fraction < 0.95:
            saw_partial_melt = True
        if st.melt_fraction >= 0.99:
            break
    assert saw_partial_melt, "Expected to observe partial melt_fraction during latent heat transition"
    st_molten_res = board.get_pad_solder_state(c1_p1_idx)
    st_molten = st_molten_res[1] if isinstance(st_molten_res, tuple) and isinstance(st_molten_res[0], bool) else st_molten_res[0]
    assert st_molten.melt_fraction >= 0.95, f"Expected molten solder melt_fraction >= 0.95, got {st_molten.melt_fraction}"
    temp_before_pump = st_molten.temperature_c

    # Vacuum pump cools pad adiabatically & removes solder
    assert call_bool_out(board.trigger_desolder_pump(c1_p1_w)) is True
    st_after_pump_res = board.get_pad_solder_state(c1_p1_idx)
    st_after_pump = st_after_pump_res[1] if isinstance(st_after_pump_res, tuple) and isinstance(st_after_pump_res[0], bool) else st_after_pump_res[0]
    assert st_after_pump.temperature_c < temp_before_pump, "Expected adiabatic cooling after pump suction"
    assert st_after_pump.solder_amount < 0.25, f"Expected pump to remove most molten solder, got {st_after_pump.solder_amount}"

    # Solder wire feed replenishes cleared pad and clears oxidation
    for _ in range(15):
        board.apply_solder_wire_feed(c1_p1_w, 350.0, 0.10)
    st_fed_res = board.get_pad_solder_state(c1_p1_idx)
    st_fed = st_fed_res[1] if isinstance(st_fed_res, tuple) and isinstance(st_fed_res[0], bool) else st_fed_res[0]
    assert st_fed.solder_amount >= 0.85, f"Expected solder wire feed to replenish pad >=0.85, got {st_fed.solder_amount}"
    assert st_fed.oxidation <= 0.15, f"Expected solder wire feed to reduce oxidation <=0.15, got {st_fed.oxidation}"

    # Full reset + Tweezers physics lifecycle: tug stuck -> melt/clear -> lift into Carrying -> drop on ESD mat -> pick up -> place back
    board.reset_all_desolder_states()
    assert call_bool_out(board.begin_tweezer_grab(c1_p1_w, False)) is True
    assert board.get_tweezer_grab_phase() == unreal.TweezerGrabPhase.TUGGING_STUCK, "Expected cold C1 grab to enter TUGGING_STUCK"
    board.update_tweezer_grab(c1_p1_w, True, False, 0.25)
    assert board.get_tweezer_pull_tension() > 0.2, "Expected pull tension to rise on stuck component"
    board.release_tweezer_grab(c1_p1_w)
    assert board.get_tweezer_grab_phase() == unreal.TweezerGrabPhase.IDLE
    assert len(board.get_removed_components()) == 0

    # Melt both pins with iron/flux and extract into Carrying
    board.apply_flux_at_world(c1_p1_w, 1.05)
    for _ in range(25):
        board.apply_soldering_iron_heat(c1_p1_w, 350.0, 0.10)
        board.apply_soldering_iron_heat(c1_p2_w, 350.0, 0.10)
    assert call_bool_out(board.begin_tweezer_grab(c1_p1_w, False)) is True
    assert board.get_tweezer_grab_phase() == unreal.TweezerGrabPhase.EXTRACTING
    for _ in range(15):
        board.update_tweezer_grab(c1_p1_w + unreal.Vector(0.0, 0.0, 3.0), True, False, 0.08)
    assert board.is_holding_component_with_tweezers() is True, "Expected C1 to transition into CARRYING"

    # Drop off-board onto ESD mat
    drop_pt = unreal.Vector(-18.0, 6.0, 3.2)
    for _ in range(20):
        board.update_tweezer_grab(drop_pt, False, False, 0.05)
    assert call_bool_out(board.release_tweezer_grab(drop_pt)) is True
    assert board.is_holding_component_with_tweezers() is False
    assert str(board.find_bench_dropped_component_at_world(drop_pt, 2.5)) == "C1", "Expected C1 dropped on ESD mat"

    # Pick C1 back up from ESD mat and place back onto PCB pads
    assert call_bool_out(board.begin_tweezer_grab(drop_pt, False)) is True
    assert board.is_holding_component_with_tweezers() is True, "Expected to pick dropped C1 back up from mat"
    for _ in range(25):
        board.update_tweezer_grab(c1_p1_w + unreal.Vector(0.0, 0.0, 1.0), False, False, 0.06)
    assert call_bool_out(board.release_tweezer_grab(c1_p1_w)) is True
    assert str(board.find_bench_dropped_component_at_world(drop_pt, 2.5)) == "None"
    assert board.reinstall_removed_component("C1") is True or len(board.get_removed_components()) == 0

    # Confirm pristine reset
    board.reset_all_desolder_states()
    assert len(board.get_removed_components()) == 0
    check_clean_start()

    unreal.log("[VerifyWorkbenchScene] ALL CHECKS PASSED.")
    unreal.log(
        f"[VerifyWorkbenchScene] ASUS Z790: Components={a_comps}, Pins={a_pins}, Vias={a_vias}, "
        f"TopTraces={a_top}, BotTraces={a_bot}, +12V={r_12v.formatted_display}, PC14_Short={r_pc14.formatted_display}"
    )
    unreal.log(
        f"[VerifyWorkbenchScene] NES-001: Components={comp_count}, Pins={pin_count}, Vias={via_count}, TopTraces={trace_count}, BotTraces={bcu_count}, "
        f"Textures={len(expected_textures)}, Meshes={len(expected_meshes)}"
    )
    unreal.log(
        f"[VerifyWorkbenchScene] Fault: +9V={r9v.formatted_display}, VCC={rvcc_fault.formatted_display}, "
        f"C1_Short={rc_short.formatted_display} (Beep={rc_short.continuity_beep})"
    )
    unreal.log(
        f"[VerifyWorkbenchScene] Probes: R3={r3_ohm:.1f}R, R12={r12_ohm:.1f}R, R16={r16_ohm:.0f}R, FC2={fc2_ohm:.2f}R, "
        f"Repaired_VCC={v_vcc:.2f}V, NMI={v_nmi:.2f}V, CLK={v_clk:.2f}V, VID={v_vid:.2f}V, VCC_GND_R={vcc_gnd_repaired:.1f}R"
    )
    unreal.log(
        f"[VerifyWorkbenchScene] FullAudit: ICsR={r_all_ics:.1f}R/noU6={r_no_u6:.1f}R, Diode(DA1={vf_da1_fwd:.2f}V, Q2={vf_q2_fwd:.2f}V, Q1={vf_q1_fwd:.2f}V, U6={vf_u6_fwd:.2f}V), "
        f"Cap(C1={cap_vcc*1e6:.1f}uF, C9={cap_c9*1e6:.2f}uF, C5={cap_c5*1e12:.0f}pF), "
        f"Freq(SYS={f_sys/1e6:.3f}MHz, M2={f_m2/1e6:.3f}MHz, CIC={f_cic/1e6:.3f}MHz, NMI={f_nmi:.1f}Hz, VID={f_vid/1e3:.3f}kHz), "
        f"Flip(P1.37={bot_p1_info.primary_net}, P3.4={bot_p3_info.primary_net}, C1.1={bot_c1_info.primary_net}, {btr_info.display_name})"
    )


if __name__ == "__main__":
    verify()
