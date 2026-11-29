# 08-1 1차 결과 소 8종용 기본 소 메시, 세부 메시, 품종 파츠 메시, 털·무늬 머티리얼, BP_ELB_DisplayCow를 준비한다.
# 기본 실행은 변경 없이 작업 대상만 출력하는 미리보기다.
# 정식 빌드 후 에디터를 닫고 아래처럼 --apply로 적용한다:
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi

import math
import os
import struct
import sys
import zlib

import unreal as ue

APPLY = "--apply" in sys.argv[1:] or "--apply" in " ".join(sys.argv)

# --new-only를 함께 주면 아직 없는 메시·머티리얼만 만들고 기존 에셋과 Blueprint는 건드리지 않는다.
NEW_ONLY = "--new-only" in sys.argv[1:] or "--new-only" in " ".join(sys.argv)
PROJECT_DIR = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
MESH_DIR = "/Game/Meshes"
MAT_DIR = "/Game/Materials"
BP_DIR = "/Game/Blueprints"

VERTEX_COLOR_MAT = "/Game/Materials/M_ELB_CowPartColors"
COAT_MASTER_MAT = "/Game/Materials/M_ELB_CowCoat"
DISPLAY_COW_BP = "/Game/Blueprints/BP_ELB_DisplayCow"
GAME_MODE_BP = "/Game/Blueprints/BP_ELB_GameMode"
COW_TABLE_ASSET = "/Game/Data/DT_Cows"


def log(msg):
    ue.log(f"[08-1] {msg}")


def write_png_rgba(filepath, width, height, pixel_fn):
    """외부 라이브러리 없이 RGBA PNG 파일을 생성한다."""
    os.makedirs(os.path.dirname(filepath), exist_ok=True)
    raw_rows = bytearray()
    for y in range(height):
        raw_rows.append(0)  # filter type 0
        v = y / float(height)
        for x in range(width):
            u = x / float(width)
            r, g, b, a = pixel_fn(u, v)
            raw_rows.extend((r, g, b, a))

    def chunk(tag, data):
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw_rows), 9)) + chunk(b"IEND", b"")
    with open(filepath, "wb") as f:
        f.write(png)


def holstein_pixel(u, v):
    """흰 바탕에 둥글고 뚜렷한 흑백 젖소 얼룩무늬를 만든다."""
    spots = [
        (0.18, 0.24, 0.15, 1.2, 0.9),
        (0.56, 0.20, 0.18, 0.9, 1.3),
        (0.84, 0.42, 0.14, 1.1, 1.0),
        (0.32, 0.62, 0.19, 1.3, 0.85),
        (0.72, 0.76, 0.16, 0.95, 1.2),
        (0.12, 0.84, 0.13, 1.1, 1.1),
        (0.48, 0.90, 0.12, 1.0, 1.0),
    ]
    field = 0.0
    wobble = 0.028 * math.sin(u * math.tau * 3.0) * math.cos(v * math.tau * 2.0)
    for cx, cy, rad, sx, sy in spots:
        for ox in (-1.0, 0.0, 1.0):
            for oy in (-1.0, 0.0, 1.0):
                dx = (u - (cx + ox)) * sx
                dy = (v - (cy + oy)) * sy
                d = math.sqrt(dx * dx + dy * dy) + wobble
                if d < rad * 1.4:
                    field += max(0.0, 1.0 - (d / rad) ** 2)
    if field > 0.42:
        return (22, 22, 25, 255)
    return (248, 248, 246, 255)


def wagyu_pixel(u, v):
    """짙은 검은 털 바탕에 선명한 분홍·흰 마블링 결 무늬를 만든다."""
    tau = math.tau
    w1 = math.sin(u * tau * 3.0 + 0.7 * math.sin(v * tau * 2.0)) + 0.55 * math.cos(v * tau * 4.0 - u * tau * 2.0)
    w2 = math.sin((u + v) * tau * 5.0 + 0.6 * math.cos((u - v) * tau * 3.0))
    vein1 = abs(w1)
    vein2 = abs(w2)
    if vein1 < 0.16 or vein2 < 0.11:
        t = 1.0 - min(vein1 / 0.16, vein2 / 0.11)
        r = int(195 + 52 * t)
        g = int(140 + 75 * t)
        b = int(148 + 72 * t)
        return (r, g, b, 255)
    return (24, 22, 25, 255)


