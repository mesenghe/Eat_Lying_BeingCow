# 09-1·10-7 음식 42종의 로우폴리 3D 정적 메시(국기·계열 표시·소고기 없음)와 기본 접시 메시를 만들고 BP_Table에 연결한다.
# 기본 실행은 변경 없이 작업 대상만 출력하는 미리보기다.
# 정식 빌드 후 에디터를 닫고 아래처럼 --apply로 적용한다:
# --new-only를 함께 주면 아직 없는 음식 메시만 만들고 BP_Table과 기존 에셋은 건드리지 않는다.
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi

import math
import sys

import unreal as ue

APPLY = "--apply" in sys.argv[1:] or "--apply" in " ".join(sys.argv)
REBUILD_MESHES = "--rebuild" in sys.argv[1:] or "--rebuild" in " ".join(sys.argv)

NEW_ONLY = "--new-only" in sys.argv[1:] or "--new-only" in " ".join(sys.argv)

MESH_DIR = "/Game/Meshes"
MAT_DIR = "/Game/Materials"
TABLE_BP = "/Game/Blueprints/BP_Table"
VERTEX_COLOR_MAT = "/Game/Materials/M_ELB_CowPartColors"
PLATE_MESH_PATH = "/Game/Meshes/SM_ELB_FoodPlate"

# 원룸 카메라(-750, -750, 800, Yaw +45°)에서 보았을 때 2x2 격자(위줄 1·2, 아래줄 3·4)로 겹치지 않고 놓이는 식탁 위 좌표.
TABLE_SLOT_LOCATIONS = [
    ("FoodSlot1", (54.0, -6.0, 75.5)),
    ("FoodSlot2", (-8.0, 40.0, 75.5)),
    ("FoodSlot3", (16.0, -36.0, 75.5)),
    ("FoodSlot4", (-50.0, 8.0, 75.5)),
]

# 이전 2D 카드 방식에서 쓰던 불필요 에셋 경로(적용 시 자동 정리)
OBSOLETE_2D_ASSETS = [
    "/Game/Meshes/SM_ELB_FoodCard",
    "/Game/Materials/M_ELB_FoodCard",
]


def log(msg):
    ue.log(f"[09-1] {msg}")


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


def add_sphere(target, center, radii, rgb, rot=(0.0, 0.0, 0.0), steps_phi=8, steps_theta=14):
    p = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_sphere_lat_long(p, prim_opts(), ue.Transform(), 1.0, steps_phi, steps_theta)
    add_piece(target, p, loc=center, rot=rot, scale=radii, rgb=rgb)


def add_cyl(target, base_center, radius, height, rgb, rot=(0.0, 0.0, 0.0), radial_steps=16):
    p = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_cylinder(p, prim_opts(), ue.Transform(), radius, height, radial_steps, 1)
    add_piece(target, p, loc=base_center, rot=rot, rgb=rgb)


def add_cone(target, base_center, base_r, tip_r, height, rgb, rot=(0.0, 0.0, 0.0), radial_steps=16):
    p = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_cone(p, prim_opts(), ue.Transform(), base_r, tip_r, height, radial_steps, 1)
    add_piece(target, p, loc=base_center, rot=rot, rgb=rgb)


def add_box(target, center, dims, rgb, rot=(0.0, 0.0, 0.0)):
    p = ue.DynamicMesh()
    t = ue.Transform()
    t.translation = ue.Vector(0.0, 0.0, -dims[2] * 0.5)
    ue.GeometryScript_Primitives.append_box(p, prim_opts(), t, dims[0], dims[1], dims[2], 1, 1, 1)
    add_piece(target, p, loc=center, rot=rot, rgb=rgb)


def add_segment(target, p0, p1, r0, r1, rgb, steps=8):
    v0 = ue.Vector(*p0)
    v1 = ue.Vector(*p1)
    diff = v1 - v0
    length = diff.length()
    if length < 1e-3:
        return
    p = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_cone(p, prim_opts(), ue.Transform(), r0, r1, length, steps, 1)
    color_piece(p, rgb)
    t = ue.Transform()
    t.translation = v0
    t.rotation = ue.MathLibrary.make_rot_from_z(diff).quaternion()
    ue.GeometryScript_MeshEdits.append_mesh(target, p, t)


def add_lathe(target, profile_rz, rgb, radial_steps=18):
    for i in range(len(profile_rz) - 1):
        r0, z0 = profile_rz[i]
        r1, z1 = profile_rz[i + 1]
        h = z1 - z0
        if abs(h) < 1e-4:
            continue
        if h > 0:
            add_cone(target, (0.0, 0.0, z0), r0, r1, h, rgb, radial_steps=radial_steps)
        else:
            add_cone(target, (0.0, 0.0, z1), r1, r0, -h, rgb, radial_steps=radial_steps)


def add_ring(target, center, ring_r, tube_r, rgb, segments=16, rot_yaw=0.0):
    sub = ue.DynamicMesh()
    for k in range(segments):
        a0 = math.tau * k / segments
        a1 = math.tau * (k + 1) / segments
        p0 = (ring_r * math.cos(a0), ring_r * math.sin(a0), 0.0)
        p1 = (ring_r * math.cos(a1), ring_r * math.sin(a1), 0.0)
        add_segment(sub, p0, p1, tube_r, tube_r, rgb, steps=8)
    t = ue.Transform()
    t.translation = ue.Vector(*center)
    t.rotation = ue.Rotator(roll=0.0, pitch=0.0, yaw=rot_yaw).quaternion()
    ue.GeometryScript_MeshEdits.append_mesh(target, sub, t)


def add_plate_base(target, r_outer=13.5, rim_rgb=(0.95, 0.93, 0.89), well_rgb=(0.88, 0.86, 0.81)):
    add_cone(target, (0.0, 0.0, 0.0), r_outer * 0.76, r_outer, 2.3, rim_rgb, radial_steps=18)
    add_cyl(target, (0.0, 0.0, 2.25), r_outer * 0.73, 0.22, well_rgb, radial_steps=18)


def add_hollow_bowl(target, outer_r_bot, outer_r_top, height, wall_t, outer_rgb, inner_rgb, radial_steps=18):
    body_top_z = height - 1.2
    add_cone(target, (0.0, 0.0, 0.0), outer_r_bot * 0.82, outer_r_bot, height * 0.16, outer_rgb, radial_steps=radial_steps)
    add_cone(target, (0.0, 0.0, height * 0.15), outer_r_bot, outer_r_top - 0.3, body_top_z - height * 0.15, outer_rgb, radial_steps=radial_steps)
    add_cyl(target, (0.0, 0.0, body_top_z - 0.2), outer_r_top - wall_t * 0.65, 0.35, inner_rgb, radial_steps=radial_steps)
    add_ring(target, (0.0, 0.0, height - 0.35), outer_r_top - wall_t * 0.45, wall_t * 0.70, outer_rgb, segments=radial_steps)


# ==================== 1차 음식 27종 3D 조형 (국기·계열 표시·소고기 없음) ====================

def sculpt_milk(m):
    # 나무 받침 + 우유 유리병(하늘색 마개) + 우유 한 컵
    add_cyl(m, (0.0, 0.0, 0.0), 12.2, 0.9, (0.76, 0.60, 0.40), radial_steps=18)
    glass_col = (0.78, 0.88, 0.95)
    milk_col = (0.97, 0.97, 0.95)

    bottle = ue.DynamicMesh()
    add_lathe(bottle, [(4.3, 0.0), (4.5, 9.8), (2.3, 14.2), (2.2, 17.5), (2.7, 18.3)], glass_col, radial_steps=16)
    add_cyl(bottle, (0.0, 0.0, 0.5), 4.15, 10.4, milk_col, radial_steps=16)
    add_cyl(bottle, (0.0, 0.0, 18.2), 2.8, 1.3, (0.24, 0.54, 0.84), radial_steps=16)
    tb = ue.Transform()
    tb.translation = ue.Vector(-2.5, -3.3, 0.9)
    ue.GeometryScript_MeshEdits.append_mesh(m, bottle, tb)

    cup = ue.DynamicMesh()
    add_cone(cup, (0.0, 0.0, 0.0), 3.1, 4.0, 9.2, glass_col, radial_steps=16)
    add_cone(cup, (0.0, 0.0, 0.5), 2.95, 3.75, 7.4, milk_col, radial_steps=16)
    tc = ue.Transform()
    tc.translation = ue.Vector(3.3, 4.0, 0.9)
    ue.GeometryScript_MeshEdits.append_mesh(m, cup, tc)


def sculpt_yogurt(m):
    # 흰 도자기 볼 + 소용돌이 요거트 + 딸기·블루베리·민트잎 + 스푼
    add_hollow_bowl(m, 7.0, 11.6, 7.2, 1.1, (0.94, 0.95, 0.97), (0.98, 0.96, 0.91))
    add_sphere(m, (0.0, 0.0, 5.8), (9.8, 9.8, 2.2), (0.98, 0.96, 0.90))
    add_ring(m, (0.0, 0.0, 7.0), 5.4, 0.75, (0.94, 0.91, 0.83), segments=14)
    for bx, by in ((-2.8, -1.8), (2.4, -2.2), (0.2, 2.6)):
        add_sphere(m, (bx, by, 7.8), (1.8, 1.6, 1.5), (0.86, 0.14, 0.22))
    for bx, by in ((-1.0, 0.4), (3.4, 1.4), (-3.4, 2.0)):
        add_sphere(m, (bx, by, 7.6), (1.05, 1.05, 0.95), (0.18, 0.22, 0.52))
    add_sphere(m, (0.6, -1.2, 8.2), (1.9, 0.9, 0.4), (0.18, 0.64, 0.24), rot=(12, 30, 0))
    add_segment(m, (4.5, 4.5, 7.4), (12.2, 9.8, 9.8), 0.45, 0.35, (0.76, 0.78, 0.82))


