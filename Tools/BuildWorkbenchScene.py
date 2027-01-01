"""
Headless UE 5.9 asset and level builder for CircuitScraper's Lviv and Tokyo workspaces.
Imports Blender 5.3 FBX meshes (/Game/Meshes/) and 2048x2048 PBR textures (/Game/Textures/),
builds textured & procedural PBR materials, and generates /Game/Maps/L_Workbench.
"""

import os
import unreal


ASSETS_ROOT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Assets")
TEXTURES_SRC_DIR = os.path.join(ASSETS_ROOT, "Textures")
NES_TEXTURES_SRC_DIR = os.path.join(ASSETS_ROOT, "Textures", "NES")
ASUS_TEXTURES_SRC_DIR = os.path.join(ASSETS_ROOT, "Textures", "ASUS")
MESHES_SRC_DIR = os.path.join(ASSETS_ROOT, "Meshes")
TOOLS_TEXTURES_SRC_DIR = os.path.join(ASSETS_ROOT, "Textures", "Tools")
TOOLS_MESHES_SRC_DIR = os.path.join(ASSETS_ROOT, "Meshes", "Tools")
NES_MESHES_SRC_DIR = os.path.join(ASSETS_ROOT, "Meshes", "NES")
ASUS_MESHES_SRC_DIR = os.path.join(ASSETS_ROOT, "Meshes", "ASUS")
PADS_MESHES_SRC_DIR = os.path.join(ASSETS_ROOT, "Meshes", "Pads")

TEXTURES_DIR = "/Game/Textures"
TOOLS_TEXTURES_DIR = "/Game/Textures/Tools"
NES_TEXTURES_DIR = "/Game/Textures/NES"
ASUS_TEXTURES_DIR = "/Game/Textures/ASUS"
MESHES_DIR = "/Game/Meshes"
TOOLS_MESHES_DIR = "/Game/Meshes/Tools"
NES_MESHES_DIR = "/Game/Meshes/NES"
ASUS_MESHES_DIR = "/Game/Meshes/ASUS"
PADS_MESHES_DIR = "/Game/Meshes/Pads"
MATERIALS_DIR = "/Game/Materials"
MAPS_DIR = "/Game/Maps"
LEVEL_PATH = f"{MAPS_DIR}/L_Workbench"

TEXTURE_FILES = [
    "T_TokyoNight",
    "T_LvivWinter",
    "T_LvivInterior",
    "T_PCB_BaseColor",
    "T_PCB_Roughness",
    "T_PCB_Metallic",
    "T_DMMFace_D",
    "T_DMMFace_R",
    "T_DMMFace_N",
    "T_PCB_Normal",
]

NES_TEXTURE_FILES = [
    "T_NES_PCB_BaseColor",
    "T_NES_PCB_Roughness",
    "T_NES_PCB_Metallic",
    "T_NES_PCB_Normal",
    "T_NES_DIP_Top",
    "T_NES_CapHealthy",
    "T_NES_CapFault",
    "T_NES_RFBox",
    "T_NES_ScorchMark",
]

MESH_FILES = [
    "SM_DMM_Body",
    "SM_DMM_Dial",
    "SM_Probe_Handle",
]

TOOLS_TEXTURE_FILES = [
    "T_Tool_CopperBraid_D",
    "T_Tool_CopperBraid_R",
    "T_Tool_CopperBraid_N",
    "T_Tool_Syringe_D",
    "T_Tool_Syringe_R",
    "T_Tool_Syringe_N",
    "T_Tool_GripRubber_D",
    "T_Tool_GripRubber_R",
    "T_Tool_GripRubber_N",
]

TOOLS_MESH_FILES = [
    "SM_Tool_Iron_Tip",
    "SM_Tool_Iron_Body",
    "SM_Tool_HotAir_Nozzle",
    "SM_Tool_HotAir_HeaterCore",
    "SM_Tool_HotAir_Body",
    "SM_Tool_HotAir_Ring",
    "SM_Tool_Pump_Nozzle",
    "SM_Tool_Pump_Body",
    "SM_Tool_Pump_Plunger",
    "SM_Tool_Wick_Tip",
    "SM_Tool_Wick_Ribbon",
    "SM_Tool_Wick_Spool",
    "SM_Tool_Wick_IronAssist",
    "SM_Tool_Flux_Needle",
    "SM_Tool_Flux_Body",
    "SM_Tool_Flux_Plunger",
    "SM_Tool_Flux_Drop",
    "SM_Tool_Tweezer_ArmL",
    "SM_Tool_Tweezer_ArmR",
]

NES_MESH_FILES = [
    "SM_NES_PCB",
    "SM_NES_DIP40",
    "SM_NES_DIP24",
    "SM_NES_DIP20",
    "SM_NES_DIP16",
    "SM_NES_DIP14",
    "SM_NES_AxialResistor",
    "SM_NES_RadialCap",
    "SM_NES_RadialCapBulged",
    "SM_NES_CeramicDisc",
    "SM_NES_CeramicDisc_P5",
    "SM_NES_TrimmerCap",
    "SM_NES_AxialDiode",
    "SM_NES_SIP5",
    "SM_NES_SIP7",
    "SM_NES_SIP13",
    "SM_NES_AxialInductor",
    "SM_NES_TransistorTO92",
    "SM_NES_CrystalHC49",
    "SM_NES_Resonator3Pin",
    "SM_NES_CartEdge72",
    "SM_NES_ExpPort48",
    "SM_NES_RFModule",
    "SM_NES_JST7",
    "SM_NES_PwrRst5",
]

ASUS_TEXTURE_FILES = [
    "T_ASUS_PCB_BaseColor",
    "T_ASUS_PCB_Roughness",
    "T_ASUS_PCB_Metallic",
    "T_ASUS_PCB_Normal",
    "T_ASUS_Heatsink",
    "T_ASUS_SolidCap",
    "T_ASUS_SolidCapFault",
    "T_ASUS_IC_Top",
    "T_ASUS_Choke",
    "T_ASUS_ScorchMark",
]

ASUS_MESH_FILES = [
    "SM_ASUS_PCB",
    "SM_ASUS_LGA1700",
    "SM_ASUS_VRM_IO_Shroud",
    "SM_ASUS_VRM_TopHeatsink",
    "SM_ASUS_PCH_Armor",
    "SM_ASUS_M2_Heatsink",
    "SM_ASUS_DDR5_Slot",
    "SM_ASUS_PCIe_SafeSlot",
    "SM_ASUS_PCIe_x1",
    "SM_ASUS_ATX24",
    "SM_ASUS_EPS8",
    "SM_ASUS_VRM_Choke",
    "SM_ASUS_DrMOS",
    "SM_ASUS_SolidCap",
    "SM_ASUS_SolidCap_Fault",
    "SM_ASUS_IC_QFP",
    "SM_ASUS_IC_SOIC8",
    "SM_ASUS_SMD_Resistor",
    "SM_ASUS_SMD_Cap",
    "SM_ASUS_SMD_Fuse",
    "SM_ASUS_CMOS_Battery",
    "SM_ASUS_SATA_Port",
    "SM_ASUS_USB_Header",
    "SM_ASUS_Crystal_SMD",
    "SM_ASUS_TestPad",
]

PADS_MESH_FILES = [
    "SM_THT_Pad_Circle",
    "SM_THT_Pad_Rect",
    "SM_THT_Lead",
]


def log(msg: str) -> None:
    unreal.log(f"[BuildWorkbenchScene] {msg}")


def ensure_dir(path: str) -> None:
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def delete_if_exists(asset_path: str) -> None:
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        unreal.EditorAssetLibrary.delete_asset(asset_path)


def get_or_create_material(name: str) -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full_path):
        mat = unreal.EditorAssetLibrary.load_asset(full_path)
        if mat is not None:
            unreal.MaterialEditingLibrary.delete_all_material_expressions(mat)
            return mat
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    return asset_tools.create_asset(name, MATERIALS_DIR, unreal.Material, unreal.MaterialFactoryNew())


def create_vector_param(mat, name: str, rgba: tuple, x: int, y: int):
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionVectorParameter, x, y
    )
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", unreal.LinearColor(*rgba))
    return node


def create_scalar_param(mat, name: str, value: float, x: int, y: int):
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionScalarParameter, x, y
    )
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", float(value))
    return node


def make_custom_hlsl(mat, desc: str, code: str, input_names: list[str], output_type, x: int, y: int):
    mel = unreal.MaterialEditingLibrary
    custom = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, x, y)
    custom.set_editor_property("output_type", output_type)
    custom.set_editor_property("description", desc)
    custom.set_editor_property("code", code)
    inputs = []
    for n in input_names:
        ci = unreal.CustomInput()
        ci.set_editor_property("input_name", n)
        inputs.append(ci)
    custom.set_editor_property("inputs", inputs)
    return custom


