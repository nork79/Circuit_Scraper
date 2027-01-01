"""
Non-destructive UE 5.9 asset updater for Phase 1.1.
Avoids delete_all_material_expressions() on materials already rooted at startup by
L_Workbench (which triggers Assertion failed: !IsRooted() in UE 5.9).
Creates/updates:
  - /Game/Materials/M_ThroughHolePad
  - /Game/Materials/M_THTLead
  - /Game/Materials/M_SolderJoint (adds BLEND_MASKED + IsThroughHole mask)
Assigns materials on:
  - SM_NES_CeramicDisc_P5, SM_THT_Pad_Circle, SM_THT_Pad_Rect, SM_THT_Lead
Wires the new mesh and material slots on Motherboard_Main in /Game/Maps/L_Workbench and saves.
"""

import os
import sys
import unreal

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
if TOOLS_DIR not in sys.path:
    sys.path.insert(0, TOOLS_DIR)

import BuildWorkbenchScene as bws


def log(msg: str) -> None:
    unreal.log(f"[ApplyPhase1_1Assets] {msg}")


def find_node(mat, cls, param_name=None, desc=None):
    for node in unreal.ObjectIterator(cls):
        if node.get_outer() != mat:
            continue
        if param_name is not None and str(node.get_editor_property("parameter_name")) != param_name:
            continue
        if desc is not None and str(node.get_editor_property("description")) != desc:
            continue
        return node
    return None


def get_or_create_node(mat, cls, x: int, y: int, param_name=None, desc=None):
    existing = find_node(mat, cls, param_name=param_name, desc=desc)
    if existing is not None:
        return existing
    node = unreal.MaterialEditingLibrary.create_material_expression(mat, cls, x, y)
    if param_name is not None:
        node.set_editor_property("parameter_name", param_name)
    if desc is not None:
        node.set_editor_property("description", desc)
    return node


def get_or_create_custom_data(mat, data_index: int, default_val: float, x: int, y: int):
    for node in unreal.ObjectIterator(unreal.MaterialExpressionPerInstanceCustomData):
        if node.get_outer() == mat and int(node.get_editor_property("data_index")) == data_index:
            bws.set_if_has_prop(node, "const_default_value", float(default_val))
            return node
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionPerInstanceCustomData, x, y
    )
    bws.set_if_has_prop(node, "data_index", data_index)
    bws.set_if_has_prop(node, "const_default_value", float(default_val))
    return node


def get_or_create_custom_hlsl(mat, desc: str, code: str, input_names: list, output_type, x: int, y: int):
    existing = find_node(mat, unreal.MaterialExpressionCustom, desc=desc)
    if existing is not None:
        existing.set_editor_property("output_type", output_type)
        existing.set_editor_property("code", code)
        inputs = []
        for n in input_names:
            ci = unreal.CustomInput()
            ci.set_editor_property("input_name", n)
            inputs.append(ci)
        existing.set_editor_property("inputs", inputs)
        return existing
    return bws.make_custom_hlsl(mat, desc, code, input_names, output_type, x, y)


def load_or_create_material(name: str) -> unreal.Material:
    full_path = f"{bws.MATERIALS_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full_path):
        mat = unreal.EditorAssetLibrary.load_asset(full_path)
        if mat is not None:
            return mat
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    return asset_tools.create_asset(name, bws.MATERIALS_DIR, unreal.Material, unreal.MaterialFactoryNew())


