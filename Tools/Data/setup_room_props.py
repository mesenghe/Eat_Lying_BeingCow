# 09-2 원룸의 로우폴리 가구·소품 메시 4종(식탁, 침대, 소파, 창문)을 제작하고 BP_Table·BP_Bed·BP_Sofa 및 L_Room에 반영한다.
# 기본 실행은 변경 없이 작업 대상만 출력하는 미리보기다.
# 정식 빌드 후 에디터를 닫고 아래처럼 --apply로 적용한다:
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi

import sys
import unreal as ue

APPLY = "--apply" in sys.argv[1:] or "--apply" in " ".join(sys.argv)
REBUILD_MESHES = "--rebuild" in sys.argv[1:] or "--rebuild" in " ".join(sys.argv)

MESH_DIR = "/Game/Meshes"
VERTEX_COLOR_MAT = "/Game/Materials/M_ELB_CowPartColors"
LEVEL_PATH = "/Game/Maps/L_Room"

TABLE_MESH_PATH = f"{MESH_DIR}/SM_ELB_Table"
BED_MESH_PATH = f"{MESH_DIR}/SM_ELB_Bed"
SOFA_MESH_PATH = f"{MESH_DIR}/SM_ELB_Sofa"
WINDOW_MESH_PATH = f"{MESH_DIR}/SM_ELB_Window"

FURNITURE_BLUEPRINTS = [
    ("/Game/Blueprints/BP_Table", TABLE_MESH_PATH, None),
    ("/Game/Blueprints/BP_Bed", BED_MESH_PATH, (-4.0, 0.0, 49.0)),
    ("/Game/Blueprints/BP_Sofa", SOFA_MESH_PATH, (-4.0, -8.0, 42.0)),
]

# 북쪽 벽(X=+400 안쪽 면) 빈 공간에 고정 카메라를 바라보도록 창문을 건다.
WINDOW_LABEL = "Window"
WINDOW_LOCATION = (399.0, -90.0, 90.0)
WINDOW_ROTATION = (0.0, 180.0, 0.0)  # (pitch, yaw, roll)


def log(msg):
    ue.log(f"[09-2] {msg}")


def prim_opts():
    return ue.GeometryScriptPrimitiveOptions()


def color_piece(piece, rgb):
    ue.GeometryScript_VertexColors.set_mesh_constant_vertex_color(
        piece, ue.LinearColor(rgb[0], rgb[1], rgb[2], 1.0), ue.GeometryScriptColorFlags()
    )


def add_piece(target, piece, loc=(0.0, 0.0, 0.0), rot=(0.0, 0.0, 0.0), scale=(1.0, 1.0, 1.0), rgb=(1.0, 1.0, 1.0)):
    color_piece(piece, rgb)
    t = ue.Transform()
    t.translation = ue.Vector(loc[0], loc[1], loc[2])
    t.rotation = ue.Rotator(roll=rot[2], pitch=rot[0], yaw=rot[1]).quaternion()
    t.scale3d = ue.Vector(scale[0], scale[1], scale[2])
    ue.GeometryScript_MeshEdits.append_mesh(target, piece, t)


def add_box(target, center, dims, rgb, rot=(0.0, 0.0, 0.0)):
    p = ue.DynamicMesh()
    t = ue.Transform()
    t.translation = ue.Vector(0.0, 0.0, -dims[2] * 0.5)
    ue.GeometryScript_Primitives.append_box(p, prim_opts(), t, dims[0], dims[1], dims[2], 1, 1, 1)
    add_piece(target, p, loc=center, rot=rot, rgb=rgb)


def add_cyl(target, base_center, radius, height, rgb, rot=(0.0, 0.0, 0.0), radial_steps=14):
    p = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_cylinder(p, prim_opts(), ue.Transform(), radius, height, radial_steps, 1)
    add_piece(target, p, loc=base_center, rot=rot, rgb=rgb)


def add_cone(target, base_center, base_r, tip_r, height, rgb, rot=(0.0, 0.0, 0.0), radial_steps=14):
    p = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_cone(p, prim_opts(), ue.Transform(), base_r, tip_r, height, radial_steps, 1)
    add_piece(target, p, loc=base_center, rot=rot, rgb=rgb)


def add_sphere(target, center, radii, rgb, rot=(0.0, 0.0, 0.0), steps_phi=8, steps_theta=14):
    p = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_sphere_lat_long(p, prim_opts(), ue.Transform(), 1.0, steps_phi, steps_theta)
    add_piece(target, p, loc=center, rot=rot, scale=radii, rgb=rgb)