def sculpt_ice_cream(m):
    # 디저트 접시 + 와플 콘 + 4스쿱 아이스크림 + 체리
    add_plate_base(m, 12.6)
    add_cone(m, (0.0, 0.0, 2.4), 5.2, 3.0, 1.2, (0.82, 0.88, 0.93), radial_steps=16)
    add_cone(m, (0.0, 0.0, 3.4), 1.6, 5.5, 10.2, (0.78, 0.48, 0.18), radial_steps=16)
    add_cone(m, (0.0, 0.0, 12.6), 5.6, 5.9, 1.2, (0.70, 0.40, 0.13), radial_steps=16)
    scoops = [
        ((-2.5, -1.9, 15.2), 4.1, (0.95, 0.52, 0.62)),
        ((2.6, -1.5, 15.2), 4.0, (0.56, 0.82, 0.52)),
        ((0.0, 2.3, 15.4), 4.0, (0.42, 0.24, 0.14)),
        ((0.0, 0.0, 18.8), 4.4, (0.98, 0.94, 0.80)),
    ]
    for pos, r, col in scoops:
        add_sphere(m, pos, (r, r, r * 0.94), col)
        for k in range(6):
            a = math.tau * k / 6.0
            add_sphere(m, (pos[0] + r * 0.76 * math.cos(a), pos[1] + r * 0.76 * math.sin(a), pos[2] - r * 0.55),
                       (1.15, 1.15, 0.85), col)
    add_sphere(m, (0.0, 0.0, 23.4), (1.45, 1.45, 1.4), (0.82, 0.07, 0.12))
    add_segment(m, (0.0, 0.0, 24.5), (1.3, -0.7, 26.8), 0.22, 0.16, (0.24, 0.52, 0.16))


def sculpt_bibimbap(m):
    # 돌솥 + 흰쌀밥 + 오색 나물(시금치·당근·콩나물·표고·애호박, 소고기 없음) + 계란프라이 + 고추장
    stone = (0.14, 0.13, 0.13)
    stone_rim = (0.22, 0.20, 0.19)
    add_hollow_bowl(m, 9.2, 12.6, 7.6, 1.35, stone, stone_rim)
    for side in (-1.0, 1.0):
        add_box(m, (0.0, side * 12.9, 6.4), (4.6, 2.0, 1.1), stone_rim)
    add_sphere(m, (0.0, 0.0, 5.8), (10.7, 10.7, 2.3), (0.95, 0.94, 0.90))
    for ox, oy in ((-5.8, -3.6), (-4.2, -5.6), (-6.8, -1.6)):
        add_sphere(m, (ox, oy, 7.1), (2.7, 1.9, 1.1), (0.14, 0.48, 0.16), rot=(8, 25, 0))
    for i in range(5):
        add_segment(m, (3.6, -6.8 + i * 0.9, 7.2), (7.8, -3.6 + i * 0.9, 7.3), 0.42, 0.42, (0.92, 0.36, 0.08))
    for i in range(5):
        add_segment(m, (4.2 + i * 0.6, 2.8 + i * 0.7, 7.2), (7.6 - i * 0.4, 5.8 - i * 0.5, 7.3), 0.36, 0.36, (0.93, 0.86, 0.48))
        add_sphere(m, (7.6 - i * 0.4, 5.8 - i * 0.5, 7.4), (0.65, 0.5, 0.45), (0.92, 0.74, 0.20))
    for ox, oy, yaw in ((-5.2, 4.8, 20), (-3.0, 6.6, -25), (-6.8, 2.8, 45)):
        add_sphere(m, (ox, oy, 7.15), (2.5, 1.5, 0.9), (0.34, 0.22, 0.14), rot=(0, yaw, 0))
    for ox, oy, yaw in ((0.0, -7.2, 0), (2.4, -6.8, 25)):
        add_sphere(m, (ox, oy, 7.1), (2.4, 1.7, 0.9), (0.46, 0.72, 0.28), rot=(0, yaw, 0))
    add_sphere(m, (0.2, 0.4, 7.55), (4.6, 4.1, 0.75), (0.98, 0.97, 0.94), rot=(0, 18, 0))
    add_sphere(m, (0.3, 0.5, 8.15), (2.1, 2.1, 1.25), (0.97, 0.62, 0.06))
    add_sphere(m, (-1.8, -2.2, 7.95), (1.8, 1.6, 1.1), (0.72, 0.08, 0.05))


def sculpt_tteokbokki(m):
    # 넓은 접시 볼 + 매콤한 빨간 국물 + 원통 가래떡 7개 + 삼각 어묵 + 삶은 계란 + 대파
    add_hollow_bowl(m, 9.6, 13.2, 5.2, 1.0, (0.95, 0.94, 0.90), (0.80, 0.15, 0.07))
    add_cyl(m, (0.0, 0.0, 3.6), 11.6, 0.6, (0.80, 0.15, 0.07), radial_steps=18)
    tteoks = [
        ((-5.2, -2.5, 4.5), (1.8, -4.5, 4.7)),
        ((-3.8, 2.2, 4.6), (3.2, 0.5, 5.1)),
        ((-1.5, -5.2, 4.5), (5.0, -1.8, 4.9)),
        ((-5.5, 4.5, 4.5), (0.5, 6.2, 4.8)),
        ((1.2, 3.8, 4.6), (6.8, 1.2, 4.7)),
        ((-2.0, 0.0, 5.4), (4.2, -2.2, 5.6)),
    ]
    for p0, p1 in tteoks:
        add_segment(m, p0, p1, 1.35, 1.35, (0.95, 0.58, 0.42), steps=10)
    # 어묵 조각과 삶은 달걀 반쪽
    add_box(m, (-4.2, -5.0, 4.8), (4.8, 3.6, 0.55), (0.86, 0.62, 0.30), rot=(12, 35, 8))
    add_box(m, (4.8, 4.8, 4.9), (4.6, 3.4, 0.55), (0.86, 0.62, 0.30), rot=(-10, -25, 6))
    add_sphere(m, (-5.0, 0.8, 4.9), (2.8, 2.2, 1.5), (0.97, 0.96, 0.92), rot=(0, 20, 0))
    add_sphere(m, (-5.0, 0.8, 5.7), (1.5, 1.2, 0.9), (0.95, 0.68, 0.10), rot=(0, 20, 0))
    for gx, gy in ((0.5, -1.0), (2.2, 1.8), (-1.2, 3.0)):
        add_cyl(m, (gx, gy, 5.4), 0.75, 0.45, (0.18, 0.62, 0.18), radial_steps=10)


def sculpt_kimchi_stew(m):
    # 검은 뚝배기 + 얼큰한 주홍 국물 + 흰 두부 4모 + 붉은 김치 + 대파 (소고기 없음)
    add_hollow_bowl(m, 8.8, 12.2, 7.8, 1.3, (0.11, 0.10, 0.10), (0.84, 0.22, 0.06))
    add_cyl(m, (0.0, 0.0, 6.1), 10.6, 0.65, (0.84, 0.22, 0.06), radial_steps=18)
    tofus = [(-3.4, -2.4, 18), (3.2, -2.0, -16), (-1.8, 3.4, -10), (3.4, 3.0, 24)]
    for tx, ty, yaw in tofus:
        add_box(m, (tx, ty, 7.2), (4.2, 3.0, 1.5), (0.96, 0.93, 0.84), rot=(8, yaw, 4))
    for kx, ky, yaw in ((0.0, -4.6, 15), (-4.8, 1.2, -30), (0.8, 0.4, 40)):
        add_sphere(m, (kx, ky, 7.0), (3.2, 1.8, 0.95), (0.68, 0.09, 0.05), rot=(6, yaw, 0))
    for gx, gy in ((-0.5, -1.2), (1.6, 1.4), (-2.2, -0.4)):
        add_ring(m, (gx, gy, 7.3), 0.85, 0.32, (0.20, 0.66, 0.18), segments=10)


def sculpt_jjajangmyeon(m):
    # 흰 중식 대접 + 가장자리 노란 면발 + 윤기 나는 검은 춘장 소스 + 채 썬 오이채
    add_hollow_bowl(m, 7.4, 13.0, 7.4, 1.0, (0.96, 0.95, 0.93), (0.92, 0.76, 0.28))
    add_cyl(m, (0.0, 0.0, 5.8), 11.4, 0.6, (0.94, 0.78, 0.30), radial_steps=18)
    add_sphere(m, (0.0, 0.0, 6.2), (9.2, 9.2, 1.5), (0.11, 0.07, 0.05))
    for ox, oy in ((-3.5, -2.5), (3.2, -3.0), (2.8, 3.2), (-3.0, 3.0), (0.5, -4.5)):
        add_box(m, (ox, oy, 7.25), (1.6, 1.4, 0.8), (0.76, 0.66, 0.54), rot=(5, 25, 0))
    for i in range(-2, 3):
        add_segment(m, (-2.8, i * 0.85, 7.55), (2.8, i * 0.85 + 0.6, 7.85), 0.32, 0.32, (0.22, 0.72, 0.22))


def sculpt_sushi(m):
    # 편백나무 게다 보드 + 연어 초밥 + 새우 초밥 + 계란(타마고) 초밥 + 와사비·초생강
    wood = (0.82, 0.64, 0.38)
    wood_leg = (0.68, 0.50, 0.28)
    add_box(m, (0.0, -6.5, 1.8), (15.5, 2.2, 1.8), wood_leg)
    add_box(m, (0.0, 6.5, 1.8), (15.5, 2.2, 1.8), wood_leg)
    add_box(m, (0.0, 0.0, 3.2), (17.5, 21.5, 1.4), wood)
    rice = (0.96, 0.95, 0.92)
    # 연어 초밥
    add_sphere(m, (0.5, -6.2, 4.8), (4.2, 2.2, 1.8), rice, rot=(0, 6, 0))
    add_sphere(m, (0.5, -6.2, 6.1), (5.5, 2.6, 1.1), (0.96, 0.38, 0.18), rot=(0, 6, 0))
    for s in (-2.4, -0.4, 1.6):
        add_segment(m, (s - 0.5, -8.3, 6.65), (s + 0.9, -4.1, 6.65), 0.24, 0.24, (0.98, 0.84, 0.76))
    # 새우 초밥
    add_sphere(m, (0.0, 0.0, 4.8), (4.2, 2.2, 1.8), rice)
    add_sphere(m, (-0.4, 0.0, 6.1), (5.0, 2.5, 1.05), (0.95, 0.46, 0.30))
    add_sphere(m, (4.6, -0.7, 6.4), (1.9, 0.85, 0.45), (0.88, 0.20, 0.12), rot=(18, -22, 0))
    add_sphere(m, (4.6, 0.7, 6.4), (1.9, 0.85, 0.45), (0.88, 0.20, 0.12), rot=(18, 22, 0))
    # 타마고(계란말이) 초밥 + 김 띠
    add_sphere(m, (-0.3, 6.2, 4.8), (4.2, 2.2, 1.8), rice, rot=(0, -6, 0))
    add_box(m, (-0.3, 6.2, 6.6), (8.4, 4.2, 1.8), (0.96, 0.80, 0.20), rot=(0, -6, 0))
    add_box(m, (-0.3, 6.2, 6.0), (2.2, 4.5, 3.2), (0.10, 0.13, 0.10), rot=(0, -6, 0))
    # 와사비
    add_sphere(m, (-6.2, -7.8, 3.9), (1.3, 1.2, 0.85), (0.38, 0.68, 0.24))