def ensure_pattern_texture(asset_name, pixel_fn):
    asset_path = f"{MAT_DIR}/{asset_name}"
    log(f"무늬 텍스처: {asset_path}")
    if not APPLY:
        return None
    if ue.EditorAssetLibrary.does_asset_exist(asset_path):
        return ue.load_asset(asset_path)

    temp_png = os.path.join(PROJECT_DIR, "Saved", "Temp", f"{asset_name}.png")
    write_png_rgba(temp_png, 256, 256, pixel_fn)

    task = ue.AssetImportTask()
    task.set_editor_property("filename", temp_png)
    task.set_editor_property("destination_path", MAT_DIR)
    task.set_editor_property("destination_name", asset_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = ue.load_asset(asset_path)
    if tex is None:
        raise RuntimeError(f"텍스처 가져오기 실패: {asset_path}")
    return tex


def ensure_vertex_color_material():
    log(f"세부 버텍스 색 머티리얼: {VERTEX_COLOR_MAT}")
    if not APPLY:
        return None
    if ue.EditorAssetLibrary.does_asset_exist(VERTEX_COLOR_MAT):
        return ue.load_asset(VERTEX_COLOR_MAT)
    folder, name = VERTEX_COLOR_MAT.rsplit("/", 1)
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    editor = ue.MaterialEditingLibrary
    colors = editor.create_material_expression(mat, ue.MaterialExpressionVertexColor, -280, 0)
    editor.connect_material_property(colors, "", ue.MaterialProperty.MP_BASE_COLOR)
    editor.recompile_material(mat)
    ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
    return mat


def ensure_coat_master_material():
    log(f"털·무늬 기준 머티리얼: {COAT_MASTER_MAT}")
    if not APPLY:
        return None
    if ue.EditorAssetLibrary.does_asset_exist(COAT_MASTER_MAT):
        return ue.load_asset(COAT_MASTER_MAT)

    folder, name = COAT_MASTER_MAT.rsplit("/", 1)
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    editor = ue.MaterialEditingLibrary

    coat_color = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -480, -80)
    coat_color.set_editor_property("parameter_name", "CoatColor")
    coat_color.set_editor_property("default_value", ue.LinearColor(1.0, 1.0, 1.0, 1.0))

    coat_tex = editor.create_material_expression(mat, ue.MaterialExpressionTextureSampleParameter2D, -480, 140)
    coat_tex.set_editor_property("parameter_name", "CoatTexture")
    coat_tex.set_editor_property("texture", ue.load_asset("/Engine/EngineResources/WhiteSquareTexture"))

    mul = editor.create_material_expression(mat, ue.MaterialExpressionMultiply, -180, 0)
    editor.connect_material_expressions(coat_color, "", mul, "A")
    editor.connect_material_expressions(coat_tex, "", mul, "B")
    editor.connect_material_property(mul, "", ue.MaterialProperty.MP_BASE_COLOR)

    roughness = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -180, 200)
    roughness.set_editor_property("r", 0.85)
    editor.connect_material_property(roughness, "", ue.MaterialProperty.MP_ROUGHNESS)

    editor.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError(f"머티리얼 저장 실패: {COAT_MASTER_MAT}")
    return mat


def ensure_coat_instance(name, master_mat, rgb, tex_asset=None):
    path = f"{MAT_DIR}/{name}"
    log(f"품종 머티리얼 인스턴스: {path}")
    if not APPLY:
        return None
    editor = ue.MaterialEditingLibrary
    if ue.EditorAssetLibrary.does_asset_exist(path):
        mi = ue.load_asset(path)
        if NEW_ONLY:
            return mi
    else:
        mi = ue.AssetToolsHelpers.get_asset_tools().create_asset(
            name, MAT_DIR, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew()
        )
    editor.set_material_instance_parent(mi, master_mat)
    editor.set_material_instance_vector_parameter_value(mi, "CoatColor", ue.LinearColor(*rgb, 1.0))
    if tex_asset is not None:
        editor.set_material_instance_texture_parameter_value(mi, "CoatTexture", tex_asset)
    editor.update_material_instance(mi)
    if not ue.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False):
        raise RuntimeError(f"머티리얼 인스턴스 저장 실패: {path}")
    return mi