def sculpt_table(m):
    # 150x100x75 원목 식탁: 테두리 몰딩·나뭇결 상판·가운데 테이블 러너·에이프런·4개 테이퍼 다리
    oak_top = (0.74, 0.50, 0.28)
    oak_plank = (0.70, 0.46, 0.25)
    walnut = (0.50, 0.32, 0.16)
    apron_col = (0.58, 0.38, 0.20)
    leg_col = (0.64, 0.42, 0.22)
    runner_col = (0.94, 0.91, 0.83)
    runner_stripe = (0.80, 0.62, 0.42)

    # 상판 테두리와 본체(윗면 높이 정확히 Z=75.0)
    add_box(m, (0.0, 0.0, 71.8), (150.0, 100.0, 5.6), walnut)
    add_box(m, (0.0, 0.0, 72.3), (144.0, 94.0, 5.4), oak_top)
    for py in (-32.0, 0.0, 32.0):
        add_box(m, (0.0, py, 74.85), (143.0, 18.0, 0.35), oak_plank)

    # 식탁 위 접시(Z=75.5) 아래에 깔리는 얇은 패브릭 러너
    add_box(m, (0.0, 0.0, 75.08), (34.0, 99.0, 0.24), runner_col)
    add_box(m, (-13.5, 0.0, 75.14), (2.2, 99.0, 0.16), runner_stripe)
    add_box(m, (13.5, 0.0, 75.14), (2.2, 99.0, 0.16), runner_stripe)

    # 하부 에이프런 프레임
    add_box(m, (0.0, 38.0, 65.5), (126.0, 5.0, 8.0), apron_col)
    add_box(m, (0.0, -38.0, 65.5), (126.0, 5.0, 8.0), apron_col)
    add_box(m, (62.0, 0.0, 65.5), (5.0, 78.0, 8.0), apron_col)
    add_box(m, (-62.0, 0.0, 65.5), (5.0, 78.0, 8.0), apron_col)

    # 네 모서리 테이퍼 원목 다리
    for lx in (-62.0, 62.0):
        for ly in (-38.0, 38.0):
            add_cone(m, (lx, ly, 3.0), 2.9, 4.3, 66.0, leg_col, radial_steps=12)
            add_cyl(m, (lx, ly, 0.0), 3.0, 3.2, walnut, radial_steps=12)


def sculpt_bed(m):
    # 200x140 침대: +X 쪽 원목 헤드보드·베개 2개, 크림 매트리스, 하늘색 퀼팅 이불과 접힌 흰 시트
    oak = (0.66, 0.44, 0.24)
    oak_light = (0.76, 0.55, 0.34)
    walnut = (0.48, 0.30, 0.15)
    mattress = (0.95, 0.94, 0.90)
    duvet = (0.44, 0.67, 0.87)
    duvet_hi = (0.50, 0.72, 0.91)
    sheet = (0.98, 0.98, 0.96)
    pillow = (0.98, 0.96, 0.90)

    # 침대 프레임 및 4개 다리
    add_box(m, (0.0, 0.0, 19.0), (196.0, 136.0, 14.0), oak)
    for lx in (-91.0, 91.0):
        for ly in (-61.0, 61.0):
            add_box(m, (lx, ly, 13.0), (10.0, 10.0, 26.0), walnut)

    # 머리맡(+X) 슬랫 헤드보드 & 발치(-X) 낮은 풋보드
    add_box(m, (95.0, 0.0, 48.0), (7.0, 138.0, 68.0), oak)
    add_box(m, (95.2, 0.0, 82.5), (8.5, 140.0, 4.5), walnut)
    for sy in (-48.0, -24.0, 0.0, 24.0, 48.0):
        add_box(m, (91.2, sy, 52.0), (2.0, 14.0, 44.0), oak_light)
    add_box(m, (-95.5, 0.0, 23.0), (6.0, 138.0, 22.0), oak)

    # 매트리스(윗면 Z=45.0)
    add_box(m, (-1.0, 0.0, 35.5), (182.0, 126.0, 19.0), mattress)

    # 하늘색 이불 + 접힌 흰 시트 단
    add_box(m, (-28.0, 0.0, 38.0), (130.0, 130.0, 19.5), duvet)
    for qx in (-68.0, -34.0, 0.0):
        for qy in (-32.0, 32.0):
            add_sphere(m, (qx, qy, 47.4), (15.0, 26.0, 2.2), duvet_hi)
    add_box(m, (31.0, 0.0, 46.8), (16.0, 131.0, 4.0), sheet)

    # 머리맡 베개 2개
    for py in (-31.0, 31.0):
        add_sphere(m, (67.0, py, 48.2), (15.5, 25.0, 5.2), pillow, rot=(0.0, 0.0, -5.0))