def sculpt_ramen(m):
    # 라멘 돈부리 + 육수 + 꼬불 면발 + 김 2장 + 반숙란 + 차슈 + 나루토마키 + 파
    add_cone(m, (0.0, 0.0, 0.0), 6.2, 6.6, 1.5, (0.14, 0.12, 0.12), radial_steps=18)
    add_hollow_bowl(m, 6.6, 12.8, 8.4, 1.1, (0.72, 0.12, 0.10), (0.94, 0.91, 0.84), radial_steps=18)
    add_cyl(m, (0.0, 0.0, 6.8), 11.4, 0.65, (0.82, 0.54, 0.16), radial_steps=18)
    for row in range(-3, 4):
        pts = [(-6.5 + s * 2.1, row * 1.45 + 0.85 * math.sin(s * 1.5 + row), 7.55 + 0.35 * math.cos(s * 1.3)) for s in range(7)]
        for s in range(len(pts) - 1):
            add_segment(m, pts[s], pts[s + 1], 0.44, 0.44, (0.95, 0.80, 0.32), steps=7)
    add_box(m, (-5.8, 7.6, 10.2), (0.45, 5.8, 6.8), (0.09, 0.13, 0.09), rot=(-18, 52, 10))
    add_box(m, (-2.0, 8.8, 10.0), (0.45, 5.6, 6.5), (0.11, 0.15, 0.10), rot=(-18, 78, 8))
    add_sphere(m, (4.8, 3.6, 7.9), (3.4, 2.5, 1.5), (0.96, 0.93, 0.85), rot=(0, -28, 0))
    add_sphere(m, (4.8, 3.6, 8.75), (1.8, 1.4, 0.95), (0.94, 0.42, 0.06), rot=(0, -28, 0))
    for cx, cy, yaw in ((-4.8, -3.6, 22), (-1.8, -5.2, -10)):
        add_cyl(m, (cx, cy, 7.45), 3.4, 0.65, (0.62, 0.34, 0.22), rot=(6, yaw, 4), radial_steps=14)
        add_cyl(m, (cx, cy, 7.55), 2.5, 0.62, (0.86, 0.68, 0.56), rot=(6, yaw, 4), radial_steps=14)
    add_cyl(m, (3.8, -3.4, 7.55), 2.4, 0.7, (0.97, 0.96, 0.95), radial_steps=14)
    add_cyl(m, (3.8, -3.4, 7.7), 1.1, 0.62, (0.92, 0.36, 0.52), radial_steps=12)
    for gx, gy in ((0.2, 1.2), (1.8, -0.4), (-0.8, 2.8)):
        add_cyl(m, (gx, gy, 7.65), 0.75, 0.45, (0.20, 0.64, 0.20), radial_steps=10)


def build_onigiri_ball():
    sub = ue.DynamicMesh()
    rice = (0.97, 0.96, 0.93)
    # 둥근 삼각 기둥 형태의 주먹밥을 층별로 빚고 아랫부분에 검은 김을 감싼다.
    layers = [(0.0, 5.4, 3.1), (1.6, 5.2, 3.2), (3.4, 4.4, 3.0), (5.2, 3.3, 2.7), (6.8, 2.1, 2.3), (8.0, 1.1, 1.8)]
    for z, w, th in layers:
        add_sphere(sub, (0.0, 0.0, z + 1.4), (th, w, 1.65), rice)
    add_box(sub, (0.0, 0.0, 2.6), (6.4, 5.0, 4.8), (0.10, 0.13, 0.10))
    return sub


def sculpt_onigiri(m):
    # 도자기 사각 접시 + 오니기리 삼각 주먹밥 2개 + 빨간 우메보시
    add_box(m, (0.0, 0.0, 1.2), (17.0, 22.0, 1.4), (0.90, 0.89, 0.85))
    ball = build_onigiri_ball()
    for pos, yaw in (((-0.8, -4.8, 1.3), 16.0), ((1.2, 4.8, 1.3), -18.0)):
        t = ue.Transform()
        t.translation = ue.Vector(*pos)
        t.rotation = ue.Rotator(roll=0.0, pitch=0.0, yaw=yaw).quaternion()
        ue.GeometryScript_MeshEdits.append_mesh(m, ball, t)
    add_sphere(m, (5.4, -0.5, 2.0), (1.6, 1.6, 1.2), (0.76, 0.12, 0.16))


def sculpt_japanese_curry(m):
    # 넓은 흰 접시 위 반은 흰쌀밥 돔, 반은 걸쭉한 갈색 카레와 큼직한 당근·감자 조각 (소고기 없음)
    add_plate_base(m, 14.2)
    add_sphere(m, (-1.0, -3.8, 3.2), (7.6, 5.2, 3.0), (0.97, 0.96, 0.92), rot=(0, 14, 0))
    add_sphere(m, (0.8, 2.8, 2.7), (8.8, 6.8, 1.2), (0.44, 0.24, 0.08), rot=(0, -10, 0))
    for cx, cy in ((2.8, 3.8), (-2.2, 5.2), (4.6, 1.2)):
        add_box(m, (cx, cy, 3.7), (2.0, 1.8, 1.4), (0.92, 0.36, 0.08), rot=(8, 22, 5))
    for px, py in ((0.2, 3.6), (2.4, 6.4), (-3.8, 2.8)):
        add_box(m, (px, py, 3.7), (2.2, 2.0, 1.5), (0.92, 0.80, 0.44), rot=(-6, -18, 8))
    add_sphere(m, (-5.8, -4.8, 3.4), (1.8, 1.4, 0.8), (0.78, 0.12, 0.12))


def sculpt_hot_dog(m):
    # 흰 접시 + 반 가른 길쭉한 핫도그 번 + 구운 소시지 + 노란 머스터드 물결
    add_plate_base(m, 13.6)
    bun = (0.84, 0.56, 0.24)
    sub = ue.DynamicMesh()
    for side in (-2.4, 2.4):
        add_segment(sub, (-8.0, side, 2.4), (8.0, side, 2.4), 2.5, 2.5, bun, steps=12)
        add_sphere(sub, (-8.0, side, 2.4), (2.5, 2.5, 2.3), bun)
        add_sphere(sub, (8.0, side, 2.4), (2.5, 2.5, 2.3), bun)
    add_box(sub, (0.0, 0.0, 1.4), (15.0, 4.6, 1.6), bun)
    # 구운 소시지
    sausage = (0.74, 0.22, 0.14)
    add_segment(sub, (-9.8, 0.0, 3.4), (9.8, 0.0, 3.4), 2.1, 2.1, sausage, steps=14)
    add_sphere(sub, (-9.8, 0.0, 3.4), (2.1, 2.1, 2.1), sausage)
    add_sphere(sub, (9.8, 0.0, 3.4), (2.1, 2.1, 2.1), sausage)
    # 노란 머스터드 지그재그
    pts = [(-7.5 + i * 2.5, 1.1 if i % 2 == 0 else -1.1, 5.55) for i in range(7)]
    for i in range(len(pts) - 1):
        add_segment(sub, pts[i], pts[i + 1], 0.48, 0.48, (0.96, 0.78, 0.08), steps=8)
    t = ue.Transform()
    t.translation = ue.Vector(0.0, 0.0, 1.6)
    t.rotation = ue.Rotator(roll=0.0, pitch=0.0, yaw=22.0).quaternion()
    ue.GeometryScript_MeshEdits.append_mesh(m, sub, t)


def build_drumstick():
    d = ue.DynamicMesh()
    crust = (0.78, 0.44, 0.12)
    crust_hi = (0.86, 0.54, 0.18)
    add_segment(d, (0.0, 0.0, 0.0), (5.8, 0.0, 1.4), 0.95, 1.1, (0.95, 0.92, 0.86), steps=8)
    add_sphere(d, (-0.3, -0.5, 0.0), (1.0, 0.9, 0.9), (0.96, 0.93, 0.88))
    add_sphere(d, (-0.3, 0.5, 0.0), (1.0, 0.9, 0.9), (0.96, 0.93, 0.88))
    add_sphere(d, (8.2, 0.0, 2.2), (4.6, 3.2, 3.0), crust, rot=(0, 0, 12))
    for bx, by, bz in ((6.8, 1.6, 3.6), (9.4, -1.4, 3.8), (10.2, 1.2, 2.8), (7.5, -1.8, 2.4)):
        add_sphere(d, (bx, by, bz), (1.7, 1.5, 1.3), crust_hi)
    return d


def sculpt_fried_chicken(m):
    # 접시 위에 수북이 쌓인 바삭한 황금빛 닭다리 3개 + 소스 종지
    add_plate_base(m, 13.8)
    drum = build_drumstick()
    placements = [
        ((-6.2, -3.8, 2.8), (8.0, 20.0, 0.0)),
        ((-5.2, 4.2, 2.9), (10.0, -32.0, 0.0)),
        ((4.8, 4.6, 4.8), (18.0, -155.0, 0.0)),
    ]
    for loc, (p, y, r) in placements:
        t = ue.Transform()
        t.translation = ue.Vector(*loc)
        t.rotation = ue.Rotator(roll=r, pitch=p, yaw=y).quaternion()
        ue.GeometryScript_MeshEdits.append_mesh(m, drum, t)
    add_cone(m, (5.8, -5.8, 2.4), 2.4, 2.9, 2.4, (0.95, 0.95, 0.93), radial_steps=14)
    add_cyl(m, (5.8, -5.8, 4.3), 2.5, 0.5, (0.82, 0.16, 0.10), radial_steps=14)


def sculpt_pancakes(m):
    # 흰 접시 + 폭신한 3단 팬케이크 + 흘러내리는 메이플 시럽 + 노란 버터 조각
    add_plate_base(m, 13.6)
    side_col = (0.92, 0.76, 0.46)
    top_col = (0.74, 0.42, 0.14)
    for i in range(3):
        z = 2.4 + i * 2.5
        add_cyl(m, (0.0, 0.0, z), 8.2 - i * 0.25, 2.1, side_col, radial_steps=20)
        add_cyl(m, (0.0, 0.0, z + 1.85), 7.7 - i * 0.25, 0.35, top_col, radial_steps=20)
    syrup = (0.48, 0.20, 0.04)
    add_sphere(m, (0.0, 0.0, 9.75), (5.6, 5.2, 0.45), syrup)
    for ang_deg, drop_len in ((25, 4.2), (72, 3.0), (-45, 3.6)):
        a = math.radians(ang_deg)
        rx, ry = 7.6 * math.cos(a), 7.6 * math.sin(a)
        add_segment(m, (rx * 0.7, ry * 0.7, 9.6), (rx, ry, 9.4 - drop_len), 0.75, 0.55, syrup, steps=8)
    add_box(m, (0.2, -0.4, 10.7), (3.2, 3.0, 1.3), (0.98, 0.88, 0.32), rot=(0, 18, 0))