def append_colored(mesh, piece, rgb=(1.0, 1.0, 1.0)):
    ue.GeometryScript_VertexColors.set_mesh_constant_vertex_color(
        piece, ue.LinearColor(*rgb, 1.0), ue.GeometryScriptColorFlags()
    )
    ue.GeometryScript_MeshEdits.append_mesh(mesh, piece, ue.Transform())


def add_oval(mesh, center, radii, rgb=(1.0, 1.0, 1.0), rot=(0.0, 0.0, 0.0)):
    t = ue.Transform()
    t.translation = ue.Vector(*center)
    t.scale3d = ue.Vector(*radii)
    t.rotation = ue.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]).quaternion()
    piece = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_sphere_lat_long(piece, ue.GeometryScriptPrimitiveOptions(), t, 1.0, 8, 14)
    append_colored(mesh, piece, rgb)


def add_box(mesh, center, dims, rgb=(1.0, 1.0, 1.0), rot=(0.0, 0.0, 0.0)):
    t = ue.Transform()
    t.translation = ue.Vector(center[0], center[1], center[2] - dims[2] * 0.5)
    t.rotation = ue.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]).quaternion()
    piece = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_box(
        piece, ue.GeometryScriptPrimitiveOptions(), t, dims[0], dims[1], dims[2], 2, 2, 2
    )
    append_colored(mesh, piece, rgb)


def add_taper(mesh, start, end, base_r, tip_r, rgb=(1.0, 1.0, 1.0)):
    direction = ue.Vector(*end) - ue.Vector(*start)
    t = ue.Transform()
    t.translation = ue.Vector(*start)
    t.rotation = ue.MathLibrary.make_rot_from_z(direction).quaternion()
    piece = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_cone(
        piece, ue.GeometryScriptPrimitiveOptions(), t, base_r, tip_r, direction.length(), 10, 1
    )
    append_colored(mesh, piece, rgb)


def sculpt_cow_base(mesh):
    """모든 품종이 공유하는 네 발 달린 로우폴리 기본 소 몸통·다리·목·머리·꼬리."""
    # 몸통(둥근 통 모양)
    add_box(mesh, (0, 0, 60), (68, 46, 40))
    add_oval(mesh, (30, 0, 60), (22, 25, 22))
    add_oval(mesh, (-32, 0, 61), (21, 25, 22))
    add_oval(mesh, (0, 0, 62), (38, 27, 23))

    # 네 다리(발굽 위 Z=7 ~ 몸통 아래 Z=44)
    for x in (30, -30):
        for y in (-16, 16):
            add_taper(mesh, (x, y, 7), (x, y, 45), 6.2, 8.8)

    # 목과 머리(+X 방향)
    add_taper(mesh, (32, 0, 64), (56, 0, 82), 16.5, 13.5)
    add_oval(mesh, (65, 0, 85), (19, 17.5, 16.5))

    # 꼬리
    add_taper(mesh, (-48, 0, 73), (-58, 3, 52), 3.6, 2.6)
    add_taper(mesh, (-58, 3, 52), (-61, 5, 32), 2.6, 2.0)
    add_oval(mesh, (-62, 5, 28), (4.5, 4.5, 6.5))