def update_solder_joint_material() -> unreal.Material:
    mat = load_or_create_material("M_SolderJoint")
    mel = unreal.MaterialEditingLibrary
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("opacity_mask_clip_value", 0.3333)

    solder_amt = get_or_create_node(mat, unreal.MaterialExpressionScalarParameter, -1100, 400, param_name="SolderAmount")
    pad_lifted = get_or_create_node(mat, unreal.MaterialExpressionScalarParameter, -1100, 700, param_name="PadLifted")
    melt_frac = get_or_create_node(mat, unreal.MaterialExpressionScalarParameter, -1100, 200, param_name="MeltFraction")
    is_tht = get_or_create_node(mat, unreal.MaterialExpressionScalarParameter, -1100, 1000, param_name="IsThroughHole")
    is_tht.set_editor_property("default_value", 0.0)

    rough_node = find_node(mat, unreal.MaterialExpressionCustom, desc="SolderMeniscusRoughness")
    if rough_node is not None:
        rough_node.set_editor_property(
            "code",
            "float solidR = lerp(0.32 + Oxidation * 0.32, 0.40 + Oxidation * 0.28, saturate(IsLeadFree));\n"
            "float alloyR = lerp(solidR, 0.10, saturate(MeltFraction));\n"
            "float baseR = lerp(0.28, alloyR, smoothstep(0.12, 0.28, SolderAmount));\n"
            "return saturate(lerp(baseR, 0.88, saturate(PadLifted)));",
        )

    mask_node = get_or_create_custom_hlsl(
        mat,
        "SolderMaskThroughHole",
        "if (IsThroughHole > 0.5 && (SolderAmount <= 0.125 || PadLifted > 0.5 || MeltFraction < 0.05)) return 0.0;\n"
        "return 1.0;",
        ["IsThroughHole", "SolderAmount", "PadLifted", "MeltFraction"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        -520,
        960,
    )
    mel.connect_material_expressions(is_tht, "", mask_node, "IsThroughHole")
    mel.connect_material_expressions(solder_amt, "", mask_node, "SolderAmount")
    mel.connect_material_expressions(pad_lifted, "", mask_node, "PadLifted")
    mel.connect_material_expressions(melt_frac, "", mask_node, "MeltFraction")
    mel.connect_material_property(mask_node, "", unreal.MaterialProperty.MP_OPACITY_MASK)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log("Updated /Game/Materials/M_SolderJoint (BLEND_MASKED + IsThroughHole)")
    return mat


def upsert_through_hole_pad_material() -> unreal.Material:
    mat = load_or_create_material("M_ThroughHolePad")
    bws.set_if_has_prop(mat, "used_with_instanced_static_meshes", True)
    mel = unreal.MaterialEditingLibrary

    uv_node = get_or_create_node(mat, unreal.MaterialExpressionTextureCoordinate, -1380, -340)
    cam_vec_ws = get_or_create_node(mat, unreal.MaterialExpressionCameraVectorWS, -1380, -200)
    vts_node = get_or_create_node(mat, unreal.MaterialExpressionTransform, -1160, -200)
    bws.set_if_has_prop(vts_node, "transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
    bws.set_if_has_prop(vts_node, "transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    mel.connect_material_expressions(cam_vec_ws, "", vts_node, "")

    world_pos = get_or_create_node(mat, unreal.MaterialExpressionWorldPosition, -1380, -60)
    time_node = get_or_create_node(mat, unreal.MaterialExpressionTime, -1380, 60)

    cd_solder = get_or_create_custom_data(mat, 0, 1.0, -1380, 180)
    cd_has_lead = get_or_create_custom_data(mat, 1, 1.0, -1380, 260)
    cd_is_via = get_or_create_custom_data(mat, 2, 0.0, -1380, 340)
    cd_lifted = get_or_create_custom_data(mat, 3, 0.0, -1380, 420)
    cd_rx = get_or_create_custom_data(mat, 4, 0.05, -1380, 500)
    cd_ry = get_or_create_custom_data(mat, 5, 0.05, -1380, 580)
    cd_thick = get_or_create_custom_data(mat, 6, 0.20, -1380, 660)
    cd_style = get_or_create_custom_data(mat, 7, 0.0, -1380, 740)
    cd_melt = get_or_create_custom_data(mat, 8, 0.0, -1380, 820)
    cd_ox = get_or_create_custom_data(mat, 9, 0.14, -1380, 900)

    preamble = (
        "const float DrillRatio = 0.50;\n"
        "const float LeadFrac = 0.50;\n"
        "float2 pPad = (UV - float2(0.5, 0.5)) * 2.0;\n"
        "float rPad = length(pPad);\n"
        "float2 p = pPad / DrillRatio;\n"
        "float rDrill = length(p);\n"
        "float aa = max(fwidth(rDrill), 0.015);\n"
        "float inHole = 1.0 - smoothstep(1.0 - aa, 1.0 + aa, rDrill);\n"
        "float solderCov = smoothstep(0.12, 0.28, SolderAmount);\n"
        "float m = saturate(MeltFraction);\n"
        "float rx = max(DrillRxCm, 0.005);\n"
        "float ry = max(DrillRyCm, 0.005);\n"
        "float thick = max(BoardThickCm, 0.05);\n"
        "float3 D = normalize(-Vts);\n"
        "float Dz = min(D.z, -0.001);\n"
        "float2 q = float2(D.x / rx, D.y / ry);\n"
        "float aB = dot(q, q);\n"
        "float bB = dot(p, q);\n"
        "float cB = dot(p, p) - 1.0;\n"
        "float discB = max(0.0, bB * bB - aB * cB);\n"
        "float sBarrel = (aB > 1e-6) ? ((-bB + sqrt(discB)) / aB) : 1e5;\n"
        "float depthBarrel = sBarrel * (-Dz);\n"
        "float2 hitB = p + sBarrel * q;\n"
        "bool bHitLead = false;\n"
        "float sLead = 1e5;\n"
        "float depthLead = 0.0;\n"
        "bool bLeadCap = false;\n"
        "if (HasLead > 0.5 && PadLifted < 0.5) {\n"
        "  float cL = dot(p, p) - LeadFrac * LeadFrac;\n"
        "  if (cL <= 0.0) {\n"
        "    bHitLead = true; bLeadCap = true; sLead = 0.0; depthLead = 0.0;\n"
        "  } else if (aB > 1e-6 && bB < 0.0) {\n"
        "    float discL = bB * bB - aB * cL;\n"
        "    if (discL >= 0.0) {\n"
        "      float sCand = (-bB - sqrt(discL)) / aB;\n"
        "      float dCand = sCand * (-Dz);\n"
        "      if (sCand >= 0.0 && dCand <= thick && sCand < sBarrel) {\n"
        "        bHitLead = true; sLead = sCand; depthLead = dCand;\n"
        "      }\n"
        "    }\n"
        "  }\n"
        "}\n"
        "float2 hitL = p + sLead * q;\n"
    )

    all_inputs = [
        "UV", "Vts", "WorldPos", "T",
        "SolderAmount", "HasLead", "IsVia", "PadLifted",
        "DrillRxCm", "DrillRyCm", "BoardThickCm", "MetalStyle",
        "MeltFraction", "Oxidation",
    ]

    def wire_all(expr):
        mel.connect_material_expressions(uv_node, "", expr, "UV")
        mel.connect_material_expressions(vts_node, "", expr, "Vts")
        mel.connect_material_expressions(world_pos, "", expr, "WorldPos")
        mel.connect_material_expressions(time_node, "", expr, "T")
        mel.connect_material_expressions(cd_solder, "", expr, "SolderAmount")
        mel.connect_material_expressions(cd_has_lead, "", expr, "HasLead")
        mel.connect_material_expressions(cd_is_via, "", expr, "IsVia")
        mel.connect_material_expressions(cd_lifted, "", expr, "PadLifted")
        mel.connect_material_expressions(cd_rx, "", expr, "DrillRxCm")
        mel.connect_material_expressions(cd_ry, "", expr, "DrillRyCm")
        mel.connect_material_expressions(cd_thick, "", expr, "BoardThickCm")
        mel.connect_material_expressions(cd_style, "", expr, "MetalStyle")
        mel.connect_material_expressions(cd_melt, "", expr, "MeltFraction")
        mel.connect_material_expressions(cd_ox, "", expr, "Oxidation")

    base_color_code = (
        preamble
        + "float3 copper = float3(0.62, 0.30, 0.12);\n"
        "float3 enigGold = float3(0.68, 0.48, 0.14);\n"
        "float3 ringMetal = lerp(copper, enigGold, saturate(MetalStyle));\n"
        "float3 hasl = float3(0.62, 0.65, 0.66);\n"
        "float3 viaTop = lerp(hasl, float3(0.72, 0.56, 0.22), saturate(MetalStyle));\n"
        "float3 solidSolder = lerp(float3(0.58, 0.60, 0.64), float3(0.46, 0.48, 0.52), saturate(Oxidation * 0.65 + MetalStyle * 0.20));\n"
        "float shimmer = 0.03 * sin(WorldPos.x * 48.0 + T * 10.5) * cos(WorldPos.y * 48.0 - T * 9.0) * m;\n"
        "float3 liquidSolder = float3(0.84, 0.87, 0.92) + float3(shimmer, shimmer, shimmer);\n"
        "float3 alloyCol = lerp(solidSolder, liquidSolder, m);\n"
        "float3 liftedFR4 = float3(0.14, 0.10, 0.055);\n"
        "float3 outerCol;\n"
        "if (PadLifted > 0.5) {\n"
        "  outerCol = lerp(liftedFR4, float3(0.26, 0.12, 0.05), smoothstep(0.62, 0.95, rPad));\n"
        "} else if (solderCov < 0.02) {\n"
        "  float rimGlint = 1.0 + 0.12 * (1.0 - smoothstep(1.0, 1.18, rDrill));\n"
        "  outerCol = ringMetal * rimGlint;\n"
        "} else if (IsVia > 0.5) {\n"
        "  outerCol = lerp(ringMetal, lerp(viaTop, liquidSolder, m), solderCov);\n"
        "} else {\n"
        "  float edgeCopper = smoothstep(0.90, 0.98, rPad);\n"
        "  outerCol = lerp(ringMetal, lerp(alloyCol, ringMetal, edgeCopper * 0.72), solderCov);\n"
        "}\n"
        "float3 holeCol = float3(0.005, 0.006, 0.008);\n"
        "if (solderCov > 0.05 && PadLifted < 0.5) {\n"
        "  if (IsVia < 0.5) {\n"
        "    float meniscusShade = lerp(0.86, 1.05, saturate(rDrill));\n"
        "    holeCol = alloyCol * meniscusShade;\n"
        "  } else {\n"
        "    float dimpleShade = lerp(0.48, 0.96, saturate(rDrill * 1.10));\n"
        "    holeCol = lerp(viaTop, alloyCol, m) * dimpleShade;\n"
        "  }\n"
        "} else {\n"
        "  if (bHitLead) {\n"
        "    float leadAO = bLeadCap ? 1.0 : lerp(1.0, 0.42, saturate(depthLead / thick));\n"
        "    holeCol = float3(0.72, 0.76, 0.82) * leadAO;\n"
        "  } else if (depthBarrel < thick) {\n"
        "    float zF = saturate(depthBarrel / thick);\n"
        "    float microRing = 1.0 + 0.07 * sin(depthBarrel * 280.0);\n"
        "    float ao = lerp(1.0, 0.40, pow(zF, 0.60)) * (HasLead > 0.5 ? 0.86 : 1.0);\n"
        "    float3 wallBase = (PadLifted > 0.5) ? float3(0.08, 0.06, 0.035) : float3(0.92, 0.44, 0.14);\n"
        "    holeCol = wallBase * microRing * ao;\n"
        "  } else {\n"
        "    holeCol = float3(0.005, 0.006, 0.008);\n"
        "  }\n"
        "}\n"
        "return lerp(outerCol, holeCol, inHole);"
    )
    bc_expr = get_or_create_custom_hlsl(mat, "THTPadBaseColor", base_color_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT3, -460, -280)
    wire_all(bc_expr)

    normal_code = (
        preamble
        + "float3 nOut = float3(0.0, 0.0, 1.0);\n"
        "if (inHole > 0.05) {\n"
        "  float3 nHole = float3(0.0, 0.0, 1.0);\n"
        "  if (solderCov > 0.05 && PadLifted < 0.5) {\n"
        "    if (IsVia < 0.5) {\n"
        "      nHole = normalize(float3(p.x * 0.35, p.y * 0.35, 1.0));\n"
        "    } else {\n"
        "      nHole = normalize(float3(p.x * 0.35, p.y * 0.35, 1.0));\n"
        "    }\n"
        "  } else if (bHitLead) {\n"
        "    if (!bLeadCap) {\n"
        "      nHole = normalize(float3(hitL.x / rx, hitL.y / ry, 0.38 / max(rx, ry)));\n"
        "    }\n"
        "  } else if (depthBarrel < thick) {\n"
        "    nHole = normalize(float3(-hitB.x / rx, -hitB.y / ry, 0.55 / max(rx, ry)));\n"
        "  }\n"
        "  nOut = normalize(lerp(nOut, nHole, inHole));\n"
        "}\n"
        "return nOut;"
    )
    n_expr = get_or_create_custom_hlsl(mat, "THTPadNormal", normal_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT3, -460, 20)
    wire_all(n_expr)

    rough_code = (
        preamble
        + "float outerR = (PadLifted > 0.5) ? 0.88 : ((solderCov < 0.02) ? 0.30 : ((IsVia > 0.5) ? lerp(0.28, 0.10, m) : lerp(0.24 + Oxidation * 0.22, 0.10, m)));\n"
        "float holeR = 0.96;\n"
        "if (solderCov > 0.05 && PadLifted < 0.5) {\n"
        "  holeR = (IsVia < 0.5) ? lerp(0.22 + Oxidation * 0.20, 0.10, m) : lerp(0.28, 0.10, m);\n"
        "} else if (bHitLead) {\n"
        "  holeR = 0.26;\n"
        "} else if (depthBarrel < thick) {\n"
        "  holeR = (PadLifted > 0.5) ? 0.90 : 0.30;\n"
        "}\n"
        "return saturate(lerp(outerR, holeR, inHole));"
    )
    r_expr = get_or_create_custom_hlsl(mat, "THTPadRoughness", rough_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT1, -460, 280)
    wire_all(r_expr)

    metal_code = (
        preamble
        + "float outerM = (PadLifted > 0.5) ? 0.05 : ((solderCov < 0.02) ? 0.92 : ((IsVia > 0.5) ? 0.92 : 0.94));\n"
        "float holeM = 0.0;\n"
        "if (solderCov > 0.05 && PadLifted < 0.5) {\n"
        "  holeM = 0.94;\n"
        "} else if (bHitLead) {\n"
        "  holeM = 0.92;\n"
        "} else if (depthBarrel < thick) {\n"
        "  holeM = (PadLifted > 0.5) ? 0.06 : 0.88;\n"
        "}\n"
        "return saturate(lerp(outerM, holeM, inHole));"
    )
    m_expr = get_or_create_custom_hlsl(mat, "THTPadMetallic", metal_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT1, -460, 480)
    wire_all(m_expr)

    spec_code = (
        preamble
        + "float outerS = (PadLifted > 0.5) ? 0.25 : ((solderCov < 0.02) ? 0.60 : ((IsVia > 0.5) ? 0.62 : 0.66));\n"
        "float holeS = 0.04;\n"
        "if (solderCov > 0.05 && PadLifted < 0.5) {\n"
        "  holeS = 0.66;\n"
        "} else if (bHitLead) {\n"
        "  holeS = 0.66;\n"
        "} else if (depthBarrel < thick) {\n"
        "  holeS = (PadLifted > 0.5) ? 0.16 : 0.62;\n"
        "}\n"
        "return saturate(lerp(outerS, holeS, inHole));"
    )
    s_expr = get_or_create_custom_hlsl(mat, "THTPadSpecular", spec_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT1, -460, 680)
    wire_all(s_expr)

    em_code = (
        preamble
        + "float3 em = float3(0.0, 0.0, 0.0);\n"
        "if (inHole > 0.05 && (solderCov <= 0.05 || PadLifted > 0.5)) {\n"
        "  if (bHitLead && PadLifted < 0.5) {\n"
        "    float leadAO = bLeadCap ? 1.0 : lerp(1.0, 0.42, saturate(depthLead / thick));\n"
        "    em = float3(0.62, 0.66, 0.72) * leadAO * 0.14;\n"
        "  } else if (depthBarrel < thick && PadLifted < 0.5) {\n"
        "    float zF = saturate(depthBarrel / thick);\n"
        "    float microRing = 1.0 + 0.07 * sin(depthBarrel * 280.0);\n"
        "    float ao = lerp(1.0, 0.40, pow(zF, 0.60)) * (HasLead > 0.5 ? 0.86 : 1.0);\n"
        "    em = float3(0.92, 0.44, 0.14) * microRing * ao * 0.24;\n"
        "  }\n"
        "}\n"
        "return em * inHole;"
    )
    em_expr = get_or_create_custom_hlsl(mat, "THTPadBarrelBounce", em_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT3, -460, 880)
    wire_all(em_expr)

    mel.connect_material_property(bc_expr, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(n_expr, "", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(r_expr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(m_expr, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(s_expr, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(em_expr, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log("Saved /Game/Materials/M_ThroughHolePad")
    return mat


def upsert_tht_lead_material() -> unreal.Material:
    mat = load_or_create_material("M_THTLead")
    bws.set_if_has_prop(mat, "used_with_instanced_static_meshes", True)
    mel = unreal.MaterialEditingLibrary

    bc = get_or_create_node(mat, unreal.MaterialExpressionVectorParameter, -420, -200, param_name="BaseColor")
    bc.set_editor_property("default_value", unreal.LinearColor(0.76, 0.79, 0.84, 1.0))
    mt = get_or_create_node(mat, unreal.MaterialExpressionScalarParameter, -420, -20, param_name="Metallic")
    mt.set_editor_property("default_value", 0.92)
    rg = get_or_create_node(mat, unreal.MaterialExpressionScalarParameter, -420, 80, param_name="Roughness")
    rg.set_editor_property("default_value", 0.28)
    sp = get_or_create_node(mat, unreal.MaterialExpressionScalarParameter, -420, 180, param_name="Specular")
    sp.set_editor_property("default_value", 0.68)

    mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(mt, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(rg, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log("Saved /Game/Materials/M_THTLead")
    return mat


def main() -> None:
    # Ensure updated NES ceramic disc & transistor meshes are re-imported too
    sm_disc_p5 = unreal.EditorAssetLibrary.load_asset("/Game/Meshes/NES/SM_NES_CeramicDisc_P5")
    sm_pad_cir = unreal.EditorAssetLibrary.load_asset("/Game/Meshes/Pads/SM_THT_Pad_Circle")
    sm_pad_rect = unreal.EditorAssetLibrary.load_asset("/Game/Meshes/Pads/SM_THT_Pad_Rect")
    sm_lead = unreal.EditorAssetLibrary.load_asset("/Game/Meshes/Pads/SM_THT_Lead")
    assert all([sm_disc_p5, sm_pad_cir, sm_pad_rect, sm_lead]), "Missing newly imported Phase 1.1 meshes!"

    m_solder = update_solder_joint_material()
    m_pad = upsert_through_hole_pad_material()
    m_lead = upsert_tht_lead_material()

    mi_ceramic = unreal.EditorAssetLibrary.load_asset("/Game/Materials/MI_NES_CeramicDisc")
    mi_chrome = unreal.EditorAssetLibrary.load_asset("/Game/Materials/MI_BrushedChrome")
    assert mi_ceramic and mi_chrome, "Missing MI_NES_CeramicDisc or MI_BrushedChrome"

    sm_disc_p5.set_material(0, mi_ceramic)
    sm_disc_p5.set_material(1, mi_chrome)
    sm_pad_cir.set_material(0, m_pad)
    sm_pad_rect.set_material(0, m_pad)
    sm_lead.set_material(0, m_lead)
    for sm in (sm_disc_p5, sm_pad_cir, sm_pad_rect, sm_lead):
        unreal.EditorAssetLibrary.save_loaded_asset(sm, only_if_is_dirty=False)
    log("Assigned materials on SM_NES_CeramicDisc_P5, SM_THT_Pad_Circle, SM_THT_Pad_Rect, SM_THT_Lead")

    level_sys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if not level_sys.load_level(bws.LEVEL_PATH):
        raise RuntimeError(f"Failed to load {bws.LEVEL_PATH}")

    boards = [a for a in actor_sys.get_all_level_actors() if a.get_class().get_name() == "MotherboardActor"]
    assert len(boards) == 1, f"Expected 1 MotherboardActor, got {len(boards)}"
    board = boards[0]

    for prop, val in (
        ("mesh_ceramic_disc_p5", sm_disc_p5),
        ("mesh_tht_pad_circle", sm_pad_cir),
        ("mesh_tht_pad_rect", sm_pad_rect),
        ("mesh_tht_lead", sm_lead),
        ("through_hole_pad_material", m_pad),
        ("tht_lead_material", m_lead),
        ("solder_joint_material", m_solder),
    ):
        if not bws.set_if_has_prop(board, prop, val):
            raise RuntimeError(f"Failed to set {prop} on Motherboard_Main")

    bws.refresh_actor(board)
    if not level_sys.save_current_level():
        raise RuntimeError(f"Failed to save {bws.LEVEL_PATH}")
    log("Updated and saved L_Workbench successfully! PHASE1_1_ASSETS_OK")


if __name__ == "__main__":
    main()