def sculpt_california_roll(m):
    # 검은 슬레이트 보드 위에 세워진 캘리포니아롤(우라마키: 주황 날치알 밥·김·아보카도·맛살·오이) 4조각
    add_box(m, (0.0, 0.0, 1.0), (18.0, 20.0, 1.2), (0.16, 0.17, 0.19))
    for rx, ry in ((-4.2, -4.6), (4.2, -4.2), (-4.0, 4.4), (4.4, 4.6)):
        add_cyl(m, (rx, ry, 1.1), 3.6, 3.6, (0.94, 0.44, 0.16), radial_steps=16)
        add_cyl(m, (rx, ry, 1.25), 3.45, 3.55, (0.97, 0.96, 0.92), radial_steps=16)
        add_cyl(m, (rx, ry, 1.35), 2.4, 3.55, (0.10, 0.14, 0.10), radial_steps=14)
        add_cyl(m, (rx - 0.7, ry - 0.5, 1.45), 1.05, 3.55, (0.38, 0.74, 0.22), radial_steps=10)
        add_cyl(m, (rx + 0.8, ry - 0.3, 1.45), 1.05, 3.55, (0.90, 0.24, 0.20), radial_steps=10)
        add_cyl(m, (rx, ry + 0.8, 1.45), 0.95, 3.55, (0.95, 0.88, 0.56), radial_steps=10)


def sculpt_fish_and_chips(m):
    # 흰 접시 + 바삭한 생선 필레 튀김 2조각 + 두툼한 감자튀김 더미 + 레몬 웨지 + 타르타르 소스
    add_plate_base(m, 14.2)
    for pos, yaw in (((2.6, 3.2, 3.8), -22.0), ((-1.8, 5.4, 4.8), -12.0)):
        add_sphere(m, pos, (7.4, 3.2, 1.7), (0.82, 0.52, 0.16), rot=(8, yaw, 6))
        add_sphere(m, (pos[0], pos[1], pos[2] + 0.5), (5.8, 2.3, 1.2), (0.90, 0.62, 0.22), rot=(8, yaw, 6))
    fries = [
        (-4.5, -5.8, 3.1, 18), (-2.5, -4.6, 3.2, -12), (-5.8, -2.8, 3.1, 35),
        (-3.2, -2.2, 4.1, -28), (-5.0, -4.2, 4.2, 8), (-1.5, -6.2, 3.6, 42),
        (-3.8, -5.2, 4.9, -18),
    ]
    for fx, fy, fz, yaw in fries:
        add_box(m, (fx, fy, fz), (7.2, 1.35, 1.35), (0.95, 0.76, 0.22), rot=(10, yaw, 5))
    add_sphere(m, (6.2, -2.8, 3.4), (2.8, 1.5, 1.6), (0.96, 0.84, 0.14), rot=(0, 30, 0))
    add_cone(m, (3.2, -6.6, 2.4), 2.3, 2.7, 2.2, (0.96, 0.96, 0.94), radial_steps=14)
    add_sphere(m, (3.2, -6.6, 4.6), (2.2, 2.2, 0.8), (0.98, 0.97, 0.88))


def sculpt_black_tea(m):
    # 도자기 찻잔 받침 + 손잡이 달린 찻잔 + 진한 호박빛 홍차 + 레몬 슬라이스 + 버터 비스킷
    add_plate_base(m, 12.4, (0.96, 0.95, 0.93), (0.92, 0.90, 0.87))
    porcelain = (0.97, 0.96, 0.94)
    tea_amber = (0.62, 0.16, 0.05)
    add_hollow_bowl(m, 4.6, 7.8, 8.2, 0.85, porcelain, tea_amber, radial_steps=18)
    add_cyl(m, (0.0, 0.0, 6.85), 6.85, 0.65, tea_amber, radial_steps=18)
    # 찻잔 손잡이 고리
    pts = [(0.0, 7.2, 7.2), (0.0, 10.2, 7.0), (0.0, 10.4, 4.6), (0.0, 6.2, 3.6)]
    for i in range(len(pts) - 1):
        add_segment(m, pts[i], pts[i + 1], 0.65, 0.65, porcelain, steps=8)
    # 찻잔 가장자리 레몬 슬라이스와 받침 위 비스킷
    add_cyl(m, (3.2, -4.8, 7.2), 2.2, 0.5, (0.96, 0.84, 0.16), rot=(55, -35, 0), radial_steps=14)
    add_cyl(m, (-6.8, -5.2, 2.5), 2.6, 0.9, (0.84, 0.62, 0.32), radial_steps=14)


def sculpt_scone(m):
    # 흰 디저트 접시 + 클로티드 크림과 딸기잼을 샌드한 영국식 스콘 2개
    add_plate_base(m, 13.0)
    for pos, yaw in (((-2.6, -3.4, 2.4), 15.0), ((3.2, 3.6, 2.4), -25.0)):
        sub = ue.DynamicMesh()
        add_cyl(sub, (0.0, 0.0, 0.0), 4.4, 2.6, (0.84, 0.62, 0.34), radial_steps=14)
        add_sphere(sub, (0.0, 0.0, 3.0), (4.3, 4.3, 1.3), (0.98, 0.96, 0.90))
        add_sphere(sub, (0.0, 0.0, 3.9), (3.9, 3.9, 1.0), (0.80, 0.10, 0.16))
        add_cyl(sub, (0.0, 0.0, 4.4), 4.2, 2.3, (0.86, 0.64, 0.36), radial_steps=14)
        add_cyl(sub, (0.0, 0.0, 6.5), 3.7, 0.4, (0.76, 0.48, 0.18), radial_steps=14)
        t = ue.Transform()
        t.translation = ue.Vector(*pos)
        t.rotation = ue.Rotator(roll=0.0, pitch=0.0, yaw=yaw).quaternion()
        ue.GeometryScript_MeshEdits.append_mesh(m, sub, t)


def sculpt_curry(m):
    # 양쪽 황동 고리 손잡이가 달린 인도 카라히 그릇 + 진한 주황 마살라 커리 + 크림 스월 + 고수 잎
    brass = (0.78, 0.54, 0.18)
    add_hollow_bowl(m, 7.8, 12.0, 7.2, 1.0, brass, (0.84, 0.34, 0.07), radial_steps=18)
    for side in (-1.0, 1.0):
        add_ring(m, (0.0, side * 12.8, 6.2), 2.0, 0.48, brass, segments=10)
    add_cyl(m, (0.0, 0.0, 5.7), 10.6, 0.65, (0.84, 0.34, 0.07), radial_steps=18)
    add_ring(m, (0.0, 0.0, 6.45), 5.2, 0.55, (0.98, 0.94, 0.84), segments=14)
    for cx, cy in ((-2.8, -1.8), (2.6, 1.6), (-1.2, 3.0), (2.2, -2.8)):
        add_box(m, (cx, cy, 6.5), (2.2, 1.8, 1.3), (0.74, 0.26, 0.06), rot=(8, 25, 5))
    add_sphere(m, (-0.8, 0.2, 6.8), (1.8, 1.0, 0.4), (0.16, 0.58, 0.18), rot=(0, 28, 0))
    add_sphere(m, (1.0, -0.6, 6.8), (1.6, 0.9, 0.4), (0.20, 0.64, 0.20), rot=(0, -32, 0))


def build_naan_bread():
    n = ue.DynamicMesh()
    dough = (0.90, 0.74, 0.46)
    char = (0.48, 0.26, 0.10)
    add_sphere(n, (-1.5, 0.0, 0.8), (6.5, 4.8, 0.85), dough)
    add_sphere(n, (3.8, 0.0, 0.85), (4.8, 3.1, 0.8), dough)
    add_sphere(n, (7.2, 0.0, 0.9), (2.6, 1.6, 0.75), dough)
    for bx, by in ((-3.2, -1.6), (0.8, 1.5), (4.2, -0.8), (-0.8, -2.0)):
        add_sphere(n, (bx, by, 1.55), (1.3, 1.0, 0.35), char)
        add_sphere(n, (bx + 1.0, by + 0.5, 1.6), (0.55, 0.4, 0.25), (0.20, 0.58, 0.18))
    return n


def sculpt_naan(m):
    # 접시 위에 겹쳐 놓인 화덕 구운 물방울 모양 난 2장
    add_plate_base(m, 14.0)
    bread = build_naan_bread()
    for loc, (p, y, r) in (((-1.5, -2.6, 2.3), (4.0, -24.0, 0.0)), ((1.2, 2.8, 3.3), (10.0, 22.0, -6.0))):
        t = ue.Transform()
        t.translation = ue.Vector(*loc)
        t.rotation = ue.Rotator(roll=r, pitch=p, yaw=y).quaternion()
        ue.GeometryScript_MeshEdits.append_mesh(m, bread, t)


def sculpt_lassi(m):
    # 나무 코스터 + 높은 유리잔에 담긴 황금빛 망고·요거트 라씨 + 거품 토핑 + 빨대
    add_cyl(m, (0.0, 0.0, 0.0), 10.6, 0.9, (0.76, 0.60, 0.40), radial_steps=18)
    add_cone(m, (0.0, 0.0, 0.9), 4.2, 5.6, 15.6, (0.82, 0.90, 0.95), radial_steps=18)
    add_cone(m, (0.0, 0.0, 1.5), 4.0, 5.35, 13.8, (0.96, 0.76, 0.24), radial_steps=18)
    add_sphere(m, (0.0, 0.0, 15.6), (5.2, 5.2, 1.6), (0.98, 0.95, 0.86))
    for px, py in ((-1.6, -1.2), (1.4, 0.8), (0.2, -2.0), (-0.8, 1.8)):
        add_sphere(m, (px, py, 17.0), (0.7, 0.5, 0.4), (0.34, 0.68, 0.22))
    add_segment(m, (1.2, 1.2, 13.5), (4.4, 4.0, 21.8), 0.55, 0.55, (0.88, 0.20, 0.18), steps=10)