def sculpt_cow_details(mesh):
    """품종이 바뀌어도 유지되는 분홍 주둥이, 콧구멍, 눈, 네 발굽."""
    add_oval(mesh, (80, 0, 80), (9.5, 14.5, 9.5), (0.93, 0.50, 0.55))
    for side in (-1, 1):
        add_oval(mesh, (88.0, side * 5.6, 81.5), (1.8, 2.7, 2.4), (0.20, 0.08, 0.09))
        add_oval(mesh, (77.0, side * 12.2, 90.5), (3.6, 3.6, 3.6), (0.02, 0.02, 0.02))
    for x in (30, -30):
        for y in (-16, 16):
            add_taper(mesh, (x, y, 0), (x, y, 7.5), 6.8, 6.2, (0.12, 0.11, 0.10))


def sculpt_ears_standard(mesh):
    for side in (-1, 1):
        add_oval(mesh, (62, side * 23, 89), (5.0, 12.5, 5.5), rot=(0, 0, side * 12))


def sculpt_ears_droopy(mesh):
    """기르(혹소)의 아래로 길게 처진 큰 귀."""
    for side in (-1, 1):
        add_taper(mesh, (62, side * 16, 87), (64, side * 23, 68), 6.0, 8.5)
        add_oval(mesh, (64, side * 24, 61), (6.0, 7.5, 13.5), rot=(0, 0, side * -10))


def sculpt_horns_short(mesh):
    ivory = (0.84, 0.74, 0.52)
    for side in (-1, 1):
        add_taper(mesh, (60, side * 10, 97), (62, side * 16, 116), 4.8, 0.9, ivory)


def sculpt_horns_short_dark(mesh):
    dark = (0.17, 0.15, 0.14)
    for side in (-1, 1):
        add_taper(mesh, (60, side * 12, 96), (62, side * 20, 108), 5.0, 3.0, dark)
        add_taper(mesh, (62, side * 20, 108), (64, side * 18, 120), 3.0, 0.8, dark)


def sculpt_horns_wide(mesh):
    """하이랜드의 좌우로 넓게 뻗어 끝이 솟은 큰 뿔."""
    horn = (0.86, 0.75, 0.54)
    tip = (0.28, 0.22, 0.18)
    for side in (-1, 1):
        add_taper(mesh, (61, side * 11, 96), (63, side * 32, 95), 5.8, 3.8, horn)
        add_taper(mesh, (63, side * 32, 95), (68, side * 46, 106), 3.8, 2.2, horn)
        add_taper(mesh, (68, side * 46, 106), (72, side * 52, 121), 2.2, 0.7, tip)


def sculpt_horns_curved_back(mesh):
    """물소의 뒤로 크게 휘어지는 초승달 모양 어두운 큰 뿔."""
    slate = (0.15, 0.16, 0.18)
    for side in (-1, 1):
        add_taper(mesh, (60, side * 11, 95), (52, side * 31, 97), 6.5, 4.8, slate)
        add_taper(mesh, (52, side * 31, 97), (35, side * 38, 103), 4.8, 3.1, slate)
        add_taper(mesh, (35, side * 38, 103), (18, side * 27, 113), 3.1, 0.9, slate)


def sculpt_hump_shoulder(mesh):
    """아메리칸 버팔로의 우람한 어깨 혹."""
    add_oval(mesh, (24, 0, 84), (25, 22, 21))
    add_oval(mesh, (8, 0, 79), (20, 20, 14))


def sculpt_shaggy_mane(mesh):
    """아메리칸 버팔로의 머리·목·앞가슴을 덮는 덥수룩한 갈색 털."""
    wool = (0.045, 0.022, 0.012)
    add_oval(mesh, (65, 0, 96), (16, 18, 12), wool)
    add_oval(mesh, (46, 0, 74), (22, 26, 26), wool)
    add_oval(mesh, (34, 0, 56), (22, 29, 24), wool)
    add_taper(mesh, (68, 0, 74), (70, 0, 54), 8.5, 3.0, wool)


def sculpt_hump_back(mesh):
    """기르(혹소)의 등 위쪽에 둥글게 솟은 혹."""
    add_oval(mesh, (16, 0, 91), (16, 13.5, 18), rot=(-10, 0, 0))