def sculpt_sofa(m):
    # 180x80 3인용 패브릭 소파: +Y 등받이, 좌석 쿠션 3개, 둥근 팔걸이, 포인트 쿠션
    wood_leg = (0.58, 0.38, 0.19)
    fabric_dark = (0.25, 0.41, 0.37)
    fabric_main = (0.33, 0.51, 0.46)
    fabric_light = (0.38, 0.56, 0.50)
    accent_pillow = (0.94, 0.78, 0.40)

    # 원목 다리 4개
    for lx in (-79.0, 79.0):
        for ly in (-29.0, 29.0):
            add_cone(m, (lx, ly, 0.0), 2.5, 3.6, 12.0, wood_leg, radial_steps=10)

    # 하부 베이스와 등받이(+Y) 프레임
    add_box(m, (0.0, 0.0, 18.0), (176.0, 74.0, 14.0), fabric_dark)
    add_box(m, (0.0, 31.0, 48.0), (176.0, 16.0, 52.0), fabric_dark)

    # 좌석 쿠션 3개(윗면 약 Z=40.5) & 등받이 쿠션 3개
    for cx in (-50.0, 0.0, 50.0):
        add_box(m, (cx, -5.0, 32.5), (49.0, 58.0, 15.0), fabric_main)
        add_sphere(m, (cx, -5.0, 39.8), (23.0, 26.0, 2.2), fabric_light)
        add_box(m, (cx, 21.5, 54.5), (48.0, 13.0, 31.0), fabric_light, rot=(-8.0, 0.0, 0.0))

    # 좌우 팔걸이 + 머리 쪽(+X) 포인트 쿠션
    for side in (-1.0, 1.0):
        ax = side * 82.0
        add_box(m, (ax, 0.0, 37.0), (14.0, 74.0, 30.0), fabric_main)
        add_cyl(m, (ax, -37.0, 52.0), 7.0, 74.0, fabric_light, rot=(-90.0, 90.0, 0.0), radial_steps=12)

    add_sphere(m, (63.0, -4.0, 45.5), (8.5, 16.0, 11.0), accent_pillow, rot=(0.0, 12.0, -24.0))


def sculpt_window(m):
    # 원룸 벽걸이 로우폴리 창문(폭 168 x 높이 92): 원목 창틀·창턱, 하늘빛 유리창과 격자살, 커튼봉과 양쪽 커튼
    frame_wood = (0.56, 0.36, 0.19)
    sash_cream = (0.95, 0.93, 0.88)
    glass_top = (0.56, 0.80, 0.98)
    glass_mid = (0.68, 0.87, 0.99)
    glass_bot = (0.82, 0.93, 1.00)
    rod_wood = (0.42, 0.26, 0.13)
    curtain = (0.95, 0.88, 0.74)
    curtain_fold = (0.88, 0.79, 0.63)
    tie_band = (0.76, 0.54, 0.34)

    # 하늘빛 유리면(위·중간·아래 은은한 그라데이션)
    add_box(m, (1.8, 0.0, 22.0), (2.2, 148.0, 26.0), glass_top)
    add_box(m, (1.8, 0.0, 0.0), (2.2, 148.0, 22.0), glass_mid)
    add_box(m, (1.8, 0.0, -22.0), (2.2, 148.0, 26.0), glass_bot)

    # 내부 창살(2x2 격자)
    add_box(m, (3.2, 0.0, 0.0), (2.6, 5.0, 74.0), sash_cream)
    add_box(m, (3.2, 0.0, 3.0), (2.6, 148.0, 4.5), sash_cream)
    add_box(m, (3.0, 0.0, 36.0), (2.8, 150.0, 4.0), sash_cream)
    add_box(m, (3.0, 0.0, -36.0), (2.8, 150.0, 4.0), sash_cream)

    # 바깥 원목 창틀 및 앞으로 돌출된 창턱
    add_box(m, (3.5, 0.0, 41.5), (7.0, 164.0, 7.5), frame_wood)
    add_box(m, (4.8, 0.0, -41.5), (10.5, 170.0, 7.5), frame_wood)
    add_box(m, (3.5, -78.0, 0.0), (7.0, 8.0, 78.0), frame_wood)
    add_box(m, (3.5, 78.0, 0.0), (7.0, 8.0, 78.0), frame_wood)

    # 상단 원목 커튼봉과 양끝 장식구
    add_cyl(m, (7.0, -94.0, 48.5), 1.8, 188.0, rod_wood, rot=(-90.0, 90.0, 0.0), radial_steps=10)
    add_sphere(m, (7.0, -96.0, 48.5), (3.4, 3.4, 3.4), rod_wood)
    add_sphere(m, (7.0, 96.0, 48.5), (3.4, 3.4, 3.4), rod_wood)

    # 양쪽으로 걷어 묶은 패브릭 커튼과 주름
    for side in (-1.0, 1.0):
        cy = side * 76.0
        add_box(m, (6.5, cy, 1.0), (4.6, 22.0, 92.0), curtain)
        for offset, col in ((-6.5, curtain_fold), (0.0, curtain), (6.5, curtain_fold)):
            add_cyl(m, (7.5, cy + offset, -45.0), 3.2, 92.0, col, radial_steps=10)
        add_box(m, (7.6, cy, -12.0), (5.8, 24.0, 4.5), tie_band)