def sculpt_malatang(m):
    # 깊은 흰 그릇 + 새빨간 마라 국물 + 청경채 + 연근 슬라이스 + 어묵볼 꼬치 + 목이버섯·홍고추 (소고기 없음)
    add_hollow_bowl(m, 8.2, 13.2, 7.8, 1.1, (0.96, 0.95, 0.93), (0.76, 0.11, 0.05))
    add_cyl(m, (0.0, 0.0, 6.2), 11.6, 0.65, (0.76, 0.11, 0.05), radial_steps=18)
    # 청경채
    add_sphere(m, (-4.8, -3.2, 7.2), (3.6, 2.2, 1.1), (0.16, 0.58, 0.18), rot=(12, 28, 0))
    add_sphere(m, (-3.2, -2.2, 7.3), (2.2, 1.4, 0.9), (0.72, 0.88, 0.58), rot=(10, 28, 0))
    # 연근 슬라이스(구멍 표현)
    add_cyl(m, (4.2, -2.8, 6.8), 3.1, 0.65, (0.94, 0.88, 0.76), radial_steps=14)
    for k in range(5):
        a = math.tau * k / 5.0
        add_cyl(m, (4.2 + 1.5 * math.cos(a), -2.8 + 1.5 * math.sin(a), 6.95), 0.45, 0.6, (0.76, 0.11, 0.05), radial_steps=8)
    # 꼬치 어묵볼 2개 + 대나무 꼬치
    add_segment(m, (-3.5, 4.8, 7.2), (6.5, 2.2, 9.2), 0.26, 0.22, (0.82, 0.68, 0.42))
    add_sphere(m, (-1.2, 4.2, 7.6), (2.0, 2.0, 1.8), (0.95, 0.84, 0.64))
    add_sphere(m, (2.2, 3.3, 8.2), (2.0, 2.0, 1.8), (0.95, 0.84, 0.64))
    # 목이버섯과 홍고추
    add_sphere(m, (-1.0, -5.2, 7.1), (2.2, 1.6, 0.9), (0.14, 0.11, 0.10), rot=(10, -20, 0))
    add_segment(m, (0.5, -0.5, 7.1), (3.8, 0.8, 7.3), 0.55, 0.25, (0.88, 0.08, 0.06))


def sculpt_dim_sum(m):
    # 둥근 대나무 찜기(테두리 띠) + 주름 잡힌 흰 딤섬(샤오롱바오) 4개
    bamboo = (0.80, 0.62, 0.36)
    bamboo_dark = (0.62, 0.46, 0.24)
    add_hollow_bowl(m, 12.2, 12.4, 6.8, 1.1, bamboo, bamboo_dark, radial_steps=20)
    add_ring(m, (0.0, 0.0, 1.8), 12.45, 0.42, bamboo_dark, segments=20)
    add_ring(m, (0.0, 0.0, 4.4), 12.45, 0.42, bamboo_dark, segments=20)
    add_cyl(m, (0.0, 0.0, 4.2), 11.1, 0.5, bamboo_dark, radial_steps=18)
    dumpling_col = (0.97, 0.96, 0.92)
    for dx, dy in ((-3.6, -3.6), (3.6, -3.6), (-3.6, 3.6), (3.6, 3.6)):
        add_sphere(m, (dx, dy, 5.8), (3.3, 3.3, 2.4), dumpling_col)
        add_cone(m, (dx, dy, 7.4), 1.3, 0.35, 1.2, (0.92, 0.90, 0.84), radial_steps=10)


def sculpt_guobaorou(m):
    # 흰 접시 위에 수북이 쌓인 황금 주홍빛 꿔바로우 조각들과 당근·파채 고명
    add_plate_base(m, 13.8)
    slices = [
        ((-3.8, -2.8, 3.2), (14, 25, 8)),
        ((3.4, -2.4, 3.3), (-12, -30, 6)),
        ((-2.2, 3.4, 3.4), (10, -18, -10)),
        ((3.2, 3.2, 3.6), (-16, 32, 8)),
        ((0.0, -0.2, 4.8), (18, 8, -12)),
        ((0.6, 1.4, 5.9), (-14, -40, 10)),
    ]
    for loc, rot in slices:
        add_box(m, loc, (6.8, 4.4, 1.15), (0.86, 0.44, 0.10), rot=rot)
        add_box(m, (loc[0], loc[1], loc[2] + 0.2), (5.6, 3.4, 0.95), (0.94, 0.56, 0.16), rot=rot)
    for i in range(-2, 3):
        add_segment(m, (-2.0, i * 0.7, 6.6), (2.2, i * 0.7 + 0.5, 6.9), 0.25, 0.25, (0.92, 0.34, 0.08))
        add_segment(m, (-1.8 + i * 0.6, -1.6, 6.7), (1.6 + i * 0.6, 1.8, 7.0), 0.25, 0.25, (0.38, 0.76, 0.24))


def sculpt_pasta(m):
    # 파스타 볼 + 돌돌 말린 스파게티 면 둥지 + 붉은 토마토 마리나라 소스 + 생바질 잎 (소고기 없음)
    add_plate_base(m, 14.0)
    noodle = (0.94, 0.76, 0.28)
    add_sphere(m, (0.0, 0.0, 3.6), (8.6, 8.6, 2.2), noodle)
    for r, z in ((7.2, 4.0), (5.4, 4.9), (3.6, 5.6)):
        add_ring(m, (0.0, 0.0, z), r, 0.72, (0.88, 0.68, 0.20), segments=16)
    add_sphere(m, (0.0, 0.0, 6.1), (4.8, 4.6, 1.4), (0.78, 0.14, 0.08))
    add_sphere(m, (-1.0, 0.4, 7.4), (2.2, 1.1, 0.4), (0.16, 0.58, 0.16), rot=(10, 28, 0))
    add_sphere(m, (1.2, -0.6, 7.4), (2.0, 1.0, 0.4), (0.20, 0.64, 0.18), rot=(-8, -35, 0))


def sculpt_risotto(m):
    # 넓은 접시 + 사프란 크림 리소토 쌀알 층 + 구운 양송이버섯 슬라이스 + 파슬리
    add_plate_base(m, 14.2)
    add_sphere(m, (0.0, 0.0, 3.1), (9.6, 9.6, 1.6), (0.96, 0.86, 0.48))
    for k in range(10):
        a = math.tau * k / 10.0
        rad = 3.5 + (k % 3) * 1.8
        add_sphere(m, (rad * math.cos(a), rad * math.sin(a), 4.35), (0.9, 0.5, 0.35), (0.98, 0.92, 0.66), rot=(0, k * 37, 0))
    for mx, my, yaw in ((-2.4, -1.6, 20), (2.6, -1.2, -25), (0.2, 2.4, 12)):
        add_sphere(m, (mx, my, 4.7), (2.2, 1.6, 0.65), (0.48, 0.34, 0.22), rot=(6, yaw, 0))
        add_box(m, (mx + 0.8, my + 0.6, 4.6), (1.0, 0.9, 0.6), (0.62, 0.48, 0.34), rot=(6, yaw, 0))
    add_sphere(m, (0.0, 0.0, 5.1), (1.5, 0.8, 0.35), (0.18, 0.60, 0.18), rot=(0, 25, 0))


def sculpt_pizza_slice(m, offset_xy, yaw_deg):
    sub = ue.DynamicMesh()
    length = 13.5
    half_w = 6.8
    steps = 10
    for i in range(steps):
        t0 = i / float(steps)
        x = -5.5 + t0 * length
        w = max(0.8, (1.0 - t0) * half_w * 2.0)
        add_box(sub, (x, 0.0, 1.1), (length / steps + 0.35, w, 1.0), (0.86, 0.62, 0.28))
        if t0 < 0.88:
            add_box(sub, (x, 0.0, 1.65), (length / steps + 0.25, w * 0.90, 0.45), (0.78, 0.14, 0.08))
    for k in range(6):
        y0 = -half_w + k * (2.0 * half_w / 6.0)
        y1 = -half_w + (k + 1) * (2.0 * half_w / 6.0)
        add_segment(sub, (-5.8, y0, 1.55), (-5.8, y1, 1.55), 1.45, 1.45, (0.78, 0.48, 0.18), steps=10)
    for cx, cy, r in ((-2.4, -2.2, 2.5), (-2.0, 2.4, 2.3), (1.6, -0.2, 2.4), (4.6, 0.0, 1.5)):
        add_sphere(sub, (cx, cy, 1.85), (r, r * 0.88, 0.45), (0.98, 0.93, 0.74))
    add_sphere(sub, (-0.2, 0.4, 2.2), (1.8, 1.0, 0.38), (0.16, 0.56, 0.16), rot=(0, 28, 0))
    add_sphere(sub, (1.0, -1.0, 2.2), (1.5, 0.9, 0.38), (0.20, 0.62, 0.18), rot=(0, -32, 0))
    for ox, oy in ((-3.2, 0.2), (2.6, 1.2)):
        add_cyl(sub, (ox, oy, 1.85), 0.95, 0.55, (0.12, 0.11, 0.13), radial_steps=10)
        add_cyl(sub, (ox, oy, 1.92), 0.42, 0.52, (0.78, 0.14, 0.08), radial_steps=8)
    t = ue.Transform()
    t.translation = ue.Vector(offset_xy[0], offset_xy[1], 0.6)
    t.rotation = ue.Rotator(roll=0.0, pitch=0.0, yaw=yaw_deg).quaternion()
    ue.GeometryScript_MeshEdits.append_mesh(m, sub, t)


def sculpt_pizza(m):
    # 나무 피자 보드 + 마르게리타 피자 2조각 (소고기 없음)
    add_cyl(m, (0.0, 0.0, 0.0), 13.4, 1.1, (0.72, 0.50, 0.28), radial_steps=20)
    sculpt_pizza_slice(m, (-1.8, -3.8), 16.0)
    sculpt_pizza_slice(m, (2.2, 4.2), -148.0)


# ==================== 2차 음식 15종 3D 조형 (국기·계열 표시·소고기 없음) ====================

def sculpt_rosti(m):
    # 검은 무쇠 팬 + 노릇한 감자채 전 + 사워크림 + 쪽파
    iron = (0.13, 0.13, 0.14)
    add_cone(m, (0.0, 0.0, 0.0), 11.6, 13.0, 2.6, iron, radial_steps=20)
    add_segment(m, (12.0, 0.0, 2.0), (21.0, 0.0, 3.0), 1.3, 1.1, iron)
    add_cyl(m, (0.0, 0.0, 2.2), 10.6, 2.2, (0.88, 0.62, 0.20), radial_steps=20)
    for k in range(26):
        a = k * 2.4
        rad = 1.4 + (k % 7) * 1.4
        x, y = rad * math.cos(a), rad * math.sin(a)
        dx, dy = 2.0 * math.cos(a * 1.7), 2.0 * math.sin(a * 1.7)
        col = (0.80, 0.50, 0.12) if k % 3 else (0.96, 0.78, 0.36)
        add_segment(m, (x - dx, y - dy, 4.5), (x + dx, y + dy, 4.8), 0.45, 0.45, col, steps=6)
    add_sphere(m, (0.0, 0.0, 5.3), (3.6, 3.4, 1.4), (0.98, 0.97, 0.94))
    for gx, gy in ((-1.2, 0.6), (0.8, -1.0), (1.4, 1.2), (-0.4, -1.6)):
        add_cyl(m, (gx, gy, 6.3), 0.5, 0.4, (0.20, 0.62, 0.20), radial_steps=8)