def sculpt_long_coat(mesh):
    """하이랜드의 몸통 옆과 배 아래까지 내려오는 긴 털 치마."""
    for side in (-1, 1):
        for x in (-28, -8, 12, 28):
            add_taper(mesh, (x, side * 22, 58), (x, side * 26, 16), 14.0, 9.5)
    add_box(mesh, (0, 0, 36), (70, 52, 26))
    add_oval(mesh, (42, 0, 62), (18, 25, 24))


def sculpt_forelock(mesh):
    """하이랜드의 이마와 눈 위를 덮는 복슬한 앞머리."""
    add_oval(mesh, (72, 0, 96), (13, 16, 9))
    for y in (-8, 0, 8):
        add_taper(mesh, (74, y, 95), (83, y * 0.85, 84), 6.8, 3.2)


def sculpt_udder(mesh):
    """홀스타인 젖소의 분홍 젖통."""
    pink = (0.94, 0.66, 0.70)
    add_oval(mesh, (-18, 0, 37), (12, 13, 9), pink)


def sculpt_cowbell(mesh):
    """브라운 스위스의 붉은 목줄과 큰 놋쇠 소방울."""
    strap, brass = (0.60, 0.08, 0.07), (0.86, 0.62, 0.16)
    # 목(32,64)→(56,82)에 수직인 고리
    ring = []
    for k in range(14):
        a = 6.2831853 * k / 14
        r = 18.5
        u, v = r * ue.MathLibrary.cos(a), r * ue.MathLibrary.sin(a)
        ring.append((44 - 0.6 * v, u, 73 + 0.8 * v))
    for k in range(14):
        add_taper(mesh, ring[k], ring[(k + 1) % 14], 3.4, 3.4, strap)
    add_taper(mesh, (55, 0, 57), (55, 0, 53), 2.2, 2.2, strap)
    add_taper(mesh, (56, 0, 38), (56, 0, 53), 10.5, 6.5, brass)
    add_taper(mesh, (56, 0, 36), (56, 0, 39), 11.5, 10.5, (0.72, 0.48, 0.10))
    add_oval(mesh, (56, 0, 35), (3.2, 3.2, 3.6), (0.30, 0.20, 0.10))


def sculpt_muscle_bulk(mesh):
    """샤롤레의 두툼한 어깨·가슴·엉덩이 근육."""
    for side in (-1, 1):
        add_oval(mesh, (28, side * 15, 60), (23, 14, 23))
        add_oval(mesh, (-30, side * 14, 58), (24, 15, 24))
        add_oval(mesh, (30, side * 17, 42), (11, 9.5, 14))
        add_oval(mesh, (-30, side * 17, 42), (12, 10, 15))
    add_oval(mesh, (42, 0, 54), (17, 20, 20))
    add_oval(mesh, (48, 0, 80), (16, 17, 15))
    add_oval(mesh, (70, 0, 99), (8, 10, 5))


def sculpt_horns_sharp(mesh):
    """투우의 앞으로 휘어 솟은 길고 날카로운 뿔."""
    horn, tip = (0.88, 0.82, 0.66), (0.06, 0.05, 0.05)
    for side in (-1, 1):
        add_taper(mesh, (60, side * 11, 96), (64, side * 30, 101), 5.2, 4.0, horn)
        add_taper(mesh, (64, side * 30, 101), (80, side * 36, 112), 4.0, 2.4, horn)
        add_taper(mesh, (80, side * 36, 112), (96, side * 31, 126), 2.4, 0.4, tip)


def sculpt_ears_long(mesh):
    """넬로레의 옆으로 길게 뻗어 늘어진 잎 모양 귀."""
    for side in (-1, 1):
        add_taper(mesh, (62, side * 14, 91), (63, side * 29, 82), 4.5, 7.5)
        add_taper(mesh, (63, side * 29, 82), (65, side * 41, 64), 7.5, 2.0)