def make_collision_box_mesh(center, dims):
    box_dyn = ue.DynamicMesh()
    t = ue.Transform()
    t.translation = ue.Vector(center[0], center[1], center[2] - dims[2] * 0.5)
    ue.GeometryScript_Primitives.append_box(box_dyn, prim_opts(), t, dims[0], dims[1], dims[2], 1, 1, 1)
    return box_dyn


def bake_prop_mesh(asset_path, sculpt_fn, vertex_mat, col_center, col_dims):
    log(f"소품 메시 제작: {asset_path} (충돌 박스 크기 {col_dims})")
    if not APPLY:
        return None
    if not REBUILD_MESHES and ue.EditorAssetLibrary.does_asset_exist(asset_path):
        existing = ue.load_asset(asset_path)
        if existing is not None:
            return existing
    if ue.EditorAssetLibrary.does_asset_exist(asset_path):
        ue.EditorAssetLibrary.delete_asset(asset_path)

    dyn = ue.DynamicMesh()
    sculpt_fn(dyn)
    ue.GeometryScript_Normals.set_per_face_normals(dyn)

    opts = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
    opts.enable_collision = True
    sm, outcome = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dyn, asset_path, opts)
    if outcome != ue.GeometryScriptOutcomePins.SUCCESS or sm is None:
        raise RuntimeError(f"메시 생성 실패: {asset_path}")

    sm.set_material(0, vertex_mat)

    col_dyn = make_collision_box_mesh(col_center, col_dims)
    col_opts = ue.GeometryScriptCollisionFromMeshOptions()
    col_opts.emit_transaction = False
    col_opts.method = ue.GeometryScriptCollisionGenerationMethod.ALIGNED_BOXES
    ue.GeometryScript_Collision.set_static_mesh_collision_from_mesh(col_dyn, sm, col_opts)

    if not ue.EditorAssetLibrary.save_loaded_asset(sm, only_if_is_dirty=False):
        raise RuntimeError(f"메시 저장 실패: {asset_path}")
    return sm


def configure_furniture_blueprint(bp_path, mesh_asset, lie_point_loc):
    log(f"가구 Blueprint 연결: {bp_path} -> {mesh_asset.get_path_name() if mesh_asset else '(미리보기)'}")
    if not APPLY:
        return

    bp = ue.load_asset(bp_path)
    if bp is None:
        raise RuntimeError(f"Blueprint를 찾지 못했습니다: {bp_path}")

    subsystem = ue.get_engine_subsystem(ue.SubobjectDataSubsystem)
    lib = ue.SubobjectDataBlueprintFunctionLibrary
    handles = {
        str(lib.get_variable_name(lib.get_data(h))): h
        for h in subsystem.k2_gather_subobject_data_for_blueprint(bp)
    }

    mesh_handle = handles.get("Mesh")
    if mesh_handle is None:
        raise RuntimeError(f"{bp_path}에서 Mesh 컴포넌트를 찾지 못했습니다.")
    mesh_comp = lib.get_associated_object(lib.get_data(mesh_handle))
    mesh_comp.set_editor_property("static_mesh", mesh_asset)
    mesh_comp.set_editor_property("relative_location", ue.Vector(0.0, 0.0, 0.0))
    mesh_comp.set_editor_property("relative_rotation", ue.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    mesh_comp.set_editor_property("relative_scale3d", ue.Vector(1.0, 1.0, 1.0))

    if lie_point_loc is not None:
        lie_handle = handles.get("LiePoint")
        if lie_handle is not None:
            lie_comp = lib.get_associated_object(lib.get_data(lie_handle))
            lie_comp.set_editor_property("relative_location", ue.Vector(*lie_point_loc))

    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    if not ue.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False):
        raise RuntimeError(f"Blueprint 저장 실패: {bp_path}")