def sculpt_chocolate(m):
    # 흰 접시 + 은박지를 벗긴 판 초콜릿 + 동그란 초콜릿 봉봉
    add_plate_base(m, 13.2)
    dark = (0.27, 0.13, 0.06)
    add_box(m, (-1.5, 0.5, 4.0), (16.0, 10.5, 1.2), dark, rot=(0, 20, 0))
    c20, s20 = math.cos(math.radians(20)), math.sin(math.radians(20))
    for i in range(4):
        for j in range(3):
            lx, ly = -5.7 + i * 3.8, -3.3 + j * 3.3
            add_box(m, (-1.5 + lx * c20 - ly * s20, 0.5 + lx * s20 + ly * c20, 4.8), (3.2, 2.7, 0.9), (0.34, 0.17, 0.08), rot=(0, 20, 0))
    add_box(m, (-8.2, -2.1, 4.1), (5.0, 11.4, 1.8), (0.82, 0.84, 0.88), rot=(0, 20, 0))
    for x, y, col in ((6.8, 6.4, (0.90, 0.82, 0.68)), (2.0, 9.0, (0.22, 0.10, 0.05)), (7.6, -5.4, (0.46, 0.24, 0.12))):
        add_sphere(m, (x, y, 4.2), (2.5, 2.5, 2.0), col)
        add_sphere(m, (x, y, 6.0), (0.7, 0.7, 0.4), (0.96, 0.90, 0.74))


def sculpt_fondue(m):
    # 빨간 퐁듀 냄비와 받침 불 + 녹은 치즈 + 빵을 꽂은 꼬치 + 빵 조각
    add_cyl(m, (0.0, 0.0, 0.0), 11.8, 0.9, (0.72, 0.52, 0.32), radial_steps=18)
    metal = (0.24, 0.24, 0.26)
    for k in range(3):
        a = math.tau * k / 3.0
        add_segment(m, (8.0 * math.cos(a), 8.0 * math.sin(a), 0.9), (6.6 * math.cos(a), 6.6 * math.sin(a), 5.4), 0.6, 0.6, metal)
    add_cone(m, (0.0, 0.0, 0.9), 2.2, 1.2, 2.6, (0.96, 0.56, 0.12), radial_steps=12)
    red = (0.74, 0.10, 0.09)
    add_cone(m, (0.0, 0.0, 4.8), 6.6, 8.6, 5.6, red, radial_steps=18)
    add_ring(m, (0.0, 0.0, 10.2), 8.2, 0.75, red, segments=18)
    add_segment(m, (8.0, 0.0, 8.8), (15.6, 0.0, 10.2), 1.0, 0.9, (0.36, 0.22, 0.12))
    add_cyl(m, (0.0, 0.0, 9.5), 7.8, 0.6, (0.98, 0.82, 0.28), radial_steps=18)
    for a, l in ((1.9, 8.0), (2.7, 7.0)):
        x, y = math.cos(a), math.sin(a)
        add_segment(m, (x * 2.6, y * 2.6, 10.2), (x * (2.6 + l), y * (2.6 + l), 15.5), 0.32, 0.32, (0.78, 0.80, 0.84))
        add_box(m, (x * 2.8, y * 2.8, 11.3), (2.8, 2.8, 2.6), (0.90, 0.70, 0.38), rot=(10, 30, 0))
    for x, y, yaw in ((-8.8, -5.4, 20), (-6.0, -8.8, -15), (-9.4, -1.8, 45)):
        add_box(m, (x, y, 2.3), (2.9, 2.9, 2.7), (0.92, 0.74, 0.42), rot=(0, yaw, 0))


def build_croissant():
    n = ue.DynamicMesh()
    segs = 7
    for i in range(segs):
        u = (i - (segs - 1) * 0.5) / ((segs - 1) * 0.5)
        ang = u * 1.25
        r = 3.3 * (1.0 - 0.62 * abs(u)) + 0.4
        x, y = 7.2 * math.sin(ang), 7.2 * (math.cos(ang) - 0.75)
        col = (0.82, 0.50, 0.16) if i % 2 else (0.92, 0.64, 0.26)
        add_sphere(n, (x, y, r * 0.9), (1.9, r * 1.05, r), col, rot=(0, math.degrees(-ang), 0))
    return n


def sculpt_croissant(m):
    # 흰 접시 + 초승달 모양 크루아상 2개 + 딸기잼 종지
    add_plate_base(m, 13.8)
    roll = build_croissant()
    for loc, yaw in (((-1.0, -6.2, 2.3), 6.0), ((-1.0, 6.2, 2.3), -174.0)):
        t = ue.Transform()
        t.translation = ue.Vector(*loc)
        t.rotation = ue.Rotator(roll=0.0, pitch=0.0, yaw=yaw).quaternion()
        ue.GeometryScript_MeshEdits.append_mesh(m, roll, t)
    add_cone(m, (9.8, 0.0, 2.3), 2.0, 2.5, 2.0, (0.96, 0.96, 0.95), radial_steps=12)
    add_sphere(m, (9.8, 0.0, 4.2), (2.0, 2.0, 0.6), (0.76, 0.08, 0.14))


def sculpt_baguette(m):
    # 나무 도마 + 칼집 난 긴 바게트 + 잘라 놓은 조각 3개 + 버터
    add_box(m, (0.0, 0.0, 1.2), (25.0, 14.0, 1.2), (0.70, 0.49, 0.28))
    crust = (0.80, 0.50, 0.18)
    add_sphere(m, (-1.5, 2.4, 3.8), (12.0, 3.2, 2.7), crust)
    for x in (-9.0, -4.8, -0.6, 3.6, 7.4):
        add_segment(m, (x - 1.4, 1.0, 6.1), (x + 1.4, 3.6, 6.1), 0.55, 0.55, (0.97, 0.86, 0.58), steps=6)
    for x in (-7.0, -2.2, 2.6):
        add_cyl(m, (x, -4.2, 2.9), 2.5, 1.2, crust, rot=(68, 90, 0), radial_steps=14)
        add_cyl(m, (x, -5.0, 3.1), 2.1, 0.5, (0.97, 0.90, 0.70), rot=(68, 90, 0), radial_steps=14)
    add_box(m, (8.2, -4.0, 2.6), (4.0, 2.6, 1.8), (0.98, 0.88, 0.36), rot=(0, 12, 0))


def sculpt_macaron(m):
    # 분홍 접시 + 다섯 가지 색 마카롱 7개
    add_plate_base(m, 13.2, (0.97, 0.93, 0.95), (0.93, 0.88, 0.91))
    cols = [(0.95, 0.56, 0.66), (0.62, 0.84, 0.58), (0.96, 0.82, 0.42), (0.68, 0.54, 0.82), (0.56, 0.34, 0.22)]
    spots = [(-5.0, -3.6, 2.4), (3.8, -5.0, 2.4), (6.2, 2.8, 2.4), (-1.2, 6.2, 2.4), (-6.4, 3.4, 2.4), (0.2, 0.2, 2.4), (0.6, 0.0, 8.2)]
    for k, (x, y, z) in enumerate(spots):
        col = cols[k % 5]
        add_cyl(m, (x, y, z), 3.2, 1.2, col, radial_steps=16)
        add_cyl(m, (x, y, z + 1.2), 2.9, 1.2, (0.98, 0.95, 0.90), radial_steps=16)
        add_cyl(m, (x, y, z + 2.4), 3.2, 0.8, col, radial_steps=16)
        add_sphere(m, (x, y, z + 3.2), (3.1, 3.1, 1.4), col)


def sculpt_paella(m):
    # 손잡이 두 개 달린 넓은 검은 팬 + 노란 밥 + 새우·홍합·콩·레몬
    iron = (0.15, 0.15, 0.16)
    add_cone(m, (0.0, 0.0, 0.0), 12.2, 14.2, 3.0, iron, radial_steps=22)
    for side in (-1.0, 1.0):
        add_ring(m, (0.0, side * 15.0, 2.8), 2.4, 0.55, (0.62, 0.14, 0.10), segments=10)
    add_cyl(m, (0.0, 0.0, 2.4), 12.8, 0.9, (0.95, 0.70, 0.16), radial_steps=22)
    for k in range(18):
        a = k * 2.1
        rad = 2.0 + (k % 5) * 2.2
        add_sphere(m, (rad * math.cos(a), rad * math.sin(a), 3.4), (1.2, 0.8, 0.45), (0.98, 0.80, 0.30), rot=(0, k * 40, 0))
    for k in range(4):
        a = math.tau * k / 4.0 + 0.4
        cx, cy = 6.6 * math.cos(a), 6.6 * math.sin(a)
        for j in range(5):
            b = a + 0.6 + j * 0.55
            add_sphere(m, (cx + 2.2 * math.cos(b), cy + 2.2 * math.sin(b), 4.3), (1.3 - j * 0.14, 1.1 - j * 0.1, 1.1 - j * 0.1), (0.95, 0.45, 0.28))
    for k in range(4):
        a = math.tau * k / 4.0 + 1.2
        x, y = 9.6 * math.cos(a), 9.6 * math.sin(a)
        add_sphere(m, (x, y, 4.0), (2.3, 1.3, 0.8), (0.10, 0.10, 0.16), rot=(16, math.degrees(a), 0))
        add_sphere(m, (x, y, 4.6), (1.4, 0.8, 0.6), (0.96, 0.66, 0.30), rot=(16, math.degrees(a), 0))
    for k in range(9):
        a = k * 0.7
        add_sphere(m, (3.8 * math.cos(a * 2.0), 3.8 * math.sin(a * 1.3), 3.9), (0.7, 0.7, 0.6), (0.26, 0.62, 0.18))
    for x, y, yaw in ((0.0, 0.2, 0), (-3.0, -2.0, 60)):
        add_sphere(m, (x, y, 4.4), (2.4, 1.3, 1.2), (0.98, 0.88, 0.22), rot=(0, yaw, 0))