def sculpt_yak_skirt(mesh):
    """야크의 바닥까지 닿는 긴 털과 북슬북슬한 꼬리, 어깨 털."""
    for side in (-1, 1):
        for x in (-34, -20, -6, 8, 22, 34):
            add_taper(mesh, (x, side * 21, 62), (x, side * 27, 3), 11.5, 8.0)
    for y in (-14, 0, 14):
        add_taper(mesh, (-44, y, 62), (-50, y, 4), 11.0, 8.0)
        add_taper(mesh, (42, y, 60), (46, y, 6), 11.0, 7.5)
    add_oval(mesh, (20, 0, 84), (24, 22, 16))
    add_oval(mesh, (48, 0, 70), (18, 22, 20))
    add_taper(mesh, (-54, 3, 66), (-62, 5, 10), 5.0, 11.0)


def sculpt_horns_yak(mesh):
    """야크의 옆으로 나와 위로 크게 휘어 오른 회색 뿔."""
    grey, tip = (0.42, 0.40, 0.38), (0.16, 0.15, 0.15)
    for side in (-1, 1):
        add_taper(mesh, (60, side * 11, 96), (60, side * 30, 100), 5.6, 4.6, grey)
        add_taper(mesh, (60, side * 30, 100), (63, side * 40, 116), 4.6, 3.2, grey)
        add_taper(mesh, (63, side * 40, 116), (68, side * 34, 134), 3.2, 0.6, tip)


MESH_SPECS = [
    ("SM_ELB_CowBase", sculpt_cow_base, "coat"),
    ("SM_ELB_CowDetails", sculpt_cow_details, "vertex"),
    ("SM_ELB_Breed_EarsStandard", sculpt_ears_standard, "coat"),
    ("SM_ELB_Breed_EarsDroopy", sculpt_ears_droopy, "coat"),
    ("SM_ELB_Breed_HornsShort", sculpt_horns_short, "vertex"),
    ("SM_ELB_Breed_HornsShortDark", sculpt_horns_short_dark, "vertex"),
    ("SM_ELB_Breed_HornsWide", sculpt_horns_wide, "vertex"),
    ("SM_ELB_Breed_HornsCurvedBack", sculpt_horns_curved_back, "vertex"),
    ("SM_ELB_Breed_HumpShoulder", sculpt_hump_shoulder, "coat"),
    ("SM_ELB_Breed_ShaggyMane", sculpt_shaggy_mane, "vertex"),
    ("SM_ELB_Breed_HumpBack", sculpt_hump_back, "coat"),
    ("SM_ELB_Breed_LongCoat", sculpt_long_coat, "coat"),
    ("SM_ELB_Breed_Forelock", sculpt_forelock, "coat"),
    ("SM_ELB_Breed_Udder", sculpt_udder, "vertex"),
    ("SM_ELB_Breed_Cowbell", sculpt_cowbell, "vertex"),
    ("SM_ELB_Breed_MuscleBulk", sculpt_muscle_bulk, "coat"),
    ("SM_ELB_Breed_HornsSharp", sculpt_horns_sharp, "vertex"),
    ("SM_ELB_Breed_EarsLong", sculpt_ears_long, "coat"),
    ("SM_ELB_Breed_YakSkirt", sculpt_yak_skirt, "coat"),
    ("SM_ELB_Breed_HornsYak", sculpt_horns_yak, "vertex"),
]


def ensure_static_mesh(asset_name, sculpt_fn, material):
    path = f"{MESH_DIR}/{asset_name}"
    log(f"정적 메시: {path}")
    if not APPLY:
        return None
    if ue.EditorAssetLibrary.does_asset_exist(path):
        mesh = ue.load_asset(path)
        if not NEW_ONLY and mesh.get_material(0) != material:
            mesh.set_material(0, material)
            ue.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
        return mesh

    geometry = ue.DynamicMesh()
    sculpt_fn(geometry)
    ue.GeometryScript_Normals.set_per_face_normals(geometry)
    options = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.enable_collision = False
    mesh, outcome = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(geometry, path, options)
    if outcome != ue.GeometryScriptOutcomePins.SUCCESS:
        raise RuntimeError(f"정적 메시 생성 실패: {path}")
    mesh.set_material(0, material)
    if not ue.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"정적 메시 저장 실패: {path}")
    return mesh