def configure_room_level(window_mesh):
    log(f"레벨 창문 배치 및 조명 가동성 설정: {LEVEL_PATH}")
    if not APPLY:
        return

    world = ue.EditorLoadingAndSavingUtils.load_map(LEVEL_PATH)
    if world is None:
        raise RuntimeError(f"맵을 열지 못했습니다: {LEVEL_PATH}")

    actors = ue.EditorLevelLibrary.get_all_level_actors()
    window_actor = None
    for actor in actors:
        if actor.get_actor_label() == WINDOW_LABEL and isinstance(actor, ue.StaticMeshActor):
            window_actor = actor
        elif isinstance(actor, ue.DirectionalLight):
            lc = actor.get_component_by_class(ue.LightComponent)
            if lc is not None:
                lc.set_editor_property("mobility", ue.ComponentMobility.MOVABLE)
        elif isinstance(actor, ue.SkyLight):
            sc = actor.get_component_by_class(ue.SkyLightComponent)
            if sc is not None:
                sc.set_editor_property("mobility", ue.ComponentMobility.MOVABLE)

    if window_actor is None:
        window_actor = ue.EditorLevelLibrary.spawn_actor_from_class(
            ue.StaticMeshActor, ue.Vector(*WINDOW_LOCATION), ue.Rotator(roll=WINDOW_ROTATION[2], pitch=WINDOW_ROTATION[0], yaw=WINDOW_ROTATION[1])
        )
        window_actor.set_actor_label(WINDOW_LABEL)

    window_actor.set_actor_location(ue.Vector(*WINDOW_LOCATION), False, False)
    window_actor.set_actor_rotation(ue.Rotator(roll=WINDOW_ROTATION[2], pitch=WINDOW_ROTATION[0], yaw=WINDOW_ROTATION[1]), False)
    window_actor.set_actor_scale3d(ue.Vector(1.0, 1.0, 1.0))

    sm_comp = window_actor.static_mesh_component
    sm_comp.set_editor_property("mobility", ue.ComponentMobility.STATIC)
    sm_comp.set_static_mesh(window_mesh)
    sm_comp.set_collision_profile_name("BlockAll")

    if not ue.EditorLoadingAndSavingUtils.save_map(world, LEVEL_PATH):
        raise RuntimeError(f"맵 저장 실패: {LEVEL_PATH}")


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    vertex_mat = ue.load_asset(VERTEX_COLOR_MAT)
    if APPLY and vertex_mat is None:
        raise RuntimeError(f"머티리얼을 찾지 못했습니다: {VERTEX_COLOR_MAT}")

    table_mesh = bake_prop_mesh(TABLE_MESH_PATH, sculpt_table, vertex_mat, (0.0, 0.0, 37.5), (150.0, 100.0, 75.0))
    bed_mesh = bake_prop_mesh(BED_MESH_PATH, sculpt_bed, vertex_mat, (0.0, 0.0, 25.0), (200.0, 140.0, 50.0))
    sofa_mesh = bake_prop_mesh(SOFA_MESH_PATH, sculpt_sofa, vertex_mat, (0.0, 0.0, 30.0), (180.0, 80.0, 60.0))
    window_mesh = bake_prop_mesh(WINDOW_MESH_PATH, sculpt_window, vertex_mat, (4.0, 0.0, 0.0), (12.0, 170.0, 94.0))

    mesh_by_path = {
        TABLE_MESH_PATH: table_mesh,
        BED_MESH_PATH: bed_mesh,
        SOFA_MESH_PATH: sofa_mesh,
    }
    for bp_path, m_path, lie_loc in FURNITURE_BLUEPRINTS:
        configure_furniture_blueprint(bp_path, mesh_by_path[m_path], lie_loc)

    configure_room_level(window_mesh)
    log("완료")


main()