def sculpt_churros(m):
    # 흰 접시 + 골이 진 막대 추로스 5개 + 진한 초콜릿 컵
    add_plate_base(m, 14.0)
    sticks = [((-9.0, -4.6, 3.6), (6.0, -7.0, 3.6)), ((-9.6, -1.4, 3.6), (6.4, -3.2, 3.6)), ((-9.2, 2.0, 3.6), (4.0, 1.2, 3.6)),
              ((-8.0, -3.8, 5.9), (6.0, -1.0, 5.9)), ((-8.6, 0.6, 5.8), (5.0, -5.4, 5.9))]
    for p0, p1 in sticks:
        for dy, dz in ((0.0, 0.55), (0.5, 0.0), (-0.5, 0.0), (0.0, -0.5)):
            add_segment(m, (p0[0], p0[1] + dy, p0[2] + dz), (p1[0], p1[1] + dy, p1[2] + dz), 0.85, 0.85, (0.80, 0.50, 0.20), steps=6)
        for u in (0.15, 0.4, 0.65, 0.9):
            add_sphere(m, (p0[0] + (p1[0] - p0[0]) * u, p0[1] + (p1[1] - p0[1]) * u, p0[2] + 1.2), (0.6, 0.6, 0.4), (0.98, 0.95, 0.88))
    add_cone(m, (6.8, 6.4, 2.3), 2.8, 3.8, 5.0, (0.95, 0.95, 0.96), radial_steps=16)
    add_cyl(m, (6.8, 6.4, 6.6), 3.4, 0.9, (0.24, 0.11, 0.05), radial_steps=16)


def sculpt_gazpacho(m):
    # 유리 볼 + 차가운 붉은 토마토 수프 + 오이·파프리카·크루통 + 올리브유
    add_plate_base(m, 13.0)
    add_hollow_bowl(m, 6.6, 11.2, 8.6, 0.9, (0.80, 0.88, 0.92), (0.86, 0.22, 0.10))
    add_cyl(m, (0.0, 0.0, 6.9), 10.0, 0.7, (0.88, 0.26, 0.12), radial_steps=18)
    for k in range(7):
        a = k * 0.9
        x, y = (2.0 + (k % 3) * 1.9) * math.cos(a), (2.0 + (k % 3) * 1.9) * math.sin(a)
        col = ((0.50, 0.78, 0.34), (0.98, 0.80, 0.20), (0.40, 0.70, 0.28))[k % 3]
        add_box(m, (x, y, 8.0), (1.5, 1.5, 1.1), col, rot=(8, k * 33, 5))
    for x, y in ((-5.4, 3.4), (-3.8, 5.4), (-6.4, 1.2)):
        add_box(m, (x, y, 8.2), (2.1, 2.1, 1.7), (0.86, 0.62, 0.28), rot=(10, x * 20, 6))
    add_sphere(m, (4.6, -3.8, 7.6), (2.4, 1.3, 0.25), (0.84, 0.74, 0.16), rot=(0, 30, 0))
    add_sphere(m, (1.2, 0.4, 8.4), (1.9, 0.9, 0.4), (0.16, 0.56, 0.18), rot=(10, 40, 0))


def sculpt_feijoada(m):
    # 검은 냄비의 검은콩 스튜(소고기 없음) + 흰쌀밥 + 초록 케일 + 오렌지
    add_plate_base(m, 14.4, (0.94, 0.92, 0.86), (0.90, 0.87, 0.80))
    pot = ue.DynamicMesh()
    add_hollow_bowl(pot, 5.4, 7.4, 6.2, 1.0, (0.20, 0.13, 0.10), (0.13, 0.07, 0.06))
    add_cyl(pot, (0.0, 0.0, 4.8), 6.4, 0.6, (0.17, 0.09, 0.08), radial_steps=16)
    for k in range(14):
        a = k * 2.0
        rad = 0.8 + (k % 5) * 1.1
        add_sphere(pot, (rad * math.cos(a), rad * math.sin(a), 5.6), (0.95, 0.65, 0.55), (0.07, 0.05, 0.06), rot=(0, k * 50, 0))
    for x, y in ((-2.0, 1.2), (2.2, -1.6)):
        add_cyl(pot, (x, y, 5.5), 1.2, 0.8, (0.70, 0.30, 0.20), radial_steps=10)
    t = ue.Transform()
    t.translation = ue.Vector(-3.8, -1.2, 2.3)
    ue.GeometryScript_MeshEdits.append_mesh(m, pot, t)
    add_sphere(m, (6.6, -4.6, 3.6), (4.0, 3.8, 2.8), (0.97, 0.96, 0.93))
    for x, y, yaw in ((6.8, 3.0, 10), (8.2, 1.4, 60), (5.4, 5.2, -30), (7.4, 4.8, 80)):
        add_sphere(m, (x, y, 3.3), (2.4, 1.1, 0.9), (0.12, 0.40, 0.14), rot=(10, yaw, 0))
    for x, y, yaw in ((-1.0, 9.6, 0), (2.4, 9.0, 25)):
        add_cyl(m, (x, y, 2.6), 2.6, 0.7, (0.97, 0.56, 0.10), rot=(14, yaw, 0), radial_steps=14)
        add_cyl(m, (x, y, 2.8), 2.1, 0.65, (0.99, 0.72, 0.28), rot=(14, yaw, 0), radial_steps=14)


def sculpt_acai_bowl(m):
    # 코코넛 껍질 그릇 + 보라색 아사이 + 바나나·딸기·그래놀라·코코넛
    add_cyl(m, (0.0, 0.0, 0.0), 8.0, 1.0, (0.62, 0.46, 0.30), radial_steps=16)
    add_hollow_bowl(m, 7.2, 12.0, 8.0, 1.2, (0.34, 0.22, 0.14), (0.30, 0.10, 0.34))
    add_sphere(m, (0.0, 0.0, 6.6), (10.4, 10.4, 1.9), (0.33, 0.11, 0.38))
    for k in range(5):
        y = -5.6 + k * 2.6
        add_cyl(m, (-5.2 + abs(k - 2) * 0.5, y, 7.8), 2.0, 0.8, (0.98, 0.92, 0.66), rot=(10, 0, 8), radial_steps=12)
    for x, y in ((4.8, -5.0), (6.4, -1.6), (6.0, 2.0), (3.8, 5.2)):
        add_sphere(m, (x, y, 8.2), (1.5, 1.4, 1.5), (0.86, 0.12, 0.18))
    for k in range(14):
        a = k * 1.9
        add_box(m, (0.6 + 2.0 * math.cos(a), 4.4 * math.sin(a * 0.6), 8.7), (1.3, 1.0, 0.8), ((0.78, 0.54, 0.24), (0.66, 0.40, 0.16))[k % 2], rot=(k * 11, k * 37, 0))
    for k in range(6):
        add_segment(m, (-1.6 + k * 0.8, -6.8, 8.4), (-1.0 + k * 0.8, -5.2, 8.9), 0.25, 0.25, (0.99, 0.98, 0.95), steps=6)


def sculpt_pao_de_queijo(m):
    # 나무 바구니 + 동글동글한 치즈빵 7개 + 초록 천
    basket = (0.66, 0.44, 0.22)
    add_cone(m, (0.0, 0.0, 0.0), 9.6, 12.4, 4.6, basket, radial_steps=18)
    for z in (1.4, 3.0, 4.4):
        add_ring(m, (0.0, 0.0, z), 10.6 + z * 0.4, 0.55, (0.54, 0.34, 0.16), segments=18)
    add_cyl(m, (0.0, 0.0, 4.2), 11.4, 0.6, (0.30, 0.58, 0.36), radial_steps=18)
    for k, (x, y, z) in enumerate([(-6.0, -2.4, 6.4), (-1.6, -6.2, 6.4), (4.4, -4.4, 6.4), (6.2, 1.8, 6.4), (1.6, 6.2, 6.4), (-4.4, 4.6, 6.4), (0.2, 0.0, 9.6)]):
        add_sphere(m, (x, y, z), (3.5, 3.4, 3.1), ((0.97, 0.80, 0.42), (0.95, 0.74, 0.34))[k % 2])
        add_sphere(m, (x + 0.4, y - 0.3, z + 2.0), (1.9, 1.8, 1.2), (0.84, 0.54, 0.18))


def sculpt_momo(m):
    # 대나무 찜기 + 주름 잡은 둥근 만두 5개(채소소) + 붉은 소스
    bamboo = (0.82, 0.66, 0.40)
    add_cyl(m, (0.0, 0.0, 0.0), 12.8, 1.0, (0.56, 0.40, 0.22), radial_steps=20)
    add_cyl(m, (0.0, 0.0, 1.0), 12.4, 0.6, (0.90, 0.80, 0.58), radial_steps=20)
    add_ring(m, (0.0, 0.0, 2.0), 12.4, 0.9, bamboo, segments=20)
    spots = [(-5.6, -4.0), (0.2, -7.0), (6.2, -3.6), (-4.6, 3.6), (2.0, 1.2)]
    for x, y in spots:
        add_sphere(m, (x, y, 3.2), (3.5, 3.5, 2.4), (0.96, 0.94, 0.88))
        for k in range(8):
            a = math.tau * k / 8.0
            add_segment(m, (x + 2.7 * math.cos(a), y + 2.7 * math.sin(a), 4.2), (x, y, 6.4), 0.55, 0.4, (0.90, 0.87, 0.78), steps=6)
        add_sphere(m, (x, y, 6.4), (0.9, 0.9, 0.7), (0.92, 0.89, 0.80))
    add_cone(m, (5.4, 6.8, 1.5), 2.6, 3.4, 2.4, (0.36, 0.22, 0.14), radial_steps=14)
    add_cyl(m, (5.4, 6.8, 3.4), 2.9, 0.5, (0.82, 0.20, 0.08), radial_steps=14)
    for x, y, yaw in ((-3.2, 9.0, 20), (-0.6, 8.4, -20)):
        add_sphere(m, (x, y, 2.4), (1.9, 0.9, 0.4), (0.18, 0.58, 0.20), rot=(0, yaw, 0))