def ensure_display_cow_blueprint(base_mesh, detail_mesh, coat_master):
    log(f"표시용 소 Blueprint: {DISPLAY_COW_BP} -> {GAME_MODE_BP}.display_cow_class")
    if not APPLY:
        return

    if ue.EditorAssetLibrary.does_asset_exist(DISPLAY_COW_BP):
        bp = ue.load_asset(DISPLAY_COW_BP)
    else:
        factory = ue.BlueprintFactory()
        factory.set_editor_property("parent_class", ue.ELB_DisplayCow.static_class())
        bp = ue.AssetToolsHelpers.get_asset_tools().create_asset("BP_ELB_DisplayCow", BP_DIR, ue.Blueprint, factory)

    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    cdo = ue.get_default_object(bp.generated_class())
    cdo.set_editor_property("base_cow_mesh", base_mesh)
    cdo.set_editor_property("detail_cow_mesh", detail_mesh)
    cdo.set_editor_property("coat_slot_material", coat_master)
    if ue.EditorAssetLibrary.does_asset_exist(COW_TABLE_ASSET):
        cdo.set_editor_property("cow_table", ue.load_asset(COW_TABLE_ASSET))
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    if not ue.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False):
        raise RuntimeError(f"Blueprint 저장 실패: {DISPLAY_COW_BP}")

    gm_bp = ue.load_asset(GAME_MODE_BP)
    gm_cdo = ue.get_default_object(gm_bp.generated_class())
    gm_cdo.set_editor_property("display_cow_class", bp.generated_class())
    ue.BlueprintEditorLibrary.compile_blueprint(gm_bp)
    if not ue.EditorAssetLibrary.save_loaded_asset(gm_bp, only_if_is_dirty=False):
        raise RuntimeError(f"게임 모드 Blueprint 저장 실패: {GAME_MODE_BP}")


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    tex_holstein = ensure_pattern_texture("T_ELB_Pattern_Holstein", holstein_pixel)
    tex_wagyu = ensure_pattern_texture("T_ELB_Pattern_Wagyu", wagyu_pixel)
    vcol_mat = ensure_vertex_color_material()
    coat_master = ensure_coat_master_material()

    coat_specs = [
        ("MI_ELB_Coat_Holstein", (1.0, 1.0, 1.0), tex_holstein),
        ("MI_ELB_Coat_Hanwoo", (0.72, 0.36, 0.10), None),
        ("MI_ELB_Coat_Wagyu", (1.0, 1.0, 1.0), tex_wagyu),
        ("MI_ELB_Coat_AmericanBuffalo", (0.11, 0.05, 0.025), None),
        ("MI_ELB_Coat_Highland", (0.68, 0.22, 0.04), None),
        ("MI_ELB_Coat_Gir", (0.48, 0.16, 0.10), None),
        ("MI_ELB_Coat_WaterBuffalo", (0.07, 0.08, 0.10), None),
        ("MI_ELB_Coat_Chianina", (0.95, 0.94, 0.91), None),
        ("MI_ELB_Coat_BrownSwiss", (0.30, 0.23, 0.17), None),
        ("MI_ELB_Coat_Charolais", (0.90, 0.76, 0.52), None),
        ("MI_ELB_Coat_ToroBravo", (0.022, 0.020, 0.022), None),
        ("MI_ELB_Coat_Nelore", (0.80, 0.82, 0.85), None),
        ("MI_ELB_Coat_Yak", (0.075, 0.045, 0.032), None),
    ]
    for mi_name, rgb, tex in coat_specs:
        ensure_coat_instance(mi_name, coat_master, rgb, tex)

    built_meshes = {}
    for mesh_name, sculpt_fn, mat_kind in MESH_SPECS:
        target_mat = coat_master if mat_kind == "coat" else vcol_mat
        built_meshes[mesh_name] = ensure_static_mesh(mesh_name, sculpt_fn, target_mat)

    if not NEW_ONLY:
        ensure_display_cow_blueprint(
            built_meshes.get("SM_ELB_CowBase"),
            built_meshes.get("SM_ELB_CowDetails"),
            coat_master,
        )
    log("완료")


main()