def create_base_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_WorkbenchBase"
    mat = get_or_create_material("M_WorkbenchBase")
    mel = unreal.MaterialEditingLibrary

    base_color = create_vector_param(mat, "BaseColor", (0.5, 0.5, 0.5, 1.0), -420, -220)
    metallic = create_scalar_param(mat, "Metallic", 0.0, -420, -20)
    specular = create_scalar_param(mat, "Specular", 0.5, -420, 90)
    roughness = create_scalar_param(mat, "Roughness", 0.5, -420, 200)
    emissive = create_vector_param(mat, "EmissiveColor", (0.0, 0.0, 0.0, 1.0), -420, 320)

    mel.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_brushed_dark_metal_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_BrushedDarkMetal"
    mat = get_or_create_material("M_BrushedDarkMetal")
    mel = unreal.MaterialEditingLibrary

    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -720, -60)
    base_color = create_vector_param(mat, "BaseColor", (0.016, 0.018, 0.022, 1.0), -420, -220)
    metallic = create_scalar_param(mat, "Metallic", 0.78, -420, -40)
    specular = create_scalar_param(mat, "Specular", 0.55, -420, 60)
    rough_base = create_scalar_param(mat, "Roughness", 0.34, -720, 120)

    custom = make_custom_hlsl(
        mat,
        "BrushedMicroStreaks",
        "float n1 = sin(WorldPos.y * 17.3 + sin(WorldPos.x * 0.45) * 2.1) * 0.5 + 0.5;\n"
        "float n2 = sin(WorldPos.y * 41.7 + WorldPos.z * 3.1) * 0.5 + 0.5;\n"
        "float streak = (n1 * 0.65 + n2 * 0.35) - 0.5;\n"
        "return clamp(BaseRoughness + streak * 0.05, 0.22, 0.58);",
        ["WorldPos", "BaseRoughness"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        -380,
        180,
    )
    mel.connect_material_expressions(world_pos, "", custom, "WorldPos")
    mel.connect_material_expressions(rough_base, "", custom, "BaseRoughness")

    mel.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_esd_mat_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_ESDMat"
    mat = get_or_create_material("M_ESDMat")
    mel = unreal.MaterialEditingLibrary

    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -720, -260)
    base_color = create_vector_param(mat, "BaseColor", (0.010, 0.012, 0.016, 1.0), -720, -100)
    grid_color = create_vector_param(mat, "GridColor", (0.18, 0.09, 0.025, 1.0), -720, 100)
    cell_size = create_scalar_param(mat, "CellSizeCm", 5.0, -720, 290)
    line_width = create_scalar_param(mat, "LineWidth", 0.016, -720, 390)

    metallic = create_scalar_param(mat, "Metallic", 0.0, -340, 120)
    specular = create_scalar_param(mat, "Specular", 0.25, -340, 220)
    roughness = create_scalar_param(mat, "Roughness", 0.78, -340, 320)

    custom = make_custom_hlsl(
        mat,
        "ESDMatGrid",
        "float2 p = frac(WorldPos.xy / max(CellSize, 0.001));\n"
        "float2 d = min(p, 1.0 - p);\n"
        "float edgeMajor = min(d.x, d.y);\n"
        "float majorMask = 1.0 - smoothstep(LineWidth * 0.55, LineWidth, edgeMajor);\n"
        "float2 pSub = frac(WorldPos.xy / max(CellSize * 0.2, 0.001));\n"
        "float2 dSub = min(pSub, 1.0 - pSub);\n"
        "float edgeSub = min(dSub.x, dSub.y);\n"
        "float subMask = (1.0 - smoothstep(LineWidth * 1.4, LineWidth * 2.4, edgeSub)) * 0.26;\n"
        "float mask = saturate(max(majorMask, subMask));\n"
        "return lerp(BaseColor, GridColor, mask);",
        ["WorldPos", "BaseColor", "GridColor", "CellSize", "LineWidth"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -360,
        -140,
    )
    mel.connect_material_expressions(world_pos, "", custom, "WorldPos")
    mel.connect_material_expressions(base_color, "", custom, "BaseColor")
    mel.connect_material_expressions(grid_color, "", custom, "GridColor")
    mel.connect_material_expressions(cell_size, "", custom, "CellSize")
    mel.connect_material_expressions(line_width, "", custom, "LineWidth")

    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_hazard_stripe_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_HazardStripe"
    mat = get_or_create_material("M_HazardStripe")
    mel = unreal.MaterialEditingLibrary

    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -720, -180)
    black_col = create_vector_param(mat, "BlackColor", (0.010, 0.011, 0.013, 1.0), -720, -20)
    amber_col = create_vector_param(mat, "AmberColor", (1.0, 0.28, 0.01, 1.0), -720, 140)
    freq = create_scalar_param(mat, "StripeFrequency", 0.22, -720, 300)

    roughness = create_scalar_param(mat, "Roughness", 0.44, -360, 180)
    metallic = create_scalar_param(mat, "Metallic", 0.12, -360, 80)

    custom = make_custom_hlsl(
        mat,
        "NervHazardStripes",
        "float s = frac((WorldPos.x + WorldPos.y + WorldPos.z) * Freq);\n"
        "float m = smoothstep(0.47, 0.50, s) - smoothstep(0.97, 1.00, s);\n"
        "return lerp(BlackColor, AmberColor, saturate(m));",
        ["WorldPos", "BlackColor", "AmberColor", "Freq"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -380,
        -120,
    )
    mel.connect_material_expressions(world_pos, "", custom, "WorldPos")
    mel.connect_material_expressions(black_col, "", custom, "BlackColor")
    mel.connect_material_expressions(amber_col, "", custom, "AmberColor")
    mel.connect_material_expressions(freq, "", custom, "Freq")

    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_eva_console_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_EvaConsole"
    mat = get_or_create_material("M_EvaConsole")
    mel = unreal.MaterialEditingLibrary

    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -740, -140)
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -740, 20)
    base_col = create_vector_param(mat, "BaseColor", (0.015, 0.008, 0.004, 1.0), -420, -220)
    roughness = create_scalar_param(mat, "Roughness", 0.16, -420, 180)

    custom = make_custom_hlsl(
        mat,
        "EvaMAGIHexConsole",
        "float2 uv = float2(WorldPos.x * 0.18, WorldPos.z * 0.18);\n"
        "// Hex-like lattice\n"
        "float2 r = float2(1.0, 1.732);\n"
        "float2 h = r * 0.5;\n"
        "float2 a = fmod(uv + 100.0, r) - h;\n"
        "float2 b = fmod(uv + 100.0 - h, r) - h;\n"
        "float2 gv = dot(a, a) < dot(b, b) ? a : b;\n"
        "float edge = max(abs(gv.x), dot(abs(gv), normalize(float2(1.0, 1.732))));\n"
        "float hexLine = smoothstep(0.42, 0.48, edge);\n"
        "float scan = 0.72 + 0.28 * sin(WorldPos.z * 9.0 + T * 3.0);\n"
        "float barBand = step(0.15, frac(WorldPos.z * 0.35 - T * 0.25)) * step(0.75, frac(WorldPos.x * 0.22));\n"
        "float3 amber = float3(1.0, 0.36, 0.02);\n"
        "float3 red = float3(1.0, 0.06, 0.03);\n"
        "float pulse = 0.75 + 0.25 * sin(T * 2.2);\n"
        "float3 col = amber * (hexLine * 1.9 * scan + 0.18) * pulse;\n"
        "col = lerp(col, red * 2.4, barBand * 0.7);\n"
        "return col;",
        ["WorldPos", "T"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -400,
        -40,
    )
    mel.connect_material_expressions(world_pos, "", custom, "WorldPos")
    mel.connect_material_expressions(time_node, "", custom, "T")

    mel.connect_material_property(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_eva_waveform_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_EvaWaveform"
    mat = get_or_create_material("M_EvaWaveform")
    mel = unreal.MaterialEditingLibrary

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -740, -140)
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -740, 20)
    base_col = create_vector_param(mat, "BaseColor", (0.008, 0.018, 0.012, 1.0), -420, -220)
    roughness = create_scalar_param(mat, "Roughness", 0.12, -420, 180)

    custom = make_custom_hlsl(
        mat,
        "EvaOscilloscopeCRT",
        "float2 p = frac(UV * float2(6.0, 4.0));\n"
        "float2 d = min(p, 1.0 - p);\n"
        "float grat = 1.0 - smoothstep(0.02, 0.055, min(d.x, d.y));\n"
        "float waveY = 0.5 + 0.24 * sin(UV.x * 16.0 - T * 4.5) + 0.09 * sin(UV.x * 38.0 + T * 7.0);\n"
        "float trace = 1.0 - smoothstep(0.018, 0.052, abs(UV.y - waveY));\n"
        "float3 green = float3(0.18, 1.0, 0.42);\n"
        "float3 amber = float3(1.0, 0.48, 0.04);\n"
        "float3 col = green * (grat * 0.42 + trace * 2.8) + amber * trace * 0.25;\n"
        "col += float3(0.02, 0.09, 0.04);\n"
        "return col;",
        ["UV", "T"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -400,
        -40,
    )
    mel.connect_material_expressions(uv_node, "", custom, "UV")
    mel.connect_material_expressions(time_node, "", custom, "T")

    mel.connect_material_property(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def _import_tex_batch(src_dir: str, dst_dir: str, names: list) -> dict:
    ensure_dir(dst_dir)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    imported = {}
    for name in names:
        src = os.path.join(src_dir, f"{name}.png")
        if not os.path.exists(src):
            raise FileNotFoundError(f"Missing texture source: {src}")
        task = unreal.AssetImportTask()
        task.filename = src
        task.destination_path = dst_dir
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        asset_tools.import_asset_tasks([task])

        tex_path = f"{dst_dir}/{name}"
        tex = unreal.EditorAssetLibrary.load_asset(tex_path)
        if not tex:
            raise RuntimeError(f"Failed to import texture: {tex_path}")

        if name.endswith("_Normal") or name.endswith("_N"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
            tex.set_editor_property("flip_green_channel", False)
        elif name.endswith("_Roughness") or name.endswith("_R") or name.endswith("_Metallic"):
            tex.set_editor_property("srgb", False)
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        else:
            tex.set_editor_property("srgb", True)

        tex.set_editor_property("never_stream", True)
        unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False)
        imported[name] = tex
        log(f"Imported texture: {tex_path}")
    return imported


def import_textures() -> dict:
    out = {}
    out.update(_import_tex_batch(TEXTURES_SRC_DIR, TEXTURES_DIR, TEXTURE_FILES))
    out.update(_import_tex_batch(TOOLS_TEXTURES_SRC_DIR, TOOLS_TEXTURES_DIR, TOOLS_TEXTURE_FILES))
    out.update(_import_tex_batch(NES_TEXTURES_SRC_DIR, NES_TEXTURES_DIR, NES_TEXTURE_FILES))
    out.update(_import_tex_batch(ASUS_TEXTURES_SRC_DIR, ASUS_TEXTURES_DIR, ASUS_TEXTURE_FILES))
    return out


def _import_mesh_batch(src_dir: str, dst_dir: str, names: list, uniform_scale: float = 1.0) -> dict:
    ensure_dir(dst_dir)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    imported = {}
    for name in names:
        src = os.path.join(src_dir, f"{name}.fbx")
        if not os.path.exists(src):
            raise FileNotFoundError(f"Missing FBX source: {src}")

        options = unreal.FbxImportUI()
        options.import_mesh = True
        options.import_textures = False
        options.import_materials = False
        options.import_as_skeletal = False
        options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        sm_data = options.static_mesh_import_data
        sm_data.combine_meshes = True
        sm_data.auto_generate_collision = True
        sm_data.convert_scene = True
        sm_data.force_front_x_axis = False
        sm_data.import_uniform_scale = uniform_scale

        task = unreal.AssetImportTask()
        task.filename = src
        task.destination_path = dst_dir
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        task.options = options
        asset_tools.import_asset_tasks([task])

        mesh_path = f"{dst_dir}/{name}"
        mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
        if not mesh:
            raise RuntimeError(f"Failed to import mesh: {mesh_path}")
        imported[name] = mesh
        log(f"Imported mesh: {mesh_path}")
    return imported


def import_meshes() -> dict:
    imported = {}
    imported.update(_import_mesh_batch(MESHES_SRC_DIR, MESHES_DIR, MESH_FILES, 1.0))
    imported.update(_import_mesh_batch(TOOLS_MESHES_SRC_DIR, TOOLS_MESHES_DIR, TOOLS_MESH_FILES, 1.0))
    # GenerateNESBlenderAssets.py / GenerateASUSBlenderAssets.py export Blender meters (FBX_SCALE_ALL), so 0.01 brings 1 unit back to 1 cm!
    imported.update(_import_mesh_batch(NES_MESHES_SRC_DIR, NES_MESHES_DIR, NES_MESH_FILES, 0.01))
    imported.update(_import_mesh_batch(ASUS_MESHES_SRC_DIR, ASUS_MESHES_DIR, ASUS_MESH_FILES, 0.01))
    imported.update(_import_mesh_batch(PADS_MESHES_SRC_DIR, PADS_MESHES_DIR, PADS_MESH_FILES, 0.01))

    pad_cir_b = imported["SM_THT_Pad_Circle"].get_bounds()
    log(f"SM_THT_Pad_Circle extent: ({float(pad_cir_b.box_extent.x):.3f}, {float(pad_cir_b.box_extent.y):.3f}, {float(pad_cir_b.box_extent.z):.3f}) cm")
    if abs(float(pad_cir_b.box_extent.x) - 1.0) > 0.08:
        raise AssertionError(f"Unexpected SM_THT_Pad_Circle X extent ({float(pad_cir_b.box_extent.x):.3f} cm); expected ~1.0 cm!")

    pad_rect_b = imported["SM_THT_Pad_Rect"].get_bounds()
    log(f"SM_THT_Pad_Rect extent: ({float(pad_rect_b.box_extent.x):.3f}, {float(pad_rect_b.box_extent.y):.3f}, {float(pad_rect_b.box_extent.z):.3f}) cm")
    if abs(float(pad_rect_b.box_extent.x) - 1.0) > 0.08:
        raise AssertionError(f"Unexpected SM_THT_Pad_Rect X extent ({float(pad_rect_b.box_extent.x):.3f} cm); expected ~1.0 cm!")

    lead_b = imported["SM_THT_Lead"].get_bounds()
    log(f"SM_THT_Lead extent: ({float(lead_b.box_extent.x):.3f}, {float(lead_b.box_extent.y):.3f}, {float(lead_b.box_extent.z):.3f}) cm")
    if abs(float(lead_b.box_extent.z) - 0.5) > 0.08:
        raise AssertionError(f"Unexpected SM_THT_Lead Z extent ({float(lead_b.box_extent.z):.3f} cm); expected ~0.5 cm!")

    iron_b = imported["SM_Tool_Iron_Body"].get_bounds()
    log(f"SM_Tool_Iron_Body extent: ({float(iron_b.box_extent.x):.3f}, {float(iron_b.box_extent.y):.3f}, {float(iron_b.box_extent.z):.3f}) cm")
    if abs(float(iron_b.box_extent.z) - 7.1) > 1.0:
        raise AssertionError(f"Unexpected SM_Tool_Iron_Body Z extent ({float(iron_b.box_extent.z):.3f} cm); expected ~7.1 cm!")

    pump_b = imported["SM_Tool_Pump_Body"].get_bounds()
    log(f"SM_Tool_Pump_Body extent: ({float(pump_b.box_extent.x):.3f}, {float(pump_b.box_extent.y):.3f}, {float(pump_b.box_extent.z):.3f}) cm")
    if abs(float(pump_b.box_extent.z) - 5.0) > 1.0:
        raise AssertionError(f"Unexpected SM_Tool_Pump_Body Z extent ({float(pump_b.box_extent.z):.3f} cm); expected ~5.0 cm!")

    dmm_b = imported["SM_DMM_Body"].get_bounds()
    log(f"SM_DMM_Body extent: ({float(dmm_b.box_extent.x):.3f}, {float(dmm_b.box_extent.y):.3f}, {float(dmm_b.box_extent.z):.3f}) cm")
    if abs(float(dmm_b.box_extent.x) - 5.9) > 1.0:
        raise AssertionError(f"Unexpected SM_DMM_Body X extent ({float(dmm_b.box_extent.x):.3f} cm); expected ~5.9 cm!")

    pcb_bounds = imported["SM_NES_PCB"].get_bounds()
    ext_x = float(pcb_bounds.box_extent.x)
    ext_y = float(pcb_bounds.box_extent.y)
    log(f"SM_NES_PCB extent: ({ext_x:.3f}, {ext_y:.3f}, {float(pcb_bounds.box_extent.z):.3f}) cm")
    if abs(ext_x - 12.265) > 0.6:
        raise AssertionError(f"Unexpected SM_NES_PCB X extent ({ext_x:.3f} cm); expected ~12.26 cm!")

    asus_bounds = imported["SM_ASUS_PCB"].get_bounds()
    ax = float(asus_bounds.box_extent.x)
    ay = float(asus_bounds.box_extent.y)
    log(f"SM_ASUS_PCB extent: ({ax:.3f}, {ay:.3f}, {float(asus_bounds.box_extent.z):.3f}) cm")
    if abs(ax - 15.0) > 0.6:
        raise AssertionError(f"Unexpected SM_ASUS_PCB X extent ({ax:.3f} cm); expected ~15.0 cm!")
    return imported


def create_axial_resistor_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_AxialResistor"
    mat = get_or_create_material("M_AxialResistor")
    mel = unreal.MaterialEditingLibrary

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -920, -180)
    body_col = create_vector_param(mat, "BodyColor", (0.72, 0.52, 0.30, 1.0), -920, -40)
    b1 = create_vector_param(mat, "Band1Color", (0.28, 0.11, 0.03, 1.0), -920, 100)
    b2 = create_vector_param(mat, "Band2Color", (0.02, 0.02, 0.02, 1.0), -920, 240)
    b3 = create_vector_param(mat, "Band3Color", (0.78, 0.04, 0.03, 1.0), -920, 380)
    b4 = create_vector_param(mat, "Band4Color", (0.80, 0.62, 0.18, 1.0), -920, 520)

    custom = make_custom_hlsl(
        mat,
        "EIAResistorBands",
        "float u = UV.x;\n"
        "float3 col = Body;\n"
        "if (u > 0.15 && u < 0.25) col = B1;\n"
        "else if (u > 0.31 && u < 0.41) col = B2;\n"
        "else if (u > 0.47 && u < 0.57) col = B3;\n"
        "else if (u > 0.74 && u < 0.84) col = B4;\n"
        "return col;",
        ["UV", "Body", "B1", "B2", "B3", "B4"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -460,
        120,
    )
    mel.connect_material_expressions(uv_node, "", custom, "UV")
    mel.connect_material_expressions(body_col, "", custom, "Body")
    mel.connect_material_expressions(b1, "", custom, "B1")
    mel.connect_material_expressions(b2, "", custom, "B2")
    mel.connect_material_expressions(b3, "", custom, "B3")
    mel.connect_material_expressions(b4, "", custom, "B4")

    roughness = create_scalar_param(mat, "Roughness", 0.36, -420, 340)
    metallic = create_scalar_param(mat, "Metallic", 0.06, -420, 440)
    specular = create_scalar_param(mat, "Specular", 0.45, -420, 540)

    mel.connect_material_property(custom, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_tex_param(mat, name: str, default_tex, sampler_type, x: int, y: int):
    node = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y
    )
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("texture", default_tex)
    node.set_editor_property("sampler_type", sampler_type)
    return node


def create_textured_pbr_material(textures: dict) -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_TexturedPBR"
    mat = get_or_create_material("M_TexturedPBR")
    mel = unreal.MaterialEditingLibrary

    # Optional V-flip compensates for Blender right-handed Y -> UE left-handed -Y FBX import.
    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -1180, 120)
    flip_v = create_scalar_param(mat, "FlipV", 1.0, -1180, 260)
    uv_fixed = make_custom_hlsl(
        mat,
        "OptionalFlipV",
        "return float2(UV.x, lerp(UV.y, 1.0 - UV.y, saturate(FlipV)));",
        ["UV", "FlipV"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        -960,
        160,
    )
    mel.connect_material_expressions(uv_node, "", uv_fixed, "UV")
    mel.connect_material_expressions(flip_v, "", uv_fixed, "FlipV")

    bc_tex = create_tex_param(mat, "BaseColorTex", textures["T_PCB_BaseColor"], unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, -700, -320)
    mel.connect_material_expressions(uv_fixed, "", bc_tex, "UVs")
    bc_tint = create_vector_param(mat, "BaseColorTint", (1.0, 1.0, 1.0, 1.0), -700, -140)
    bc_mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -340, -240)
    mel.connect_material_expressions(bc_tex, "RGB", bc_mul, "A")
    mel.connect_material_expressions(bc_tint, "", bc_mul, "B")

    r_tex = create_tex_param(mat, "RoughnessTex", textures["T_PCB_Roughness"], unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -700, 40)
    mel.connect_material_expressions(uv_fixed, "", r_tex, "UVs")
    r_mult = create_scalar_param(mat, "RoughnessMult", 1.0, -700, 210)
    r_mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -340, 80)
    mel.connect_material_expressions(r_tex, "R", r_mul, "A")
    mel.connect_material_expressions(r_mult, "", r_mul, "B")

    m_tex = create_tex_param(mat, "MetallicTex", textures["T_PCB_Metallic"], unreal.MaterialSamplerType.SAMPLERTYPE_MASKS, -700, 320)
    mel.connect_material_expressions(uv_fixed, "", m_tex, "UVs")
    m_mult = create_scalar_param(mat, "MetallicMult", 1.0, -700, 490)
    m_mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -340, 360)
    mel.connect_material_expressions(m_tex, "R", m_mul, "A")
    mel.connect_material_expressions(m_mult, "", m_mul, "B")

    n_tex = create_tex_param(mat, "NormalTex", textures["T_PCB_Normal"], unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, -700, 620)
    mel.connect_material_expressions(uv_fixed, "", n_tex, "UVs")
    n_fixed = make_custom_hlsl(
        mat,
        "NormalFlipG",
        "return float3(N.x, lerp(N.y, -N.y, saturate(FlipV)), N.z);",
        ["N", "FlipV"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -340,
        620,
    )
    mel.connect_material_expressions(n_tex, "RGB", n_fixed, "N")
    mel.connect_material_expressions(flip_v, "", n_fixed, "FlipV")
    specular = create_scalar_param(mat, "Specular", 0.5, -340, 520)

    mel.connect_material_property(bc_mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(r_mul, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(m_mul, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(n_fixed, "", unreal.MaterialProperty.MP_NORMAL)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_textured_albedo_material(textures: dict) -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_TexturedAlbedo"
    mat = get_or_create_material("M_TexturedAlbedo")
    mel = unreal.MaterialEditingLibrary

    bc_tex = create_tex_param(mat, "BaseColorTex", textures["T_NES_DIP_Top"], unreal.MaterialSamplerType.SAMPLERTYPE_COLOR, -700, -240)
    bc_tint = create_vector_param(mat, "BaseColorTint", (1.0, 1.0, 1.0, 1.0), -700, -60)
    bc_mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -340, -160)
    mel.connect_material_expressions(bc_tex, "RGB", bc_mul, "A")
    mel.connect_material_expressions(bc_tint, "", bc_mul, "B")

    metallic = create_scalar_param(mat, "Metallic", 0.0, -340, 20)
    specular = create_scalar_param(mat, "Specular", 0.5, -340, 120)
    roughness = create_scalar_param(mat, "Roughness", 0.5, -340, 220)

    mel.connect_material_property(bc_mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_material_instance(
    name: str,
    parent: unreal.MaterialInterface,
    vectors: dict | None = None,
    scalars: dict | None = None,
    textures: dict | None = None,
) -> unreal.MaterialInstanceConstant:
    full_path = f"{MATERIALS_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full_path):
        mi = unreal.EditorAssetLibrary.load_asset(full_path)
    else:
        asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
        mi = asset_tools.create_asset(
            name,
            MATERIALS_DIR,
            unreal.MaterialInstanceConstant,
            unreal.MaterialInstanceConstantFactoryNew(),
        )
    mel = unreal.MaterialEditingLibrary
    mel.set_material_instance_parent(mi, parent)

    if vectors:
        for param_name, rgba in vectors.items():
            mel.set_material_instance_vector_parameter_value(mi, param_name, unreal.LinearColor(*rgba))
    if scalars:
        for param_name, val in scalars.items():
            mel.set_material_instance_scalar_parameter_value(mi, param_name, float(val))
    if textures:
        for param_name, tex in textures.items():
            mel.set_material_instance_texture_parameter_value(mi, param_name, tex)

    mel.update_material_instance(mi)
    unreal.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False)
    log(f"Created material instance: {full_path}")
    return mi


def create_burn_scorch_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_BurnScorch"
    mat = get_or_create_material("M_BurnScorch")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    mel = unreal.MaterialEditingLibrary

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -920, -160)
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -920, 0)
    burn_int = create_scalar_param(mat, "BurnIntensity", 1.0, -920, 120)
    ember_glow = create_scalar_param(mat, "EmberGlow", 1.0, -920, 220)

    col_node = make_custom_hlsl(
        mat,
        "OrganicScorchColor",
        "float2 p = UV - float2(0.5, 0.5);\n"
        "float ang = atan2(p.y, p.x);\n"
        "float jitter = 0.09 * sin(ang * 5.0 + 1.2) + 0.05 * sin(ang * 11.0 - 0.7) + 0.03 * cos(ang * 17.0);\n"
        "float d = length(p) * 2.0 + jitter;\n"
        "float3 soot = float3(0.012, 0.008, 0.006);\n"
        "float3 charBrown = float3(0.095, 0.036, 0.012);\n"
        "float3 ashRing = float3(0.055, 0.044, 0.036);\n"
        "float t1 = smoothstep(0.20, 0.54, d);\n"
        "float t2 = smoothstep(0.50, 0.88, d);\n"
        "return lerp(lerp(soot, charBrown, t1), ashRing, t2);",
        ["UV"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -480,
        -220,
    )
    mel.connect_material_expressions(uv_node, "", col_node, "UV")

    op_node = make_custom_hlsl(
        mat,
        "OrganicScorchAlpha",
        "float2 p = UV - float2(0.5, 0.5);\n"
        "float ang = atan2(p.y, p.x);\n"
        "float jitter = 0.09 * sin(ang * 5.0 + 1.2) + 0.05 * sin(ang * 11.0 - 0.7) + 0.03 * cos(ang * 17.0);\n"
        "float d = length(p) * 2.0 + jitter;\n"
        "float edgeFade = 1.0 - smoothstep(0.52, 0.96, length(p) * 2.0);\n"
        "float halo = 1.0 - smoothstep(0.26, 0.95, d);\n"
        "return saturate(halo * edgeFade * BurnIntensity * 0.96);",
        ["UV", "BurnIntensity"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        -480,
        -20,
    )
    mel.connect_material_expressions(uv_node, "", op_node, "UV")
    mel.connect_material_expressions(burn_int, "", op_node, "BurnIntensity")

    em_node = make_custom_hlsl(
        mat,
        "OrganicScorchEmber",
        "float2 p = UV - float2(0.5, 0.5);\n"
        "float ang = atan2(p.y, p.x);\n"
        "float d = length(p) * 2.0 + 0.06 * sin(ang * 6.0 + 0.8) + 0.03 * cos(ang * 13.0 - T * 1.4);\n"
        "float flicker = 0.70 + 0.30 * sin(T * 6.8 + ang * 2.0);\n"
        "float core = smoothstep(0.36, 0.08, d) * flicker;\n"
        "float edgeRing = smoothstep(0.54, 0.34, d) * smoothstep(0.18, 0.32, d) * 0.45;\n"
        "float mask = saturate(core + edgeRing) * saturate(EmberGlow);\n"
        "return float3(5.2, 1.05, 0.08) * mask;",
        ["UV", "EmberGlow", "T"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -480,
        180,
    )
    mel.connect_material_expressions(uv_node, "", em_node, "UV")
    mel.connect_material_expressions(ember_glow, "", em_node, "EmberGlow")
    mel.connect_material_expressions(time_node, "", em_node, "T")

    roughness = create_scalar_param(mat, "Roughness", 0.95, -480, 360)

    mel.connect_material_property(col_node, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(op_node, "", unreal.MaterialProperty.MP_OPACITY)
    mel.connect_material_property(em_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_burn_smoke_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_BurnSmoke"
    mat = get_or_create_material("M_BurnSmoke")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    mel = unreal.MaterialEditingLibrary

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -920, -140)
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -920, 20)
    opacity_param = create_scalar_param(mat, "Opacity", 0.35, -920, 140)

    col_node = create_vector_param(mat, "SmokeColor", (0.12, 0.11, 0.10, 1.0), -480, -220)
    op_node = make_custom_hlsl(
        mat,
        "WispySmokeAlpha",
        "float2 p = UV - float2(0.5, 0.5);\n"
        "float d = length(p) * 2.0;\n"
        "float wisp = 0.72 + 0.28 * sin(p.x * 13.0 + T * 1.8) * cos(p.y * 11.0 - T * 1.3);\n"
        "float soft = pow(saturate(1.0 - d), 1.8);\n"
        "return saturate(soft * wisp * Opacity);",
        ["UV", "Opacity", "T"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        -480,
        -20,
    )
    mel.connect_material_expressions(uv_node, "", op_node, "UV")
    mel.connect_material_expressions(opacity_param, "", op_node, "Opacity")
    mel.connect_material_expressions(time_node, "", op_node, "T")

    roughness = create_scalar_param(mat, "Roughness", 0.96, -480, 160)

    mel.connect_material_property(col_node, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(op_node, "", unreal.MaterialProperty.MP_OPACITY)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_burn_spark_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_BurnSpark"
    mat = get_or_create_material("M_BurnSpark")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    mel = unreal.MaterialEditingLibrary

    boost = create_scalar_param(mat, "EmissiveBoost", 1.2, -720, 0)
    em_node = make_custom_hlsl(
        mat,
        "SparkHotEmissive",
        "return float3(18.0, 6.5, 0.9) * max(Boost, 0.0);",
        ["Boost"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -420,
        0,
    )
    mel.connect_material_expressions(boost, "", em_node, "Boost")
    mel.connect_material_property(em_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_charred_component_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_CharredComponent"
    mat = get_or_create_material("M_CharredComponent")
    mel = unreal.MaterialEditingLibrary

    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -920, -180)
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -920, -20)
    burn_int = create_scalar_param(mat, "BurnIntensity", 1.0, -920, 120)
    ember_glow = create_scalar_param(mat, "EmberGlow", 1.0, -920, 220)

    col_node = make_custom_hlsl(
        mat,
        "CharredBlisterAlbedo",
        "float3 wp = WorldPos;\n"
        "float w1 = sin(wp.x * 11.3 + sin(wp.y * 7.7) * 2.4 + wp.z * 6.1);\n"
        "float w2 = cos(wp.y * 17.9 - sin(wp.x * 13.1 + wp.z * 9.4) * 1.8);\n"
        "float w3 = sin((wp.x + wp.y) * 29.3 + wp.z * 19.7);\n"
        "float blotch = saturate((w1 * 0.45 + w2 * 0.35 + w3 * 0.20) * 0.5 + 0.5);\n"
        "float3 darkChar = float3(0.015, 0.011, 0.009);\n"
        "float3 burntBrown = float3(0.088, 0.034, 0.014);\n"
        "float3 ashEdge = float3(0.048, 0.040, 0.034);\n"
        "float3 baseC = lerp(burntBrown, darkChar, smoothstep(0.25, 0.72, blotch));\n"
        "return lerp(baseC, ashEdge, smoothstep(0.75, 0.96, blotch) * 0.45);",
        ["WorldPos", "BurnIntensity"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -480,
        -160,
    )
    mel.connect_material_expressions(world_pos, "", col_node, "WorldPos")
    mel.connect_material_expressions(burn_int, "", col_node, "BurnIntensity")

    em_node = make_custom_hlsl(
        mat,
        "CharredEmberCracks",
        "// Domain-warped organic soot glow near lower heat zone (no uniform polka dots!)\n"
        "float3 wp = WorldPos;\n"
        "float wx = wp.x + 0.14 * sin(wp.y * 11.7 + wp.z * 9.3);\n"
        "float wy = wp.y + 0.14 * cos(wp.x * 13.1 - wp.z * 7.9);\n"
        "float seam = abs(sin(wx * 8.5 + wy * 5.2 + sin(wp.z * 6.4) * 1.9));\n"
        "float crack = pow(saturate(1.0 - seam * 3.8), 2.8);\n"
        "float heatBand = saturate(1.0 - smoothstep(0.32, 0.85, wp.z));\n"
        "float pulse = 0.65 + 0.35 * sin(T * 5.2 + wx * 3.1);\n"
        "return float3(4.2, 0.82, 0.06) * crack * heatBand * pulse * saturate(EmberGlow);",
        ["WorldPos", "EmberGlow", "T"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -480,
        60,
    )
    mel.connect_material_expressions(world_pos, "", em_node, "WorldPos")
    mel.connect_material_expressions(ember_glow, "", em_node, "EmberGlow")
    mel.connect_material_expressions(time_node, "", em_node, "T")

    roughness = create_scalar_param(mat, "Roughness", 0.94, -480, 260)
    metallic = create_scalar_param(mat, "Metallic", 0.02, -480, 360)

    mel.connect_material_property(col_node, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(em_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_solder_joint_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_SolderJoint"
    mat = get_or_create_material("M_SolderJoint")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("opacity_mask_clip_value", 0.3333)
    mel = unreal.MaterialEditingLibrary

    vnorm_node = mel.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS, -1100, -260)
    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1100, -100)
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -1100, 60)

    melt_frac = create_scalar_param(mat, "MeltFraction", 0.0, -1100, 200)
    temp_norm = create_scalar_param(mat, "TemperatureNorm", 0.0, -1100, 300)
    solder_amt = create_scalar_param(mat, "SolderAmount", 1.0, -1100, 400)
    flux_amt = create_scalar_param(mat, "FluxAmount", 0.0, -1100, 500)
    oxidation = create_scalar_param(mat, "Oxidation", 0.15, -1100, 600)
    pad_lifted = create_scalar_param(mat, "PadLifted", 0.0, -1100, 700)
    is_lead_free = create_scalar_param(mat, "IsLeadFree", 0.0, -1100, 800)
    hl_strength = create_scalar_param(mat, "HighlightStrength", 0.0, -1100, 900)
    is_tht = create_scalar_param(mat, "IsThroughHole", 0.0, -1100, 1000)

    albedo_node = make_custom_hlsl(
        mat,
        "SolderMeniscusAlbedo",
        "float nz = saturate(abs(VNorm.z));\n"
        "float r = sqrt(max(0.0, 1.0 - nz * nz));\n"
        "float3 fr4 = float3(0.11, 0.08, 0.045);\n"
        "float3 scorchedRim = float3(0.28, 0.12, 0.05);\n"
        "float liftMask = smoothstep(0.58, 0.86, r);\n"
        "float3 liftedCol = lerp(fr4, scorchedRim, liftMask);\n"
        "float3 copper = float3(0.80, 0.54, 0.24);\n"
        "float3 holeDark = float3(0.015, 0.016, 0.020);\n"
        "float holeMask = smoothstep(0.28, 0.12, r);\n"
        "float3 barePadCol = lerp(copper, holeDark, holeMask);\n"
        "float3 solidBase = lerp(float3(0.52, 0.54, 0.58), float3(0.42, 0.44, 0.48), saturate(IsLeadFree * 0.45 + Oxidation * 0.55));\n"
        "float shimmer = 0.04 * sin(WorldPos.x * 48.0 + T * 10.5) * cos(WorldPos.y * 48.0 - T * 9.0) * saturate(MeltFraction);\n"
        "float3 liquidCol = float3(0.96, 0.98, 1.00) + float3(shimmer, shimmer, shimmer);\n"
        "float3 alloyCol = lerp(solidBase, liquidCol, saturate(MeltFraction));\n"
        "float solderCoverage = smoothstep(0.12, 0.30, SolderAmount);\n"
        "float3 activeCol = lerp(barePadCol, alloyCol, solderCoverage);\n"
        "if (SolderAmount <= 0.14) activeCol = barePadCol;\n"
        "return lerp(activeCol, liftedCol, saturate(PadLifted));",
        ["VNorm", "WorldPos", "T", "MeltFraction", "SolderAmount", "Oxidation", "PadLifted", "IsLeadFree"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -520,
        -220,
    )
    mel.connect_material_expressions(vnorm_node, "", albedo_node, "VNorm")
    mel.connect_material_expressions(world_pos, "", albedo_node, "WorldPos")
    mel.connect_material_expressions(time_node, "", albedo_node, "T")
    mel.connect_material_expressions(melt_frac, "", albedo_node, "MeltFraction")
    mel.connect_material_expressions(solder_amt, "", albedo_node, "SolderAmount")
    mel.connect_material_expressions(oxidation, "", albedo_node, "Oxidation")
    mel.connect_material_expressions(pad_lifted, "", albedo_node, "PadLifted")
    mel.connect_material_expressions(is_lead_free, "", albedo_node, "IsLeadFree")

    rough_node = make_custom_hlsl(
        mat,
        "SolderMeniscusRoughness",
        "float solidR = lerp(0.32 + Oxidation * 0.32, 0.40 + Oxidation * 0.28, saturate(IsLeadFree));\n"
        "float alloyR = lerp(solidR, 0.10, saturate(MeltFraction));\n"
        "float baseR = lerp(0.28, alloyR, smoothstep(0.12, 0.28, SolderAmount));\n"
        "return saturate(lerp(baseR, 0.88, saturate(PadLifted)));",
        ["MeltFraction", "SolderAmount", "Oxidation", "PadLifted", "IsLeadFree"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        -520,
        60,
    )
    mel.connect_material_expressions(melt_frac, "", rough_node, "MeltFraction")
    mel.connect_material_expressions(solder_amt, "", rough_node, "SolderAmount")
    mel.connect_material_expressions(oxidation, "", rough_node, "Oxidation")
    mel.connect_material_expressions(pad_lifted, "", rough_node, "PadLifted")
    mel.connect_material_expressions(is_lead_free, "", rough_node, "IsLeadFree")

    metal_node = make_custom_hlsl(
        mat,
        "SolderMeniscusMetallic",
        "float m = lerp(0.98, 1.0, saturate(MeltFraction));\n"
        "return saturate(lerp(m, 0.06, saturate(PadLifted)));",
        ["MeltFraction", "PadLifted"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        -520,
        240,
    )
    mel.connect_material_expressions(melt_frac, "", metal_node, "MeltFraction")
    mel.connect_material_expressions(pad_lifted, "", metal_node, "PadLifted")

    norm_node = make_custom_hlsl(
        mat,
        "SolderMeniscusNormal",
        "float m = saturate(MeltFraction);\n"
        "float nx = 0.0;\n"
        "float ny = 0.0;\n"
        "if (m > 0.05) {\n"
        "  float w1 = sin(WorldPos.x * 55.0 + T * 11.0);\n"
        "  float w2 = cos(WorldPos.y * 55.0 - T * 9.5);\n"
        "  float w3 = sin((WorldPos.x + WorldPos.y) * 39.0 + T * 13.0);\n"
        "  nx += (w1 * 0.55 + w3 * 0.45) * 0.18 * m;\n"
        "  ny += (w2 * 0.55 - w3 * 0.45) * 0.18 * m;\n"
        "}\n"
        "float grainMask = saturate(Oxidation * (1.0 - m));\n"
        "if (grainMask > 0.2) {\n"
        "  float gx = sin(WorldPos.x * 185.0 + WorldPos.y * 93.0) * cos(WorldPos.y * 147.0);\n"
        "  float gy = cos(WorldPos.y * 179.0 - WorldPos.x * 101.0) * sin(WorldPos.x * 151.0);\n"
        "  nx += gx * 0.24 * grainMask;\n"
        "  ny += gy * 0.24 * grainMask;\n"
        "}\n"
        "return normalize(float3(nx, ny, 1.0));",
        ["WorldPos", "T", "MeltFraction", "Oxidation"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -520,
        400,
    )
    mel.connect_material_expressions(world_pos, "", norm_node, "WorldPos")
    mel.connect_material_expressions(time_node, "", norm_node, "T")
    mel.connect_material_expressions(melt_frac, "", norm_node, "MeltFraction")
    mel.connect_material_expressions(oxidation, "", norm_node, "Oxidation")

    em_node = make_custom_hlsl(
        mat,
        "SolderMeniscusEmissive",
        "float nz = saturate(abs(VNorm.z));\n"
        "float r = sqrt(max(0.0, 1.0 - nz * nz));\n"
        "float m = saturate(MeltFraction);\n"
        "float hasSolder = smoothstep(0.12, 0.30, SolderAmount);\n"
        "float shimmer = 0.85 + 0.15 * sin(WorldPos.x * 50.0 + T * 12.0) * cos(WorldPos.y * 50.0 - T * 10.0);\n"
        "float3 liquidSheen = lerp(float3(0.34, 0.38, 0.44), float3(0.92, 0.96, 1.05), pow(r, 1.5)) * m * hasSolder * shimmer;\n"
        "float heatCue = smoothstep(0.15, 0.55, saturate(TemperatureNorm)) * (1.0 - m) * hasSolder;\n"
        "float3 em = liquidSheen + float3(0.45, 0.18, 0.03) * heatCue;\n"
        "float rim = smoothstep(0.55, 0.92, r);\n"
        "em += float3(0.10, 0.48, 0.68) * saturate(HighlightStrength) * rim * (1.0 - m);\n"
        "float overheat = smoothstep(0.86, 1.0, saturate(TemperatureNorm));\n"
        "em += float3(1.15, 0.18, 0.04) * overheat * (0.65 + 0.35 * sin(T * 8.0));\n"
        "float fluxGlint = saturate(FluxAmount) * 0.08 * smoothstep(0.45, 0.85, r);\n"
        "em += float3(0.55, 0.28, 0.04) * fluxGlint;\n"
        "float liftPulse = 0.55 + 0.45 * sin(T * 4.5);\n"
        "em = lerp(em, float3(0.95, 0.10, 0.05) * liftPulse * (0.35 + 0.65 * rim), saturate(PadLifted));\n"
        "return em;",
        ["VNorm", "WorldPos", "T", "MeltFraction", "TemperatureNorm", "SolderAmount", "FluxAmount", "PadLifted", "HighlightStrength"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -520,
        620,
    )
    mel.connect_material_expressions(vnorm_node, "", em_node, "VNorm")
    mel.connect_material_expressions(world_pos, "", em_node, "WorldPos")
    mel.connect_material_expressions(time_node, "", em_node, "T")
    mel.connect_material_expressions(melt_frac, "", em_node, "MeltFraction")
    mel.connect_material_expressions(temp_norm, "", em_node, "TemperatureNorm")
    mel.connect_material_expressions(solder_amt, "", em_node, "SolderAmount")
    mel.connect_material_expressions(flux_amt, "", em_node, "FluxAmount")
    mel.connect_material_expressions(pad_lifted, "", em_node, "PadLifted")
    mel.connect_material_expressions(hl_strength, "", em_node, "HighlightStrength")

    mask_node = make_custom_hlsl(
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

    specular = create_scalar_param(mat, "Specular", 0.85, -520, 860)

    mel.connect_material_property(albedo_node, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(rough_node, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(metal_node, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(norm_node, "", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(em_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(mask_node, "", unreal.MaterialProperty.MP_OPACITY_MASK)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_through_hole_pad_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_ThroughHolePad"
    mat = get_or_create_material("M_ThroughHolePad")
    set_if_has_prop(mat, "used_with_instanced_static_meshes", True)
    mel = unreal.MaterialEditingLibrary

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -1380, -340)
    cam_vec_ws = mel.create_material_expression(mat, unreal.MaterialExpressionCameraVectorWS, -1380, -200)
    vts_node = mel.create_material_expression(mat, unreal.MaterialExpressionTransform, -1160, -200)
    set_if_has_prop(vts_node, "transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
    set_if_has_prop(vts_node, "transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    mel.connect_material_expressions(cam_vec_ws, "", vts_node, "")

    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1380, -60)
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -1380, 60)

    def make_custom_data(idx: int, default_val: float, y: int):
        node = mel.create_material_expression(mat, unreal.MaterialExpressionPerInstanceCustomData, -1380, y)
        set_if_has_prop(node, "data_index", idx)
        set_if_has_prop(node, "const_default_value", float(default_val))
        return node

    cd_solder = make_custom_data(0, 1.0, 180)
    cd_has_lead = make_custom_data(1, 1.0, 260)
    cd_is_via = make_custom_data(2, 0.0, 340)
    cd_lifted = make_custom_data(3, 0.0, 420)
    cd_rx = make_custom_data(4, 0.05, 500)
    cd_ry = make_custom_data(5, 0.05, 580)
    cd_thick = make_custom_data(6, 0.20, 660)
    cd_style = make_custom_data(7, 0.0, 740)
    cd_melt = make_custom_data(8, 0.0, 820)
    cd_ox = make_custom_data(9, 0.14, 900)

    # Analytical ray-cylinder intersection inside the flat drill opening (r <= 0.50 in pad UV).
    # Shared preamble keeps BaseColor, Normal, Roughness, Metallic, and Specular 100% consistent.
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
    bc_expr = make_custom_hlsl(mat, "THTPadBaseColor", base_color_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT3, -460, -280)
    wire_all(bc_expr)

    normal_code = (
        preamble
        + "float3 nOut = float3(0.0, 0.0, 1.0);\n"
        "if (inHole > 0.05) {\n"
        "  float3 nHole = float3(0.0, 0.0, 1.0);\n"
        "  if (solderCov > 0.05 && PadLifted < 0.5) {\n"
        "    nHole = normalize(float3(p.x * 0.35, p.y * 0.35, 1.0));\n"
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
    n_expr = make_custom_hlsl(mat, "THTPadNormal", normal_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT3, -460, 20)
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
    r_expr = make_custom_hlsl(mat, "THTPadRoughness", rough_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT1, -460, 280)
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
    m_expr = make_custom_hlsl(mat, "THTPadMetallic", metal_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT1, -460, 480)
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
    s_expr = make_custom_hlsl(mat, "THTPadSpecular", spec_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT1, -460, 680)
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
    em_expr = make_custom_hlsl(mat, "THTPadBarrelBounce", em_code, all_inputs, unreal.CustomMaterialOutputType.CMOT_FLOAT3, -460, 880)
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
    log(f"Created master material: {full_path}")
    return mat


def create_tht_lead_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_THTLead"
    mat = get_or_create_material("M_THTLead")
    set_if_has_prop(mat, "used_with_instanced_static_meshes", True)
    mel = unreal.MaterialEditingLibrary

    base_color = create_vector_param(mat, "BaseColor", (0.76, 0.79, 0.84, 1.0), -420, -200)
    metallic = create_scalar_param(mat, "Metallic", 0.92, -420, -20)
    roughness = create_scalar_param(mat, "Roughness", 0.28, -420, 80)
    specular = create_scalar_param(mat, "Specular", 0.68, -420, 180)

    mel.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_flux_puddle_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_FluxPuddle"
    mat = get_or_create_material("M_FluxPuddle")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    mel = unreal.MaterialEditingLibrary

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -920, -160)
    time_node = mel.create_material_expression(mat, unreal.MaterialExpressionTime, -920, 0)
    flux_amt = create_scalar_param(mat, "FluxAmount", 1.0, -920, 120)
    boil_int = create_scalar_param(mat, "BoilIntensity", 0.0, -920, 220)

    col_node = make_custom_hlsl(
        mat,
        "BoilingFluxAlbedo",
        "float2 p = UV - float2(0.5, 0.5);\n"
        "float r = length(p) * 2.0;\n"
        "float3 honey = float3(0.68, 0.32, 0.02);\n"
        "float3 foam = float3(0.96, 0.72, 0.24);\n"
        "float cellA = abs(sin(p.x * 26.0 + T * 7.5) * cos(p.y * 26.0 - T * 6.8));\n"
        "float cellB = abs(sin((p.x - p.y) * 38.0 - T * 9.2));\n"
        "float bubble = smoothstep(0.52, 0.85, max(cellA, cellB)) * saturate(BoilIntensity) * (1.0 - smoothstep(0.65, 0.98, r));\n"
        "return lerp(honey, foam, saturate(bubble * 0.85));",
        ["UV", "T", "BoilIntensity"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -480,
        -200,
    )
    mel.connect_material_expressions(uv_node, "", col_node, "UV")
    mel.connect_material_expressions(time_node, "", col_node, "T")
    mel.connect_material_expressions(boil_int, "", col_node, "BoilIntensity")

    op_node = make_custom_hlsl(
        mat,
        "BoilingFluxAlpha",
        "float2 p = UV - float2(0.5, 0.5);\n"
        "float ang = atan2(p.y, p.x);\n"
        "float wobble = 0.06 * sin(ang * 5.0 + 0.4) + 0.04 * cos(ang * 9.0 - T * 1.1);\n"
        "float r = length(p) * 2.0 + wobble * lerp(0.5, 1.4, saturate(BoilIntensity));\n"
        "float edge = 1.0 - smoothstep(0.58, 0.96, r);\n"
        "float boilMod = 0.82 + 0.18 * sin(T * 14.0 + r * 9.0) * saturate(BoilIntensity);\n"
        "return saturate(edge * saturate(FluxAmount) * 0.78 * boilMod);",
        ["UV", "T", "FluxAmount", "BoilIntensity"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        -480,
        -10,
    )
    mel.connect_material_expressions(uv_node, "", op_node, "UV")
    mel.connect_material_expressions(time_node, "", op_node, "T")
    mel.connect_material_expressions(flux_amt, "", op_node, "FluxAmount")
    mel.connect_material_expressions(boil_int, "", op_node, "BoilIntensity")

    em_node = make_custom_hlsl(
        mat,
        "BoilingFluxEmissive",
        "float2 p = UV - float2(0.5, 0.5);\n"
        "float r = length(p) * 2.0;\n"
        "float bubble = smoothstep(0.55, 0.88, abs(sin(p.x * 28.0 + T * 8.0) * cos(p.y * 28.0 - T * 7.2)));\n"
        "float rim = smoothstep(0.45, 0.82, r) * (1.0 - smoothstep(0.82, 1.0, r));\n"
        "float spec = rim * (0.28 + 0.55 * saturate(BoilIntensity));\n"
        "return float3(0.95, 0.56, 0.10) * saturate(FluxAmount) * (spec + bubble * saturate(BoilIntensity) * 0.85);",
        ["UV", "T", "FluxAmount", "BoilIntensity"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -480,
        180,
    )
    mel.connect_material_expressions(uv_node, "", em_node, "UV")
    mel.connect_material_expressions(time_node, "", em_node, "T")
    mel.connect_material_expressions(flux_amt, "", em_node, "FluxAmount")
    mel.connect_material_expressions(boil_int, "", em_node, "BoilIntensity")

    roughness = create_scalar_param(mat, "Roughness", 0.06, -480, 360)

    mel.connect_material_property(col_node, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(op_node, "", unreal.MaterialProperty.MP_OPACITY)
    mel.connect_material_property(em_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_solder_droplet_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_SolderDroplet"
    mat = get_or_create_material("M_SolderDroplet")
    mel = unreal.MaterialEditingLibrary

    base_color = create_vector_param(mat, "BaseColor", (0.92, 0.94, 0.97, 1.0), -420, -200)
    metallic = create_scalar_param(mat, "Metallic", 1.0, -420, -20)
    roughness = create_scalar_param(mat, "Roughness", 0.02, -420, 80)
    specular = create_scalar_param(mat, "Specular", 0.9, -420, 180)
    emissive = create_vector_param(mat, "EmissiveColor", (0.12, 0.13, 0.16, 1.0), -420, 280)

    mel.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(specular, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


def create_tool_reticle_ring_material() -> unreal.Material:
    full_path = f"{MATERIALS_DIR}/M_ToolReticleRing"
    mat = get_or_create_material("M_ToolReticleRing")
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    mel = unreal.MaterialEditingLibrary

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -920, -140)
    ring_color = create_vector_param(mat, "RingColor", (1.0, 0.86, 0.12, 1.0), -920, 20)
    border_frac = create_scalar_param(mat, "BorderFraction", 0.05, -920, 180)
    opacity_param = create_scalar_param(mat, "Opacity", 0.94, -920, 280)
    emissive_boost = create_scalar_param(mat, "EmissiveBoost", 2.4, -920, 380)

    em_node = make_custom_hlsl(
        mat,
        "ReticleRingEmissive",
        "return RingColor * max(EmissiveBoost, 0.0);",
        ["RingColor", "EmissiveBoost"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        -460,
        -80,
    )
    mel.connect_material_expressions(ring_color, "", em_node, "RingColor")
    mel.connect_material_expressions(emissive_boost, "", em_node, "EmissiveBoost")

    op_node = make_custom_hlsl(
        mat,
        "ReticleRingOpacity",
        "float2 p = (UV - float2(0.5, 0.5)) * 2.0;\n"
        "float r = length(p);\n"
        "float fw = max(fwidth(r), 0.002);\n"
        "float halfW = max(clamp(BorderFraction, 0.01, 0.35) * 0.5, fw * 0.85);\n"
        "float ringMid = 1.0 - halfW;\n"
        "float dist = abs(r - ringMid);\n"
        "float mask = 1.0 - smoothstep(max(halfW - fw, 0.0), halfW + fw * 0.5, dist);\n"
        "return saturate(mask * Opacity);",
        ["UV", "BorderFraction", "Opacity"],
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        -460,
        140,
    )
    mel.connect_material_expressions(uv_node, "", op_node, "UV")
    mel.connect_material_expressions(border_frac, "", op_node, "BorderFraction")
    mel.connect_material_expressions(opacity_param, "", op_node, "Opacity")

    mel.connect_material_property(em_node, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(op_node, "", unreal.MaterialProperty.MP_OPACITY)

    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    log(f"Created master material: {full_path}")
    return mat


# These materials are loaded by native constructor references at editor startup.
# Deleting rooted expressions in a commandlet asserts in UE 5.9. Reuse each node
# by class and parameter name or shader description on later builds.
def room_material(name):
    path = f"{MATERIALS_DIR}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.EditorAssetLibrary.load_asset(path)
    return get_or_create_material(name)


def room_node(mat, cls, x, y, parameter=None):
    for node in unreal.ObjectIterator(cls):
        if node.get_outer() == mat and (not parameter or str(node.get_editor_property("parameter_name")) == parameter):
            return node
    node = unreal.MaterialEditingLibrary.create_material_expression(mat, cls, x, y)
    if parameter:
        node.set_editor_property("parameter_name", parameter)
    return node


def room_shader(mat, desc, code, inputs, output_type, x, y):
    for node in unreal.ObjectIterator(unreal.MaterialExpressionCustom):
        if node.get_outer() == mat and node.get_editor_property("description") == desc:
            node.set_editor_property("code", code)
            return node
    return make_custom_hlsl(mat, desc, code, inputs, output_type, x, y)


def create_tokyo_night_material(texture):
    """Project the panorama by viewing direction so it stays distant as the player walks."""
    mat = room_material("M_TokyoNight")
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mel = unreal.MaterialEditingLibrary
    eye = room_node(mat, unreal.MaterialExpressionCameraVectorWS, -900, 0)
    uv = room_shader(mat, "Tokyo panorama", """
        float azimuth = atan2(-EyeDir.x, max(EyeDir.y, 0.0001));
        float elevation = asin(clamp(-EyeDir.z, -1.0, 1.0));
        // Keep buildings straight near the horizon. Ease into the edges at steep angles.
        float u = 0.54 + 0.38 * azimuth;
        float v = 0.40 - 0.95 * elevation;
        float2 p = float2(u,v) - 0.5;
        float2 edge = max(abs(p) - 0.33, 0.0);
        return 0.5 + sign(p) * (min(abs(p), 0.33) + 0.169 * (1.0 - exp(-edge / 0.169)));
    """, ["EyeDir"], unreal.CustomMaterialOutputType.CMOT_FLOAT2, -700, 0)
    sample = room_node(mat, unreal.MaterialExpressionTextureSample, -450, 0)
    sample.set_editor_property("texture", texture)
    lights = room_shader(mat, "City lights", "return City * (1.7 + 3.0 * City);",
                              ["City"], unreal.CustomMaterialOutputType.CMOT_FLOAT3, -200, 0)
    mel.connect_material_expressions(eye, "", uv, "EyeDir")
    mel.connect_material_expressions(uv, "", sample, "UVs")
    mel.connect_material_expressions(sample, "RGB", lights, "City")
    mel.connect_material_property(lights, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)


def create_pc_display():
    """Two traces, a spectrum and a bank of logic channels on the PC monitor."""
    mat = room_material("M_PCDisplay")
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mel = unreal.MaterialEditingLibrary
    uv = room_node(mat, unreal.MaterialExpressionTextureCoordinate, -680, 0)
    time = room_node(mat, unreal.MaterialExpressionTime, -680, 160)
    display = room_shader(mat, "Signal analyser", """
        float2 p = UV;
        float3 cyan = float3(0.12,1.3,1.65);
        float3 gold = float3(1.65,0.77,0.16);
        float3 navy = float3(0.016,0.038,0.072);
        if (p.y < 0.065) {
            if (p.x < 0.14) return cyan * 0.55;
            if (p.x > 0.92 && frac(p.x * 42) < 0.48) return gold;
            return navy * 3;
        }
        if (p.x < 0.02 || p.x > 0.98 || p.y < 0.09 || p.y > 0.97) return navy;
        float2 grid = abs(frac(p * float2(32,18)) - 0.5);
        float3 col = navy * (1.55 + step(0.46, max(grid.x, grid.y)));
        if (p.y < 0.65 && p.x < 0.72) {
            float phase = p.x * 31 - T * 2;
            float y = 0.28 + 0.093 * sin(phase) + 0.018 * sin(5 * phase);
            float v = 0.51 + 0.062 * tanh(8 * sin(phase + 1));
            col += cyan * (1 - smoothstep(0.002,0.009,abs(p.y-y)));
            col += gold * (1 - smoothstep(0.002,0.009,abs(p.y-v)));
        } else if (p.y < 0.65) {
            float x = (p.x - 0.74) * 84;
            float amp = 0.12 + 0.31 * exp(-0.21 * abs(floor(x)-6)) + 0.05 * sin(2*T+floor(x)*3);
            if (x > 0 && frac(x) < 0.72 && abs(p.y - 0.62 + amp/2) < amp/2)
                col += lerp(cyan,gold,1-p.y) * 0.65;
        } else {
            float row = (p.y - 0.67) * 14;
            if (row < 0 || row > 4) return navy;
            float bit = step(0.5,frac((p.x-T*0.035)*(4+floor(row)*3)));
            float3 ink = frac(floor(row)*0.5) > 0 ? gold : cyan;
            if (p.x < 0.085) return ink * 0.42;
            col += ink * (1-smoothstep(0.03,0.115,abs(frac(row)-0.25-0.5*bit))) * 0.68;
        }
        return col;
    """, ["UV", "T"], unreal.CustomMaterialOutputType.CMOT_FLOAT3, -300, 0)
    mel.connect_material_expressions(uv, "", display, "UV")
    mel.connect_material_expressions(time, "", display, "T")
    mel.connect_material_property(display, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)


def create_lviv_materials(textures):
    create_pc_display()
    mel = unreal.MaterialEditingLibrary
    mat = room_material("M_LvivWinter")
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    eye = room_node(mat, unreal.MaterialExpressionCameraVectorWS, -980, -100)
    direction = room_shader(mat, "Winter skyline", """
        float2 angle = float2(atan2(-Eye.x, max(Eye.y, 0.0001)), asin(clamp(Eye.z, -1.0, 1.0)));
        float2 p = angle * float2(0.46, 1.15) + float2(0.018, -0.055);
        float2 edge = max(abs(p) - 0.32, 0.0);
        return 0.5 + sign(p) * (min(abs(p), 0.32) + 0.179 * (1.0 - exp(-edge / 0.179)));
    """, ["Eye"], unreal.CustomMaterialOutputType.CMOT_FLOAT2, -770, -100)
    city = room_node(mat, unreal.MaterialExpressionTextureSample, -540, -100)
    city.set_editor_property("texture", textures["T_LvivWinter"])
    # Use the actual pane dimensions so the direction of travel is independent
    # of the cube face's UV orientation. Positive vertical coordinates point down.
    pos = room_node(mat, unreal.MaterialExpressionWorldPosition, -980, 160)
    centre = room_node(mat, unreal.MaterialExpressionObjectPositionWS, -980, 300)
    glass = room_shader(mat, "Pane coordinates", """
        return (PointWS.xz - CentreWS.xz) / float2(246,-160) + 0.5;
    """, ["PointWS", "CentreWS"], unreal.CustomMaterialOutputType.CMOT_FLOAT2, -540, 150)
    mel.connect_material_expressions(pos, "", glass, "PointWS")
    mel.connect_material_expressions(centre, "", glass, "CentreWS")
    time = room_node(mat, unreal.MaterialExpressionTime, -540, 320)
    winter = room_shader(mat, "Drifting snow and rim ice", """
        float3 result = City * (2.2 + 1.4 * City);
        // Three distances outside the pane. Flakes fall in world space as the eye moves.
        float snow = 0;
        [unroll] for (int i = 0; i < 3; ++i) {
            float2 q = (UV * float2(246,160)
                        + float2(-Eye.x, Eye.z) * (75 + 120*i) / max(0.25, Eye.y)) / (9 + 3*i);
            q += float2(0.48*T + 0.4*sin(T*0.9+i), -T*(1.48-0.20*i));
            float2 id = floor(q);
            float2 rand2 = frac(sin(float2(dot(id,float2(13.7,91.3)),dot(id,float2(73.2,23.9))))*4375.38);
            float2 d = frac(q) - 0.16 - 0.68*rand2;
            d.x += 0.07*sin(2*T + 15*rand2.y);
            float r = length(d*float2(1.0, 1.1));
            snow += (1-smoothstep(0.018,0.082,r)) * (0.15 + rand2.x*0.85);
        }
        float2 border = min(UV, 1-UV) * float2(1.54,1);
        float noise = frac(sin(dot(floor(UV*float2(940,600)),float2(17.4, 73.1)))*183.1);
        float rim = min(border.x,border.y) + 0.009*sin(UV.x*73+UV.y*58) + noise*0.024;
        float frost = (1-smoothstep(0.018,0.112,rim)) * (0.42+0.35*noise);
        return lerp(result + snow * float3(1.3,1.6,1.9), float3(0.7,1,1.32), frost);
    """, ["City", "UV", "Eye", "T"], unreal.CustomMaterialOutputType.CMOT_FLOAT3, -250, 0)
    mel.connect_material_expressions(eye, "", direction, "Eye")
    mel.connect_material_expressions(direction, "", city, "UVs")
    for node, output, pin in [(city, "RGB", "City"), (glass, "", "UV"), (eye, "", "Eye"), (time, "", "T")]:
        mel.connect_material_expressions(node, output, winter, pin)
    mel.connect_material_property(winter, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)

    mat = room_material("M_LvivInterior")
    uv = room_node(mat, unreal.MaterialExpressionTextureCoordinate, -950, -150)
    tile = room_node(mat, unreal.MaterialExpressionVectorParameter, -950, 100, "Tile")
    coords = room_shader(mat, "Inset atlas UV", """
        return Tile.xy * 0.5 + 0.006 + saturate(UV) * 0.488;
    """, ["UV", "Tile"], unreal.CustomMaterialOutputType.CMOT_FLOAT2, -710, 0)
    sample = room_node(mat, unreal.MaterialExpressionTextureSample, -490, 0)
    sample.set_editor_property("texture", textures["T_LvivInterior"])
    tint = room_node(mat, unreal.MaterialExpressionVectorParameter, -490, 240, "Tint")
    color = room_node(mat, unreal.MaterialExpressionMultiply, -230, 0)
    mel.connect_material_expressions(uv, "", coords, "UV")
    mel.connect_material_expressions(tile, "", coords, "Tile")
    mel.connect_material_expressions(coords, "", sample, "UVs")
    mel.connect_material_expressions(sample, "RGB", color, "A")
    mel.connect_material_expressions(tint, "", color, "B")
    mel.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(room_node(mat, unreal.MaterialExpressionScalarParameter, -230, 200, "Roughness"),
                                  "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    for name, x, y, rgb, roughness in [
        ("Wallpaper", 0, 0, (0.86, 0.38, 0.14), 0.85),
        ("Parquet", 1, 0, (0.56, 0.55, 0.55), 0.53),
        ("Plaster", 0, 1, (0.78, 0.82, 0.85), 0.92),
        ("Kilim", 1, 1, (1, 0.9, 0.82), 0.95),
        ("Paint", 0, 1, (0.88, 0.96, 0.94), 0.48),
        ("Walnut", 0, 1, (0.27, 0.135, 0.068), 0.44),
        ("Green", 0, 1, (0.065, 0.165, 0.14), 0.76),
    ]:
        create_material_instance("MI_Lviv" + name, mat, {"Tile": (x, y, 0, 1), "Tint": (*rgb, 1)},
                                 {"Roughness": roughness})


def build_materials(textures: dict) -> dict:
    ensure_dir(MATERIALS_DIR)
    create_lviv_materials(textures)
    create_tokyo_night_material(textures["T_TokyoNight"])
    m_base = create_base_material()
    m_brushed = create_brushed_dark_metal_material()
    m_esd = create_esd_mat_material()
    m_hazard = create_hazard_stripe_material()
    m_console = create_eva_console_material()
    m_wave = create_eva_waveform_material()
    m_tex_pbr = create_textured_pbr_material(textures)
    m_tex_albedo = create_textured_albedo_material(textures)
    m_axial_res = create_axial_resistor_material()
    m_burn_scorch = create_burn_scorch_material()
    m_burn_smoke = create_burn_smoke_material()
    m_burn_spark = create_burn_spark_material()
    m_charred_comp = create_charred_component_material()
    m_solder_joint = create_solder_joint_material()
    m_through_hole_pad = create_through_hole_pad_material()
    m_tht_lead = create_tht_lead_material()
    m_flux_puddle = create_flux_puddle_material()
    m_solder_droplet = create_solder_droplet_material()
    m_tool_reticle = create_tool_reticle_ring_material()

    return {
        "tool_reticle_ring": m_tool_reticle,
        # Stealth Black / Evangelion / Dark Tokyo
        "bench_black": create_material_instance(
            "MI_BenchBlackMetal",
            m_brushed,
            vectors={"BaseColor": (0.016, 0.018, 0.022, 1.0)},
            scalars={"Roughness": 0.34, "Metallic": 0.78, "Specular": 0.55},
        ),
        "chassis_stealth": create_material_instance(
            "MI_ChassisStealth",
            m_brushed,
            vectors={"BaseColor": (0.014, 0.016, 0.020, 1.0)},
            scalars={"Roughness": 0.46, "Metallic": 0.40, "Specular": 0.48},
        ),
        "dark_concrete": create_material_instance(
            "MI_DarkConcrete",
            m_base,
            vectors={"BaseColor": (0.018, 0.019, 0.023, 1.0)},
            scalars={"Roughness": 0.90, "Metallic": 0.02, "Specular": 0.28},
        ),
        "dark_gunmetal": create_material_instance(
            "MI_DarkGunmetal",
            m_brushed,
            vectors={"BaseColor": (0.28, 0.30, 0.34, 1.0)},
            scalars={"Roughness": 0.24, "Metallic": 0.94, "Specular": 0.64},
        ),
        "esd_surface": create_material_instance(
            "MI_ESDMatSurface",
            m_esd,
            vectors={
                "BaseColor": (0.010, 0.012, 0.016, 1.0),
                "GridColor": (0.18, 0.09, 0.025, 1.0),
            },
            scalars={"Roughness": 0.78, "Metallic": 0.0, "Specular": 0.25, "CellSizeCm": 5.0, "LineWidth": 0.016},
        ),
        "esd_trim": create_material_instance(
            "MI_ESDMatTrim",
            m_base,
            vectors={"BaseColor": (0.007, 0.008, 0.011, 1.0)},
            scalars={"Roughness": 0.72, "Metallic": 0.0, "Specular": 0.25},
        ),
        "hazard": m_hazard,
        "eva_console": m_console,
        "eva_waveform": m_wave,
        "nerv_amber": create_material_instance(
            "MI_NervAmberGlow",
            m_base,
            vectors={
                "BaseColor": (1.0, 0.42, 0.02, 1.0),
                "EmissiveColor": (4.5, 1.4, 0.08, 1.0),
            },
            scalars={"Roughness": 0.15, "Metallic": 0.0, "Specular": 0.5},
        ),
        "tokyo_red": create_material_instance(
            "MI_TokyoRedGlow",
            m_base,
            vectors={
                "BaseColor": (0.95, 0.05, 0.03, 1.0),
                "EmissiveColor": (5.0, 0.18, 0.08, 1.0),
            },
            scalars={"Roughness": 0.15, "Metallic": 0.0, "Specular": 0.5},
        ),
        "tokyo_teal": create_material_instance(
            "MI_TokyoTealGlow",
            m_base,
            vectors={
                "BaseColor": (0.05, 0.78, 0.88, 1.0),
                "EmissiveColor": (0.25, 3.2, 4.0, 1.0),
            },
            scalars={"Roughness": 0.15, "Metallic": 0.0, "Specular": 0.5},
        ),
        "lamp_metal": create_material_instance(
            "MI_LampMetal",
            m_brushed,
            vectors={"BaseColor": (0.014, 0.015, 0.018, 1.0)},
            scalars={"Roughness": 0.35, "Metallic": 0.75, "Specular": 0.55},
        ),
        "chrome": create_material_instance(
            "MI_BrushedChrome",
            m_brushed,
            vectors={"BaseColor": (0.56, 0.58, 0.62, 1.0)},
            scalars={"Roughness": 0.30, "Metallic": 0.92, "Specular": 0.58},
        ),
        "bulb": create_material_instance(
            "MI_LampBulb",
            m_base,
            vectors={
                "BaseColor": (1.0, 0.96, 0.90, 1.0),
                "EmissiveColor": (10.0, 9.0, 7.8, 1.0),
            },
            scalars={"Roughness": 0.18, "Metallic": 0.0, "Specular": 0.5},
        ),
        "ceiling_diffuser": create_material_instance(
            "MI_CeilingDiffuser",
            m_base,
            vectors={
                "BaseColor": (0.85, 0.91, 0.96, 1.0),
                "EmissiveColor": (5.2, 5.4, 5.8, 1.0),
            },
            scalars={"Roughness": 0.2, "Metallic": 0.0, "Specular": 0.4},
        ),
        # --- Authentic NES-001 (OpenTendo NES-CPU-07) PBR Materials ---
        "nes_pcb": create_material_instance(
            "MI_NES_PCB",
            m_tex_pbr,
            vectors={"BaseColorTint": (1.0, 1.0, 1.0, 1.0)},
            scalars={"FlipV": 0.0, "RoughnessMult": 1.25, "MetallicMult": 0.90, "Specular": 0.34},
            textures={
                "BaseColorTex": textures["T_NES_PCB_BaseColor"],
                "RoughnessTex": textures["T_NES_PCB_Roughness"],
                "MetallicTex": textures["T_NES_PCB_Metallic"],
                "NormalTex": textures["T_NES_PCB_Normal"],
            },
        ),
        "axial_resistor": m_axial_res,
        "nes_dip": create_material_instance(
            "MI_NES_DIP",
            m_tex_albedo,
            scalars={"Roughness": 0.48, "Metallic": 0.06, "Specular": 0.42},
            textures={"BaseColorTex": textures["T_NES_DIP_Top"]},
        ),
        "nes_cap_healthy": create_material_instance(
            "MI_NES_CapHealthy",
            m_tex_albedo,
            scalars={"Roughness": 0.32, "Metallic": 0.38, "Specular": 0.52},
            textures={"BaseColorTex": textures["T_NES_CapHealthy"]},
        ),
        "nes_cap_fault": create_material_instance(
            "MI_NES_CapFault",
            m_tex_albedo,
            scalars={"Roughness": 0.86, "Metallic": 0.14, "Specular": 0.24},
            textures={"BaseColorTex": textures["T_NES_CapFault"]},
        ),
        "nes_rf_box": create_material_instance(
            "MI_NES_RFBox",
            m_tex_albedo,
            scalars={"Roughness": 0.34, "Metallic": 0.86, "Specular": 0.60},
            textures={"BaseColorTex": textures["T_NES_RFBox"]},
        ),
        "nes_scorch": create_material_instance(
            "MI_NES_ScorchMark",
            m_tex_albedo,
            scalars={"Roughness": 0.95, "Metallic": 0.0, "Specular": 0.10},
            textures={"BaseColorTex": textures["T_NES_ScorchMark"]},
        ),
        "nes_ceramic": create_material_instance(
            "MI_NES_CeramicDisc",
            m_base,
            vectors={"BaseColor": (0.76, 0.42, 0.16, 1.0)},
            scalars={"Roughness": 0.38, "Metallic": 0.04, "Specular": 0.48},
        ),
        "nes_diode": create_material_instance(
            "MI_NES_DiodeGlass",
            m_base,
            vectors={"BaseColor": (0.82, 0.26, 0.08, 1.0)},
            scalars={"Roughness": 0.18, "Metallic": 0.10, "Specular": 0.65},
        ),
        "nes_sip": create_material_instance(
            "MI_NES_SIPYellow",
            m_base,
            vectors={"BaseColor": (0.86, 0.66, 0.16, 1.0)},
            scalars={"Roughness": 0.38, "Metallic": 0.05, "Specular": 0.46},
        ),
        "nes_inductor": create_material_instance(
            "MI_NES_InductorGreen",
            m_base,
            vectors={"BaseColor": (0.12, 0.48, 0.24, 1.0)},
            scalars={"Roughness": 0.42, "Metallic": 0.06, "Specular": 0.44},
        ),
        "nes_header_white": create_material_instance(
            "MI_NES_HeaderWhite",
            m_base,
            vectors={"BaseColor": (0.86, 0.86, 0.82, 1.0)},
            scalars={"Roughness": 0.46, "Metallic": 0.04, "Specular": 0.40},
        ),
        "nes_resonator_blue": create_material_instance(
            "MI_NES_ResonatorBlue",
            m_base,
            vectors={"BaseColor": (0.12, 0.34, 0.78, 1.0)},
            scalars={"Roughness": 0.34, "Metallic": 0.06, "Specular": 0.48},
        ),
        "dmm_faceplate": create_material_instance(
            "MI_DMM_Faceplate",
            m_tex_pbr,
            vectors={"BaseColorTint": (1.0, 1.0, 1.0, 1.0)},
            scalars={"FlipV": 1.0, "RoughnessMult": 1.25, "MetallicMult": 0.0, "Specular": 0.26},
            textures={
                "BaseColorTex": textures["T_DMMFace_D"],
                "RoughnessTex": textures["T_DMMFace_R"],
                "MetallicTex": textures["T_PCB_Metallic"],
                "NormalTex": textures["T_DMMFace_N"],
            },
        ),
        "probe_red": create_material_instance(
            "MI_ProbeRedRubber",
            m_base,
            vectors={"BaseColor": (0.75, 0.04, 0.03, 1.0)},
            scalars={"Roughness": 0.62, "Metallic": 0.0, "Specular": 0.32},
        ),
        "probe_black": create_material_instance(
            "MI_ProbeBlackRubber",
            m_base,
            vectors={"BaseColor": (0.016, 0.018, 0.022, 1.0)},
            scalars={"Roughness": 0.65, "Metallic": 0.0, "Specular": 0.30},
        ),
        "copper": create_material_instance(
            "MI_CopperTrace",
            m_base,
            vectors={"BaseColor": (0.75, 0.55, 0.22, 1.0)},
            scalars={"Roughness": 0.26, "Metallic": 0.92, "Specular": 0.6},
        ),
        "gold_pad": create_material_instance(
            "MI_GoldPad",
            m_base,
            vectors={"BaseColor": (0.94, 0.74, 0.22, 1.0)},
            scalars={"Roughness": 0.18, "Metallic": 0.98, "Specular": 0.65},
        ),
        "slot_plastic": create_material_instance(
            "MI_SlotPlastic",
            m_base,
            vectors={"BaseColor": (0.024, 0.026, 0.030, 1.0)},
            scalars={"Roughness": 0.46, "Metallic": 0.05, "Specular": 0.45},
        ),
        "led_healthy": create_material_instance(
            "MI_LED_Healthy",
            m_base,
            vectors={
                "BaseColor": (0.14, 1.0, 0.45, 1.0),
                "EmissiveColor": (0.8, 12.0, 4.0, 1.0),
            },
            scalars={"Roughness": 0.15, "Metallic": 0.0, "Specular": 0.5},
        ),
        "led_fault": create_material_instance(
            "MI_LED_Fault",
            m_base,
            vectors={
                "BaseColor": (1.0, 0.08, 0.05, 1.0),
                "EmissiveColor": (12.0, 0.6, 0.25, 1.0),
            },
            scalars={"Roughness": 0.15, "Metallic": 0.0, "Specular": 0.5},
        ),
        # --- ASUS ROG STRIX Z790-E GAMING WIFI Modern Gaming Motherboard PBR Materials ---
        "asus_pcb": create_material_instance(
            "MI_ASUS_PCB",
            m_tex_pbr,
            vectors={"BaseColorTint": (1.0, 1.0, 1.0, 1.0)},
            scalars={"FlipV": 0.0, "RoughnessMult": 1.15, "MetallicMult": 0.90, "Specular": 0.42},
            textures={
                "BaseColorTex": textures["T_ASUS_PCB_BaseColor"],
                "RoughnessTex": textures["T_ASUS_PCB_Roughness"],
                "MetallicTex": textures["T_ASUS_PCB_Metallic"],
                "NormalTex": textures["T_ASUS_PCB_Normal"],
            },
        ),
        "asus_heatsink": create_material_instance(
            "MI_ASUS_Heatsink",
            m_tex_albedo,
            scalars={"Roughness": 0.34, "Metallic": 0.85, "Specular": 0.58},
            textures={"BaseColorTex": textures["T_ASUS_Heatsink"]},
        ),
        "asus_solid_cap": create_material_instance(
            "MI_ASUS_SolidCap",
            m_tex_albedo,
            scalars={"Roughness": 0.34, "Metallic": 0.28, "Specular": 0.52},
            textures={"BaseColorTex": textures["T_ASUS_SolidCap"]},
        ),
        "asus_solid_cap_fault": create_material_instance(
            "MI_ASUS_SolidCapFault",
            m_tex_albedo,
            scalars={"Roughness": 0.86, "Metallic": 0.14, "Specular": 0.24},
            textures={"BaseColorTex": textures["T_ASUS_SolidCapFault"]},
        ),
        "asus_ic_top": create_material_instance(
            "MI_ASUS_IC_Top",
            m_tex_albedo,
            scalars={"Roughness": 0.48, "Metallic": 0.08, "Specular": 0.42},
            textures={"BaseColorTex": textures["T_ASUS_IC_Top"]},
        ),
        "asus_choke": create_material_instance(
            "MI_ASUS_Choke",
            m_tex_albedo,
            scalars={"Roughness": 0.56, "Metallic": 0.30, "Specular": 0.40},
            textures={"BaseColorTex": textures["T_ASUS_Choke"]},
        ),
        "asus_scorch": create_material_instance(
            "MI_ASUS_ScorchMark",
            m_tex_albedo,
            scalars={"Roughness": 0.95, "Metallic": 0.0, "Specular": 0.10},
            textures={"BaseColorTex": textures["T_ASUS_ScorchMark"]},
        ),
        "asus_rog_accent": create_material_instance(
            "MI_ASUS_ROGAccent",
            m_base,
            vectors={
                "BaseColor": (0.92, 0.12, 0.18, 1.0),
                "EmissiveColor": (4.2, 0.28, 0.36, 1.0),
            },
            scalars={"Roughness": 0.18, "Metallic": 0.0, "Specular": 0.55},
        ),
        "asus_polymer": create_material_instance(
            "MI_ASUS_Polymer",
            m_base,
            vectors={"BaseColor": (0.025, 0.028, 0.032, 1.0)},
            scalars={"Roughness": 0.48, "Metallic": 0.05, "Specular": 0.44},
        ),
        "asus_ceramic_tan": create_material_instance(
            "MI_ASUS_CeramicTan",
            m_base,
            vectors={"BaseColor": (0.64, 0.46, 0.26, 1.0)},
            scalars={"Roughness": 0.38, "Metallic": 0.04, "Specular": 0.46},
        ),
        "burn_scorch": m_burn_scorch,
        "burn_smoke": m_burn_smoke,
        "burn_spark": m_burn_spark,
        "charred_component": m_charred_comp,
        "solder_joint": m_solder_joint,
        "through_hole_pad": m_through_hole_pad,
        "tht_lead": m_tht_lead,
        "flux_puddle": m_flux_puddle,
        "solder_droplet": m_solder_droplet,
        # --- Realistic Physical PBR Workbench Tool Materials ---
        "tool_polymer_dark": create_material_instance(
            "MI_Tool_PolymerDark",
            m_base,
            vectors={"BaseColor": (0.030, 0.034, 0.040, 1.0)},
            scalars={"Roughness": 0.48, "Metallic": 0.04, "Specular": 0.42},
        ),
        "tool_grip_rubber": create_material_instance(
            "MI_Tool_GripRubber",
            m_tex_pbr,
            vectors={"BaseColorTint": (1.0, 1.0, 1.0, 1.0)},
            scalars={"FlipV": 0.0, "RoughnessMult": 1.0, "MetallicMult": 0.0, "Specular": 0.28},
            textures={
                "BaseColorTex": textures["T_Tool_GripRubber_D"],
                "RoughnessTex": textures["T_Tool_GripRubber_R"],
                "MetallicTex": textures["T_PCB_Metallic"],
                "NormalTex": textures["T_Tool_GripRubber_N"],
            },
        ),
        "tool_matte_rubber": create_material_instance(
            "MI_Tool_MatteRubber",
            m_base,
            vectors={"BaseColor": (0.022, 0.024, 0.028, 1.0)},
            scalars={"Roughness": 0.78, "Metallic": 0.0, "Specular": 0.30},
        ),
        "tool_stainless": create_material_instance(
            "MI_Tool_StainlessSteel",
            m_brushed,
            vectors={"BaseColor": (0.66, 0.69, 0.74, 1.0)},
            scalars={"Roughness": 0.24, "Metallic": 0.96, "Specular": 0.62},
        ),
        "tool_heat_blued": create_material_instance(
            "MI_Tool_HeatBluedSteel",
            m_brushed,
            vectors={"BaseColor": (0.42, 0.40, 0.47, 1.0)},
            scalars={"Roughness": 0.28, "Metallic": 0.94, "Specular": 0.60},
        ),
        "tool_solder_tip": create_material_instance(
            "MI_Tool_SolderTip",
            m_base,
            vectors={
                "BaseColor": (0.76, 0.78, 0.82, 1.0),
                "EmissiveColor": (0.0, 0.0, 0.0, 1.0),
            },
            scalars={"Roughness": 0.20, "Metallic": 0.96, "Specular": 0.64},
        ),
        "tool_anodized_teal": create_material_instance(
            "MI_Tool_AnodizedTeal",
            m_brushed,
            vectors={"BaseColor": (0.035, 0.32, 0.42, 1.0)},
            scalars={"Roughness": 0.30, "Metallic": 0.86, "Specular": 0.58},
        ),
        "tool_ptfe_white": create_material_instance(
            "MI_Tool_PTFEWhite",
            m_base,
            vectors={"BaseColor": (0.86, 0.85, 0.80, 1.0)},
            scalars={"Roughness": 0.38, "Metallic": 0.0, "Specular": 0.42},
        ),
        "tool_copper_braid": create_material_instance(
            "MI_Tool_CopperBraid",
            m_tex_pbr,
            vectors={"BaseColorTint": (1.0, 1.0, 1.0, 1.0)},
            scalars={"FlipV": 0.0, "RoughnessMult": 1.0, "MetallicMult": 0.92, "Specular": 0.60},
            textures={
                "BaseColorTex": textures["T_Tool_CopperBraid_D"],
                "RoughnessTex": textures["T_Tool_CopperBraid_R"],
                "MetallicTex": textures["T_PCB_Metallic"],
                "NormalTex": textures["T_Tool_CopperBraid_N"],
            },
        ),
        "tool_syringe_poly": create_material_instance(
            "MI_Tool_SyringePoly",
            m_tex_pbr,
            vectors={"BaseColorTint": (1.0, 1.0, 1.0, 1.0)},
            scalars={"FlipV": 0.0, "RoughnessMult": 1.0, "MetallicMult": 0.0, "Specular": 0.55},
            textures={
                "BaseColorTex": textures["T_Tool_Syringe_D"],
                "RoughnessTex": textures["T_Tool_Syringe_R"],
                "MetallicTex": textures["T_PCB_Metallic"],
                "NormalTex": textures["T_Tool_Syringe_N"],
            },
        ),
        "tool_flux_rosin": create_material_instance(
            "MI_Tool_FluxRosin",
            m_base,
            vectors={"BaseColor": (0.58, 0.24, 0.02, 1.0)},
            scalars={"Roughness": 0.14, "Metallic": 0.0, "Specular": 0.72},
        ),
        "tool_esd_coat": create_material_instance(
            "MI_Tool_ESDCoat",
            m_base,
            vectors={"BaseColor": (0.022, 0.024, 0.028, 1.0)},
            scalars={"Roughness": 0.56, "Metallic": 0.42, "Specular": 0.40},
        ),
        "tool_brass": create_material_instance(
            "MI_Tool_Brass",
            m_brushed,
            vectors={"BaseColor": (0.78, 0.58, 0.20, 1.0)},
            scalars={"Roughness": 0.26, "Metallic": 0.94, "Specular": 0.62},
        ),
        "tool_led_amber": create_material_instance(
            "MI_Tool_LEDAmber",
            m_base,
            vectors={
                "BaseColor": (0.95, 0.44, 0.04, 1.0),
                "EmissiveColor": (2.4, 0.75, 0.05, 1.0),
            },
            scalars={"Roughness": 0.18, "Metallic": 0.0, "Specular": 0.5},
        ),
        "tool_led_red": create_material_instance(
            "MI_Tool_LEDRed",
            m_base,
            vectors={
                "BaseColor": (0.85, 0.08, 0.04, 1.0),
                "EmissiveColor": (1.8, 0.10, 0.05, 1.0),
            },
            scalars={"Roughness": 0.18, "Metallic": 0.0, "Specular": 0.5},
        ),
    }


def set_if_has_prop(obj, prop_name: str, value) -> bool:
    try:
        obj.set_editor_property(prop_name, value)
        return True
    except Exception as exc:
        # Handle UE Python acronym snake_case splits (e.g. MeshPCIeSlot -> mesh_pc_ie_slot)
        target_norm = prop_name.lower().replace("_", "")
        for cand in dir(obj):
            if cand.lower().replace("_", "") == target_norm:
                try:
                    obj.set_editor_property(cand, value)
                    log(f"Resolved property '{prop_name}' -> '{cand}' on {obj.get_name()}")
                    return True
                except Exception:
                    pass
        unreal.log_warning(f"[BuildWorkbenchScene] Property '{prop_name}' not set on {obj.get_name()}: {exc}")
        return False


def refresh_actor(actor) -> None:
    actor.modify()
    actor.set_actor_transform(actor.get_actor_transform(), False, False)


def build_level(mats: dict, meshes: dict) -> None:
    ensure_dir(MAPS_DIR)
    level_sys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if unreal.EditorAssetLibrary.does_asset_exist(LEVEL_PATH):
        if not level_sys.load_level(LEVEL_PATH):
            raise RuntimeError(f"Failed to load existing level at {LEVEL_PATH}")
        clear_classes = {
            "WorkbenchBenchActor",
            "WorkbenchPropsActor",
            "WorkbenchDeskLampActor",
            "MotherboardActor",
            "MultimeterActor",
            "DesolderToolsActor",
            "SceneCapture2D",
            "RectLight",
            "PointLight",
            "SpotLight",
            "SkyLight",
            "PostProcessVolume",
            "PlayerStart",
        }
        for existing in list(actor_sys.get_all_level_actors()):
            if existing and existing.get_class().get_name() in clear_classes:
                actor_sys.destroy_actor(existing)
        log(f"Reloaded and cleared existing level {LEVEL_PATH}")
    else:
        if not level_sys.new_level(LEVEL_PATH):
            raise RuntimeError(f"Failed to create new level at {LEVEL_PATH}")

    editor_world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    world_settings = editor_world.get_world_settings()
    gm_class = unreal.load_class(None, "/Script/CircuitScraper.WorkbenchGameMode")
    if not gm_class:
        raise RuntimeError("Could not load /Script/CircuitScraper.WorkbenchGameMode")
    world_settings.set_editor_property("default_game_mode", gm_class)
    log(f"Set default_game_mode to {gm_class.get_path_name()}")

    # 1. Shared bench and switchable Lviv and Tokyo interiors
    bench_class = unreal.load_class(None, "/Script/CircuitScraper.WorkbenchBenchActor")
    bench = actor_sys.spawn_actor_from_class(bench_class, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    bench.set_actor_label("WorkbenchBench")
    bench.set_editor_property("bench_surface_material", mats["bench_black"])
    bench.set_editor_property("esd_mat_material", mats["esd_surface"])
    bench.set_editor_property("esd_trim_material", mats["esd_trim"])
    bench.set_editor_property("metal_material", mats["dark_gunmetal"])
    bench.set_editor_property("backdrop_material", mats["dark_concrete"])
    bench.set_editor_property("chassis_dark_material", mats["chassis_stealth"])
    bench.set_editor_property("hazard_stripe_material", mats["hazard"])
    bench.set_editor_property("eva_console_material", mats["eva_console"])
    bench.set_editor_property("amber_accent_material", mats["nerv_amber"])
    bench.set_editor_property("red_accent_material", mats["tokyo_red"])
    bench.set_editor_property("teal_accent_material", mats["tokyo_teal"])
    bench.set_editor_property("ceiling_diffuser_material", mats["ceiling_diffuser"])
    refresh_actor(bench)
    log("Spawned workbench with Lviv and Tokyo interiors.")

    # 2. Interactive Blender-authored 3D Digital Multimeter + Red/Black Probes
    dmm_class = unreal.load_class(None, "/Script/CircuitScraper.MultimeterActor")
    dmm = actor_sys.spawn_actor_from_class(dmm_class, unreal.Vector(41.0, 5.0, -0.3), unreal.Rotator(0.0, -18.0, 0.0))
    dmm.set_actor_label("Multimeter_Main")
    set_if_has_prop(dmm, "mesh_dmm_body", meshes["SM_DMM_Body"])
    set_if_has_prop(dmm, "mesh_dmm_dial", meshes["SM_DMM_Dial"])
    set_if_has_prop(dmm, "mesh_probe_handle", meshes["SM_Probe_Handle"])
    set_if_has_prop(dmm, "faceplate_material", mats["dmm_faceplate"])
    set_if_has_prop(dmm, "chassis_dark_material", mats["tool_matte_rubber"])
    set_if_has_prop(dmm, "metal_material", mats["tool_stainless"])
    set_if_has_prop(dmm, "amber_accent_material", mats["tool_led_amber"])
    set_if_has_prop(dmm, "red_rubber_material", mats["probe_red"])
    set_if_has_prop(dmm, "black_rubber_material", mats["probe_black"])
    refresh_actor(dmm)
    log("Spawned Blender-textured Multimeter_Main actor.")

    # 2b. Interactive 6-Tool Desoldering & Rework Suite
    desolder_class = unreal.load_class(None, "/Script/CircuitScraper.DesolderToolsActor")
    desolder = actor_sys.spawn_actor_from_class(desolder_class, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    desolder.set_actor_label("DesolderTools_Main")
    set_if_has_prop(desolder, "chassis_dark_material", mats["chassis_stealth"])
    set_if_has_prop(desolder, "metal_material", mats["dark_gunmetal"])
    set_if_has_prop(desolder, "amber_accent_material", mats["nerv_amber"])
    set_if_has_prop(desolder, "red_accent_material", mats["tokyo_red"])
    set_if_has_prop(desolder, "teal_accent_material", mats["tokyo_teal"])
    set_if_has_prop(desolder, "copper_material", mats["copper"])
    set_if_has_prop(desolder, "smoke_material", mats["burn_smoke"])
    set_if_has_prop(desolder, "solder_droplet_material", mats["solder_droplet"])
    set_if_has_prop(desolder, "tool_reticle_material", mats["tool_reticle_ring"])
    refresh_actor(desolder)
    log("Spawned DesolderTools_Main actor.")

    # 3. Rich Lab Props (Soldering Station, PSU, CRT Oscilloscope, Mug, Spare Tray)
    props_class = unreal.load_class(None, "/Script/CircuitScraper.WorkbenchPropsActor")
    props = actor_sys.spawn_actor_from_class(props_class, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    props.set_actor_label("WorkbenchProps")
    props.set_editor_property("chassis_dark_material", mats["chassis_stealth"])
    props.set_editor_property("metal_material", mats["dark_gunmetal"])
    props.set_editor_property("hazard_stripe_material", mats["hazard"])
    props.set_editor_property("amber_accent_material", mats["nerv_amber"])
    props.set_editor_property("red_accent_material", mats["tokyo_red"])
    props.set_editor_property("teal_accent_material", mats["tokyo_teal"])
    props.set_editor_property("eva_waveform_material", mats["eva_waveform"])
    props.set_editor_property("copper_material", mats["copper"])
    refresh_actor(props)
    log("Spawned WorkbenchProps actor.")

    # Assign materials directly onto SM_NES_* static mesh assets (replaces WorldGridMaterial defaults).
    nes_mesh_mats = {
        "SM_NES_PCB": [mats["nes_pcb"]],
        "SM_NES_DIP40": [mats["nes_dip"], mats["chrome"]],
        "SM_NES_DIP24": [mats["nes_dip"], mats["chrome"]],
        "SM_NES_DIP20": [mats["nes_dip"], mats["chrome"]],
        "SM_NES_DIP16": [mats["nes_dip"], mats["chrome"]],
        "SM_NES_DIP14": [mats["nes_dip"], mats["chrome"]],
        "SM_NES_AxialResistor": [mats["axial_resistor"], mats["chrome"]],
        "SM_NES_RadialCap": [mats["nes_cap_healthy"], mats["chrome"]],
        "SM_NES_RadialCapBulged": [mats["nes_cap_fault"], mats["chrome"]],
        "SM_NES_CeramicDisc": [mats["nes_ceramic"], mats["chrome"]],
        "SM_NES_CeramicDisc_P5": [mats["nes_ceramic"], mats["chrome"]],
        "SM_NES_TrimmerCap": [mats["nes_header_white"], mats["gold_pad"]],
        "SM_NES_AxialDiode": [mats["nes_diode"], mats["chrome"]],
        "SM_NES_SIP5": [mats["nes_sip"], mats["chrome"]],
        "SM_NES_SIP7": [mats["nes_sip"], mats["chrome"]],
        "SM_NES_SIP13": [mats["nes_sip"], mats["chrome"]],
        "SM_NES_AxialInductor": [mats["nes_inductor"], mats["chrome"]],
        "SM_NES_TransistorTO92": [mats["nes_dip"], mats["chrome"]],
        "SM_NES_CrystalHC49": [mats["chrome"]],
        "SM_NES_Resonator3Pin": [mats["nes_resonator_blue"], mats["chrome"]],
        "SM_NES_CartEdge72": [mats["slot_plastic"], mats["gold_pad"]],
        "SM_NES_ExpPort48": [mats["slot_plastic"], mats["gold_pad"]],
        "SM_NES_RFModule": [mats["nes_rf_box"], mats["slot_plastic"], mats["gold_pad"]],
        "SM_NES_JST7": [mats["nes_header_white"], mats["chrome"]],
        "SM_NES_PwrRst5": [mats["nes_header_white"], mats["chrome"]],
    }
    for mname, mat_list in nes_mesh_mats.items():
        sm = meshes[mname]
        for slot_idx, mat_obj in enumerate(mat_list):
            sm.set_material(slot_idx, mat_obj)
        unreal.EditorAssetLibrary.save_loaded_asset(sm, only_if_is_dirty=False)
    log("Assigned default materials directly on all 24 SM_NES_* static mesh assets.")

    # Assign materials directly onto SM_ASUS_* static mesh assets.
    asus_mesh_mats = {
        "SM_ASUS_PCB": [mats["asus_pcb"]],
        "SM_ASUS_LGA1700": [mats["asus_polymer"], mats["chrome"], mats["asus_rog_accent"]],
        "SM_ASUS_VRM_IO_Shroud": [mats["asus_heatsink"], mats["chrome"], mats["asus_rog_accent"]],
        "SM_ASUS_VRM_TopHeatsink": [mats["asus_heatsink"], mats["chrome"], mats["asus_rog_accent"]],
        "SM_ASUS_PCH_Armor": [mats["asus_heatsink"], mats["chrome"], mats["asus_rog_accent"]],
        "SM_ASUS_M2_Heatsink": [mats["asus_heatsink"], mats["chrome"], mats["asus_rog_accent"]],
        "SM_ASUS_DDR5_Slot": [mats["asus_polymer"], mats["gold_pad"], mats["asus_rog_accent"]],
        "SM_ASUS_PCIe_SafeSlot": [mats["asus_polymer"], mats["chrome"]],
        "SM_ASUS_PCIe_x1": [mats["asus_polymer"], mats["gold_pad"]],
        "SM_ASUS_ATX24": [mats["asus_polymer"], mats["gold_pad"]],
        "SM_ASUS_EPS8": [mats["asus_polymer"], mats["gold_pad"]],
        "SM_ASUS_VRM_Choke": [mats["asus_choke"], mats["chrome"]],
        "SM_ASUS_DrMOS": [mats["asus_ic_top"], mats["chrome"]],
        "SM_ASUS_SolidCap": [mats["asus_solid_cap"], mats["chrome"]],
        "SM_ASUS_SolidCap_Fault": [mats["asus_solid_cap_fault"], mats["chrome"]],
        "SM_ASUS_IC_QFP": [mats["asus_ic_top"], mats["chrome"]],
        "SM_ASUS_IC_SOIC8": [mats["asus_ic_top"], mats["chrome"]],
        "SM_ASUS_SMD_Resistor": [mats["asus_polymer"], mats["chrome"]],
        "SM_ASUS_SMD_Cap": [mats["asus_ceramic_tan"], mats["chrome"]],
        "SM_ASUS_SMD_Fuse": [mats["nes_header_white"], mats["chrome"]],
        "SM_ASUS_CMOS_Battery": [mats["asus_polymer"], mats["chrome"]],
        "SM_ASUS_SATA_Port": [mats["asus_polymer"], mats["gold_pad"]],
        "SM_ASUS_USB_Header": [mats["asus_polymer"], mats["gold_pad"]],
        "SM_ASUS_Crystal_SMD": [mats["asus_polymer"], mats["chrome"]],
        "SM_ASUS_TestPad": [mats["asus_polymer"], mats["gold_pad"]],
    }
    for mname, mat_list in asus_mesh_mats.items():
        sm = meshes[mname]
        for slot_idx, mat_obj in enumerate(mat_list):
            sm.set_material(slot_idx, mat_obj)
        unreal.EditorAssetLibrary.save_loaded_asset(sm, only_if_is_dirty=False)
    log("Assigned default materials directly on all 25 SM_ASUS_* static mesh assets.")

    # Assign realistic PBR materials directly onto all 19 SM_Tool_* meshes and upgraded DMM/probe meshes.
    tool_mesh_mats = {
        "SM_Tool_Iron_Tip": [mats["tool_solder_tip"]],
        "SM_Tool_Iron_Body": [mats["tool_polymer_dark"], mats["tool_grip_rubber"], mats["tool_stainless"], mats["tool_led_amber"]],
        "SM_Tool_HotAir_Nozzle": [mats["tool_heat_blued"]],
        "SM_Tool_HotAir_HeaterCore": [mats["tool_led_amber"]],
        "SM_Tool_HotAir_Body": [mats["tool_polymer_dark"], mats["tool_grip_rubber"], mats["tool_stainless"], mats["tool_led_red"]],
        "SM_Tool_HotAir_Ring": [mats["tool_led_amber"]],
        "SM_Tool_Pump_Nozzle": [mats["tool_ptfe_white"], mats["tool_stainless"]],
        "SM_Tool_Pump_Body": [mats["tool_anodized_teal"], mats["tool_polymer_dark"], mats["tool_stainless"]],
        "SM_Tool_Pump_Plunger": [mats["tool_stainless"], mats["tool_polymer_dark"]],
        "SM_Tool_Wick_Tip": [mats["tool_copper_braid"]],
        "SM_Tool_Wick_Ribbon": [mats["tool_copper_braid"]],
        "SM_Tool_Wick_Spool": [mats["tool_polymer_dark"], mats["tool_copper_braid"], mats["tool_brass"]],
        "SM_Tool_Wick_IronAssist": [mats["tool_solder_tip"], mats["tool_stainless"]],
        "SM_Tool_Flux_Needle": [mats["tool_stainless"], mats["tool_anodized_teal"]],
        "SM_Tool_Flux_Body": [mats["tool_syringe_poly"], mats["tool_polymer_dark"]],
        "SM_Tool_Flux_Plunger": [mats["tool_polymer_dark"], mats["tool_matte_rubber"]],
        "SM_Tool_Flux_Drop": [mats["tool_flux_rosin"]],
        "SM_Tool_Tweezer_ArmL": [mats["tool_esd_coat"], mats["tool_stainless"]],
        "SM_Tool_Tweezer_ArmR": [mats["tool_esd_coat"], mats["tool_stainless"]],
        "SM_DMM_Body": [mats["dmm_faceplate"], mats["tool_matte_rubber"], mats["tool_brass"]],
        "SM_DMM_Dial": [mats["tool_polymer_dark"], mats["tool_led_amber"]],
        "SM_Probe_Handle": [mats["probe_red"], mats["tool_stainless"]],
        "SM_THT_Pad_Circle": [mats["through_hole_pad"]],
        "SM_THT_Pad_Rect": [mats["through_hole_pad"]],
        "SM_THT_Lead": [mats["tht_lead"]],
    }
    for mname, mat_list in tool_mesh_mats.items():
        sm = meshes[mname]
        for slot_idx, mat_obj in enumerate(mat_list):
            sm.set_material(slot_idx, mat_obj)
        unreal.EditorAssetLibrary.save_loaded_asset(sm, only_if_is_dirty=False)
    log("Assigned realistic PBR materials directly on all 19 SM_Tool_* meshes and upgraded DMM/probe meshes.")

    # 4. Complete Authentic NES-001 (OpenTendo NES-CPU-07/11) Motherboard seated on ESD mat (Z = 0.0 cm)
    board_class = unreal.load_class(None, "/Script/CircuitScraper.MotherboardActor")
    board = actor_sys.spawn_actor_from_class(board_class, unreal.Vector(2.0, 2.5, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    board.set_actor_label("Motherboard_Main")
    board_mesh_map = {
        "mesh_nes_pcb": "SM_NES_PCB",
        "mesh_dip40": "SM_NES_DIP40",
        "mesh_dip24": "SM_NES_DIP24",
        "mesh_dip20": "SM_NES_DIP20",
        "mesh_dip16": "SM_NES_DIP16",
        "mesh_dip14": "SM_NES_DIP14",
        "mesh_axial_resistor": "SM_NES_AxialResistor",
        "mesh_radial_cap": "SM_NES_RadialCap",
        "mesh_radial_cap_bulged": "SM_NES_RadialCapBulged",
        "mesh_ceramic_disc": "SM_NES_CeramicDisc",
        "mesh_ceramic_disc_p5": "SM_NES_CeramicDisc_P5",
        "mesh_trimmer_cap": "SM_NES_TrimmerCap",
        "mesh_tht_pad_circle": "SM_THT_Pad_Circle",
        "mesh_tht_pad_rect": "SM_THT_Pad_Rect",
        "mesh_tht_lead": "SM_THT_Lead",
        "mesh_axial_diode": "SM_NES_AxialDiode",
        "mesh_sip5": "SM_NES_SIP5",
        "mesh_sip7": "SM_NES_SIP7",
        "mesh_sip13": "SM_NES_SIP13",
        "mesh_axial_inductor": "SM_NES_AxialInductor",
        "mesh_transistor_to92": "SM_NES_TransistorTO92",
        "mesh_crystal_hc49": "SM_NES_CrystalHC49",
        "mesh_resonator_3pin": "SM_NES_Resonator3Pin",
        "mesh_cart_edge72": "SM_NES_CartEdge72",
        "mesh_exp_port48": "SM_NES_ExpPort48",
        "mesh_rf_module": "SM_NES_RFModule",
        "mesh_jst7": "SM_NES_JST7",
        "mesh_pwr_rst5": "SM_NES_PwrRst5",
    }
    for prop, mesh_name in board_mesh_map.items():
        if not set_if_has_prop(board, prop, meshes[mesh_name]):
            raise RuntimeError(f"Failed to set MotherboardActor property {prop} -> {mesh_name}")

    board_mat_map = {
        "pcb_material": mats["nes_pcb"],
        "axial_resistor_material": mats["axial_resistor"],
        "dip_body_material": mats["nes_dip"],
        "silver_metal_material": mats["chrome"],
        "gold_metal_material": mats["gold_pad"],
        "cap_healthy_material": mats["nes_cap_healthy"],
        "cap_fault_material": mats["nes_cap_fault"],
        "ceramic_disc_material": mats["nes_ceramic"],
        "diode_glass_material": mats["nes_diode"],
        "sip_yellow_material": mats["nes_sip"],
        "inductor_green_material": mats["nes_inductor"],
        "rf_box_material": mats["nes_rf_box"],
        "header_white_material": mats["nes_header_white"],
        "resonator_blue_material": mats["nes_resonator_blue"],
        "slot_plastic_material": mats["slot_plastic"],
        "scorch_mark_material": mats["nes_scorch"],
        "accent_amber_material": mats["nerv_amber"],
        "led_healthy_material": mats["led_healthy"],
        "led_fault_material": mats["led_fault"],
    }
    for prop, mat_obj in board_mat_map.items():
        if not set_if_has_prop(board, prop, mat_obj):
            raise RuntimeError(f"Failed to set MotherboardActor material property {prop}")

    asus_board_mesh_map = {
        "mesh_asus_pcb": "SM_ASUS_PCB",
        "mesh_asus_lga1700": "SM_ASUS_LGA1700",
        "mesh_asus_vrmio_shroud": "SM_ASUS_VRM_IO_Shroud",
        "mesh_asus_vrm_top_heatsink": "SM_ASUS_VRM_TopHeatsink",
        "mesh_asus_pch_armor": "SM_ASUS_PCH_Armor",
        "mesh_asus_m2_heatsink": "SM_ASUS_M2_Heatsink",
        "mesh_asus_ddr5_slot": "SM_ASUS_DDR5_Slot",
        "mesh_asus_pcie_safe_slot": "SM_ASUS_PCIe_SafeSlot",
        "mesh_asus_pciex1": "SM_ASUS_PCIe_x1",
        "mesh_asus_atx24": "SM_ASUS_ATX24",
        "mesh_asus_eps8": "SM_ASUS_EPS8",
        "mesh_asus_vrm_choke": "SM_ASUS_VRM_Choke",
        "mesh_asus_dr_mos": "SM_ASUS_DrMOS",
        "mesh_asus_solid_cap": "SM_ASUS_SolidCap",
        "mesh_asus_solid_cap_fault": "SM_ASUS_SolidCap_Fault",
        "mesh_asus_icqfp": "SM_ASUS_IC_QFP",
        "mesh_asus_icsoic8": "SM_ASUS_IC_SOIC8",
        "mesh_asus_smd_resistor": "SM_ASUS_SMD_Resistor",
        "mesh_asus_smd_cap": "SM_ASUS_SMD_Cap",
        "mesh_asus_smd_fuse": "SM_ASUS_SMD_Fuse",
        "mesh_asus_cmos_battery": "SM_ASUS_CMOS_Battery",
        "mesh_asus_sata_port": "SM_ASUS_SATA_Port",
        "mesh_asus_usb_header": "SM_ASUS_USB_Header",
        "mesh_asus_crystal_smd": "SM_ASUS_Crystal_SMD",
        "mesh_asus_test_pad": "SM_ASUS_TestPad",
    }
    for prop, mesh_name in asus_board_mesh_map.items():
        if not set_if_has_prop(board, prop, meshes[mesh_name]):
            raise RuntimeError(f"Failed to set MotherboardActor ASUS property {prop} -> {mesh_name}")

    asus_board_mat_map = {
        "asus_pcb_material": mats["asus_pcb"],
        "asus_heatsink_material": mats["asus_heatsink"],
        "asus_solid_cap_material": mats["asus_solid_cap"],
        "asus_solid_cap_fault_material": mats["asus_solid_cap_fault"],
        "asus_ic_top_material": mats["asus_ic_top"],
        "asus_choke_material": mats["asus_choke"],
        "asus_scorch_mark_material": mats["asus_scorch"],
        "asus_rog_accent_material": mats["asus_rog_accent"],
        "asus_polymer_material": mats["asus_polymer"],
        "asus_ceramic_tan_material": mats["asus_ceramic_tan"],
        "burn_scorch_material": mats["burn_scorch"],
        "burn_smoke_material": mats["burn_smoke"],
        "burn_spark_material": mats["burn_spark"],
        "charred_component_material": mats["charred_component"],
        "solder_joint_material": mats["solder_joint"],
        "through_hole_pad_material": mats["through_hole_pad"],
        "tht_lead_material": mats["tht_lead"],
        "flux_puddle_material": mats["flux_puddle"],
        "solder_droplet_material": mats["solder_droplet"],
        "tool_reticle_material": mats["tool_reticle_ring"],
    }
    for prop, mat_obj in asus_board_mat_map.items():
        if not set_if_has_prop(board, prop, mat_obj):
            raise RuntimeError(f"Failed to set MotherboardActor ASUS material property {prop}")

    refresh_actor(board)
    log("Spawned Motherboard_Main actor with both NES-001 and ASUS ROG STRIX Z790-E GAMING profiles.")

    # 5. Tightly focused Desk Lamp carving a pool of crisp neutral-warm light on the PCB
    lamp_class = unreal.load_class(None, "/Script/CircuitScraper.WorkbenchDeskLampActor")
    lamp = actor_sys.spawn_actor_from_class(lamp_class, unreal.Vector(-42.0, -20.0, -0.3), unreal.Rotator(0.0, 0.0, 0.0))
    lamp.set_actor_label("WorkbenchDeskLamp")
    lamp.set_editor_property("lamp_body_material", mats["lamp_metal"])
    lamp.set_editor_property("accent_metal_material", mats["dark_gunmetal"])
    lamp.set_editor_property("bulb_material", mats["bulb"])
    lamp.set_editor_property("default_lumens", 14.0)
    lamp.set_editor_property("lamp_temperature_k", 4600.0)
    lamp.set_editor_property("local_aim_target", unreal.Vector(44.0, 22.5, 0.37))
    spot = lamp.get_editor_property("key_spot_light")
    if spot:
        set_if_has_prop(spot, "inner_cone_angle", 26.0)
        set_if_has_prop(spot, "outer_cone_angle", 60.0)
    refresh_actor(lamp)
    log("Spawned WorkbenchDeskLamp actor (14 lm).")

    # 6. Balanced 4-Wall + Roof Lab Lighting (ALL explicitly ELightUnits.LUMENS — ZERO pink!)
    for label, ly in (("LabCeilingLightBack", -20.0), ("LabCeilingLightFront", 100.0)):
        cl = actor_sys.spawn_actor_from_class(unreal.RectLight, unreal.Vector(0.0, ly, 166.0), unreal.Rotator(-90.0, 0.0, 0.0))
        cl.set_actor_label(label)
        cc = cl.get_editor_property("rect_light_component")
        set_if_has_prop(cc, "mobility", unreal.ComponentMobility.MOVABLE)
        set_if_has_prop(cc, "intensity_units", unreal.LightUnits.LUMENS)
        set_if_has_prop(cc, "intensity", 125.0)
        set_if_has_prop(cc, "source_width", 180.0)
        set_if_has_prop(cc, "source_height", 24.0)
        set_if_has_prop(cc, "use_temperature", False)
        set_if_has_prop(cc, "light_color", unreal.Color(r=208, g=226, b=242, a=255))
        set_if_has_prop(cc, "cast_shadows", False)
        log(f"Spawned {label} (125 lm).")

    amber_pos = unreal.Vector(-24.0, -108.0, 86.0)
    amber_rot = unreal.MathLibrary.find_look_at_rotation(amber_pos, unreal.Vector(0.0, 0.0, 10.0))
    amber_rim = actor_sys.spawn_actor_from_class(unreal.RectLight, amber_pos, amber_rot)
    amber_rim.set_actor_label("TokyoStreetAmberRim")
    amber_rim.set_editor_property("tags", ["TokyoRim"])
    ac = amber_rim.get_editor_property("rect_light_component")
    set_if_has_prop(ac, "mobility", unreal.ComponentMobility.MOVABLE)
    set_if_has_prop(ac, "intensity_units", unreal.LightUnits.LUMENS)
    set_if_has_prop(ac, "intensity", 95.0)
    set_if_has_prop(ac, "source_width", 90.0)
    set_if_has_prop(ac, "source_height", 44.0)
    set_if_has_prop(ac, "use_temperature", False)
    set_if_has_prop(ac, "light_color", unreal.Color(r=255, g=115, b=24, a=255))
    set_if_has_prop(ac, "cast_shadows", True)
    log("Spawned TokyoStreetAmberRim (95 lm, window fill).")

    teal_pos = unreal.Vector(64.0, -104.0, 72.0)
    teal_rot = unreal.MathLibrary.find_look_at_rotation(teal_pos, unreal.Vector(12.0, 10.0, 10.0))
    teal_rim = actor_sys.spawn_actor_from_class(unreal.RectLight, teal_pos, teal_rot)
    teal_rim.set_actor_label("TokyoAlleyTealRim")
    teal_rim.set_editor_property("tags", ["TokyoRim"])
    tc = teal_rim.get_editor_property("rect_light_component")
    set_if_has_prop(tc, "mobility", unreal.ComponentMobility.MOVABLE)
    set_if_has_prop(tc, "intensity_units", unreal.LightUnits.LUMENS)
    set_if_has_prop(tc, "intensity", 65.0)
    set_if_has_prop(tc, "source_width", 70.0)
    set_if_has_prop(tc, "source_height", 36.0)
    set_if_has_prop(tc, "use_temperature", False)
    set_if_has_prop(tc, "light_color", unreal.Color(r=22, g=180, b=220, a=255))
    set_if_has_prop(tc, "cast_shadows", False)
    log("Spawned TokyoAlleyTealRim (65 lm).")

    red_glow = actor_sys.spawn_actor_from_class(unreal.PointLight, unreal.Vector(42.0, -18.0, 10.0), unreal.Rotator(0.0, 0.0, 0.0))
    red_glow.set_actor_label("NervRedConsoleGlow")
    rc = red_glow.get_editor_property("point_light_component")
    set_if_has_prop(rc, "mobility", unreal.ComponentMobility.MOVABLE)
    set_if_has_prop(rc, "intensity_units", unreal.LightUnits.LUMENS)
    set_if_has_prop(rc, "intensity", 8.0)
    set_if_has_prop(rc, "use_temperature", False)
    set_if_has_prop(rc, "light_color", unreal.Color(r=255, g=20, b=12, a=255))
    set_if_has_prop(rc, "attenuation_radius", 55.0)
    set_if_has_prop(rc, "cast_shadows", False)
    log("Spawned NervRedConsoleGlow (8 lm).")

    sky_light = actor_sys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 120.0), unreal.Rotator(0.0, 0.0, 0.0))
    sky_light.set_actor_label("TokyoDarkSkyLight")
    sc = sky_light.get_editor_property("light_component")
    set_if_has_prop(sc, "mobility", unreal.ComponentMobility.MOVABLE)
    set_if_has_prop(sc, "real_time_capture", False)
    set_if_has_prop(sc, "intensity", 0.55)
    set_if_has_prop(sc, "light_color", unreal.Color(r=90, g=118, b=150, a=255))
    log("Spawned TokyoDarkSkyLight (0.55).")

    # Soft wall-wash fill so all 4 walls and roof beams stay clearly legible without blowing out the PCB.
    wall_fill = actor_sys.spawn_actor_from_class(unreal.PointLight, unreal.Vector(0.0, 95.0, 128.0), unreal.Rotator(0.0, 0.0, 0.0))
    wall_fill.set_actor_label("LabRoomAmbientFill")
    wfc = wall_fill.get_editor_property("point_light_component")
    set_if_has_prop(wfc, "mobility", unreal.ComponentMobility.MOVABLE)
    set_if_has_prop(wfc, "intensity_units", unreal.LightUnits.LUMENS)
    set_if_has_prop(wfc, "intensity", 240.0)
    set_if_has_prop(wfc, "use_temperature", False)
    set_if_has_prop(wfc, "light_color", unreal.Color(r=165, g=192, b=218, a=255))
    set_if_has_prop(wfc, "attenuation_radius", 520.0)
    set_if_has_prop(wfc, "cast_shadows", False)
    log("Spawned LabRoomAmbientFill (240 lm).")

    ppv = actor_sys.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    ppv.set_actor_label("WorkbenchPostProcess")
    set_if_has_prop(ppv, "unbound", True)
    settings = ppv.get_editor_property("settings")
    set_if_has_prop(settings, "override_auto_exposure_min_brightness", True)
    set_if_has_prop(settings, "auto_exposure_min_brightness", 1.0)
    set_if_has_prop(settings, "override_auto_exposure_max_brightness", True)
    set_if_has_prop(settings, "auto_exposure_max_brightness", 1.0)
    set_if_has_prop(settings, "override_auto_exposure_bias", True)
    set_if_has_prop(settings, "auto_exposure_bias", -0.55)
    set_if_has_prop(settings, "override_bloom_intensity", True)
    set_if_has_prop(settings, "bloom_intensity", 0.42)
    set_if_has_prop(settings, "override_vignette_intensity", True)
    set_if_has_prop(settings, "vignette_intensity", 0.35)
    ppv.set_editor_property("settings", settings)
    log("Spawned WorkbenchPostProcess.")

    ps = actor_sys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    ps.set_actor_label("WorkbenchPlayerStart")

    if not level_sys.save_current_level():
        raise RuntimeError(f"Failed to save level at {LEVEL_PATH}")

    unreal.EditorAssetLibrary.save_directory("/Game", only_if_is_dirty=False, recursive=True)

    # Remove obsolete pink/previous-pass material assets after the new level is saved.
    for old_name in (
        "MI_NeonMagenta",
        "MI_NeonCyan",
        "MI_CRTDisplay",
        "MI_BenchGunmetal",
        "MI_ConcreteWall",
        "MI_ChassisDark",
        "MI_ShopBackdrop",
        "MI_WorkbenchWood",
    ):
        old_path = f"{MATERIALS_DIR}/{old_name}"
        if unreal.EditorAssetLibrary.does_asset_exist(old_path):
            unreal.EditorAssetLibrary.delete_asset(old_path)
            log(f"Removed obsolete asset: {old_path}")

    log(f"Saved level {LEVEL_PATH} and all /Game assets.")


def main() -> None:
    textures = import_textures()
    meshes = import_meshes()
    mats = build_materials(textures)
    build_level(mats, meshes)
    log("Build complete.")


if __name__ == "__main__":
    main()