def sculpt_tsampa(m):
    # 나무 그릇 + 구운 보릿가루 + 손으로 뭉친 경단 + 나무 숟가락
    add_cyl(m, (0.0, 0.0, 0.0), 13.0, 0.8, (0.50, 0.16, 0.14), radial_steps=20)
    add_ring(m, (0.0, 0.0, 0.8), 12.0, 0.5, (0.90, 0.70, 0.26), segments=20)
    bowl = ue.DynamicMesh()
    add_hollow_bowl(bowl, 5.6, 8.8, 6.6, 1.1, (0.46, 0.28, 0.15), (0.78, 0.62, 0.40))
    add_cone(bowl, (0.0, 0.0, 5.2), 7.8, 1.2, 4.2, (0.84, 0.69, 0.46), radial_steps=16)
    t = ue.Transform()
    t.translation = ue.Vector(-2.8, -1.8, 0.8)
    ue.GeometryScript_MeshEdits.append_mesh(m, bowl, t)
    for x, y, z in ((6.6, 4.4, 2.8), (2.6, 8.2, 2.8), (8.6, 0.4, 2.8), (5.6, 7.0, 6.0)):
        add_sphere(m, (x, y, z), (2.4, 2.2, 2.0), (0.70, 0.53, 0.32))
    add_segment(m, (-3.0, -2.0, 9.0), (-11.0, 5.6, 13.0), 0.6, 0.5, (0.62, 0.42, 0.24))
    add_sphere(m, (-2.6, -2.4, 8.8), (1.8, 1.4, 0.8), (0.62, 0.42, 0.24), rot=(0, 40, 0))


def sculpt_butter_tea(m):
    # 놋쇠 테를 두른 나무 찻잔의 연한 차와 버터 + 목이 긴 구리 주전자
    add_cyl(m, (0.0, 0.0, 0.0), 12.6, 0.8, (0.30, 0.22, 0.44), radial_steps=20)
    copper, brass = (0.72, 0.38, 0.18), (0.88, 0.70, 0.28)
    pot = ue.DynamicMesh()
    add_lathe(pot, [(3.6, 0.0), (5.6, 3.6), (5.0, 8.0), (2.4, 11.6), (2.2, 15.0), (3.0, 16.0)], copper, radial_steps=16)
    add_ring(pot, (0.0, 0.0, 8.0), 5.0, 0.5, brass, segments=16)
    add_ring(pot, (0.0, 0.0, 12.0), 2.5, 0.45, brass, segments=12)
    add_cone(pot, (0.0, 0.0, 16.0), 2.6, 0.5, 2.4, brass, radial_steps=12)
    add_segment(pot, (0.0, 4.6, 5.0), (0.0, 9.4, 12.4), 1.2, 0.7, copper)
    for p0, p1 in (((0.0, -4.4, 8.0), (0.0, -8.0, 10.0)), ((0.0, -8.0, 10.0), (0.0, -6.4, 13.8)), ((0.0, -6.4, 13.8), (0.0, -2.4, 13.8))):
        add_segment(pot, p0, p1, 0.6, 0.6, brass)
    t = ue.Transform()
    t.translation = ue.Vector(-5.0, 0.0, 0.8)
    ue.GeometryScript_MeshEdits.append_mesh(m, pot, t)
    cup = ue.DynamicMesh()
    add_hollow_bowl(cup, 2.8, 5.2, 5.2, 0.8, (0.40, 0.22, 0.12), (0.88, 0.72, 0.52), radial_steps=16)
    add_ring(cup, (0.0, 0.0, 4.9), 4.9, 0.45, brass, segments=16)
    add_cyl(cup, (0.0, 0.0, 3.8), 4.4, 0.6, (0.90, 0.75, 0.56), radial_steps=16)
    add_box(cup, (0.2, 0.3, 4.9), (2.4, 2.2, 1.0), (0.99, 0.90, 0.46), rot=(0, 25, 0))
    t2 = ue.Transform()
    t2.translation = ue.Vector(6.0, 0.6, 0.8)
    ue.GeometryScript_MeshEdits.append_mesh(m, cup, t2)


FOOD_SCULPTORS = [
    ("Milk", sculpt_milk),
    ("Yogurt", sculpt_yogurt),
    ("IceCream", sculpt_ice_cream),
    ("Bibimbap", sculpt_bibimbap),
    ("Tteokbokki", sculpt_tteokbokki),
    ("KimchiStew", sculpt_kimchi_stew),
    ("Jjajangmyeon", sculpt_jjajangmyeon),
    ("Sushi", sculpt_sushi),
    ("Ramen", sculpt_ramen),
    ("Onigiri", sculpt_onigiri),
    ("JapaneseCurry", sculpt_japanese_curry),
    ("HotDog", sculpt_hot_dog),
    ("FriedChicken", sculpt_fried_chicken),
    ("Pancakes", sculpt_pancakes),
    ("CaliforniaRoll", sculpt_california_roll),
    ("FishAndChips", sculpt_fish_and_chips),
    ("BlackTea", sculpt_black_tea),
    ("Scone", sculpt_scone),
    ("Curry", sculpt_curry),
    ("Naan", sculpt_naan),
    ("Lassi", sculpt_lassi),
    ("Malatang", sculpt_malatang),
    ("DimSum", sculpt_dim_sum),
    ("Guobaorou", sculpt_guobaorou),
    ("Pasta", sculpt_pasta),
    ("Risotto", sculpt_risotto),
    ("Pizza", sculpt_pizza),
    ("Rosti", sculpt_rosti),
    ("Chocolate", sculpt_chocolate),
    ("Fondue", sculpt_fondue),
    ("Croissant", sculpt_croissant),
    ("Baguette", sculpt_baguette),
    ("Macaron", sculpt_macaron),
    ("Paella", sculpt_paella),
    ("Churros", sculpt_churros),
    ("Gazpacho", sculpt_gazpacho),
    ("Feijoada", sculpt_feijoada),
    ("AcaiBowl", sculpt_acai_bowl),
    ("PaoDeQueijo", sculpt_pao_de_queijo),
    ("Momo", sculpt_momo),
    ("Tsampa", sculpt_tsampa),
    ("ButterTea", sculpt_butter_tea),
]


def ensure_vertex_color_material():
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


def apply_simple_box_collision(dyn_mesh, static_mesh):
    col_opts = ue.GeometryScriptCollisionFromMeshOptions()
    col_opts.emit_transaction = False
    col_opts.method = ue.GeometryScriptCollisionGenerationMethod.ALIGNED_BOXES
    ue.GeometryScript_Collision.set_static_mesh_collision_from_mesh(dyn_mesh, static_mesh, col_opts)


def bake_static_mesh(asset_path, sculpt_fn, vertex_mat, uniform_scale=1.0):
    log(f"3D 메시: {asset_path}")
    if not APPLY:
        return None
    if not REBUILD_MESHES and ue.EditorAssetLibrary.does_asset_exist(asset_path):
        existing = ue.load_asset(asset_path)
        if existing is not None:
            return existing
    if ue.EditorAssetLibrary.does_asset_exist(asset_path):
        ue.EditorAssetLibrary.delete_asset(asset_path)

    raw_dyn = ue.DynamicMesh()
    sculpt_fn(raw_dyn)

    dyn = ue.DynamicMesh()
    t = ue.Transform()
    t.scale3d = ue.Vector(uniform_scale, uniform_scale, uniform_scale)
    ue.GeometryScript_MeshEdits.append_mesh(dyn, raw_dyn, t)
    ue.GeometryScript_Normals.set_per_face_normals(dyn)

    opts = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
    opts.enable_collision = True
    sm, outcome = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dyn, asset_path, opts)
    if outcome != ue.GeometryScriptOutcomePins.SUCCESS or sm is None:
        raise RuntimeError(f"메시 생성 실패: {asset_path}")

    sm.set_material(0, vertex_mat)
    apply_simple_box_collision(dyn, sm)
    if not ue.EditorAssetLibrary.save_loaded_asset(sm, only_if_is_dirty=False):
        raise RuntimeError(f"메시 저장 실패: {asset_path}")
    return sm


def configure_table_blueprint(plate_mesh):
    log(f"식탁 Blueprint 기본값 및 2x2 자리 배치: {TABLE_BP}")
    if not APPLY:
        return

    bp = ue.load_asset(TABLE_BP)
    if bp is None:
        raise RuntimeError(f"BP_Table을 찾지 못했습니다: {TABLE_BP}")

    cdo = ue.get_default_object(bp.generated_class())
    cdo.set_editor_property("default_plate_mesh", plate_mesh)

    subsystem = ue.get_engine_subsystem(ue.SubobjectDataSubsystem)
    lib = ue.SubobjectDataBlueprintFunctionLibrary
    handles = {
        str(lib.get_variable_name(lib.get_data(h))): h
        for h in subsystem.k2_gather_subobject_data_for_blueprint(bp)
    }

    for slot_name, loc in TABLE_SLOT_LOCATIONS:
        handle = handles.get(slot_name)
        if handle is None:
            raise RuntimeError(f"{TABLE_BP}에서 {slot_name} 컴포넌트를 찾지 못했습니다.")
        comp = lib.get_associated_object(lib.get_data(handle))
        comp.set_editor_property("static_mesh", plate_mesh)
        comp.set_editor_property("relative_location", ue.Vector(*loc))
        comp.set_editor_property("relative_rotation", ue.Rotator(roll=0.0, pitch=0.0, yaw=-135.0))
        comp.set_editor_property("relative_scale3d", ue.Vector(1.0, 1.0, 1.0))

    for idx in range(1, 5):
        label_handle = handles.get(f"FoodLabel{idx}")
        if label_handle is not None:
            label_comp = lib.get_associated_object(lib.get_data(label_handle))
            above = idx <= 2
            left_col = idx in (1, 3)
            label_comp.set_editor_property("relative_location", ue.Vector(0.0, 0.0, 22.0 if above else -2.5))
            label_comp.set_editor_property("pivot", ue.Vector2D(0.68 if left_col else 0.32, 1.0 if above else 0.0))

    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    if not ue.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False):
        raise RuntimeError(f"BP_Table 저장 실패: {TABLE_BP}")


def cleanup_obsolete_2d_assets():
    if not APPLY:
        return
    targets = list(OBSOLETE_2D_ASSETS) + [f"{MAT_DIR}/T_ELB_Food_{name}" for name, _ in FOOD_SCULPTORS]
    removed = 0
    for path in targets:
        if ue.EditorAssetLibrary.does_asset_exist(path):
            if ue.EditorAssetLibrary.delete_asset(path):
                removed += 1
    if removed > 0:
        log(f"이전 2D 카드·텍스처 에셋 {removed}개 정리 완료")


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    vertex_mat = ensure_vertex_color_material()
    plate_mesh = bake_static_mesh(PLATE_MESH_PATH, lambda m: add_plate_base(m, 14.5), vertex_mat, uniform_scale=1.15)
    for row_name, sculpt_fn in FOOD_SCULPTORS:
        bake_static_mesh(f"{MESH_DIR}/SM_ELB_Food_{row_name}", sculpt_fn, vertex_mat, uniform_scale=1.22)
    if not NEW_ONLY:
        configure_table_blueprint(plate_mesh)
        cleanup_obsolete_2d_assets()
    log("완료")


main()
