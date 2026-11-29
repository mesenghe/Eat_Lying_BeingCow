# 10-14 계열 13개의 국기·기호 그림(192x128 PNG)을 그려 Data/UI/Flag_<계열>.png로 저장하고 Content/UI/T_ELB_Flag_<계열>로 가져온다.
# 유제품은 우유병, 히말라야는 산 그림을 쓴다. 이미 있는 그림과 에셋은 건너뛴다(--rebuild면 다시 만든다).
# 기본 실행은 변경 없이 작업 대상만 출력하는 미리보기다. 정식 빌드 후 에디터를 닫고 적용한다:
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi

import math
import os
import struct
import sys
import zlib

import unreal as ue

APPLY = "--apply" in sys.argv[1:] or "--apply" in " ".join(sys.argv)
REBUILD = "--rebuild" in sys.argv[1:] or "--rebuild" in " ".join(sys.argv)

WIDTH, HEIGHT, SAMPLES = 192, 128, 3
RAW_UI_DIR = os.path.join(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()), "Data", "UI")
UI_ASSET_DIR = "/Game/UI"

WHITE = (255, 255, 255)
BLACK = (20, 20, 22)


def log(msg):
    ue.log(f"[10-14] {msg}")


def star(x, y, cx, cy, r, rot=0.0):
    """오각별 안쪽이면 True. rot은 라디안."""
    dx, dy = x - cx, y - cy
    d = math.hypot(dx, dy)
    if d > r:
        return False
    a = (math.atan2(dx, -dy) - rot) % (math.tau / 5)
    a = abs(a - math.pi / 5)
    inner = r * 0.382
    # 꼭짓점(각도 pi/5)과 안쪽 점(각도 0) 사이의 변보다 안쪽인지 본다.
    px, py = d * math.cos(a), d * math.sin(a)
    x0, y0 = inner, 0.0
    x1, y1 = r * math.cos(math.pi / 5), r * math.sin(math.pi / 5)
    return (x1 - x0) * (py - y0) - (y1 - y0) * (px - x0) >= 0.0


def near_line(x, y, x0, y0, x1, y1, half):
    vx, vy = x1 - x0, y1 - y0
    u = max(0.0, min(1.0, ((x - x0) * vx + (y - y0) * vy) / (vx * vx + vy * vy)))
    return math.hypot(x - x0 - u * vx, y - y0 - u * vy) <= half


def korea(x, y):
    red, blue = (205, 46, 58), (0, 71, 160)
    cx, cy, r = 96.0, 64.0, 32.0
    ang = math.atan2(2.0, 3.0)
    ca, sa = math.cos(ang), math.sin(ang)
    dx, dy = x - cx, y - cy
    if math.hypot(dx, dy) <= r:
        u, v = dx * ca + dy * sa, -dx * sa + dy * ca
        if math.hypot(u + r / 2, v) <= r / 2:
            return red
        if math.hypot(u - r / 2, v) <= r / 2:
            return blue
        return red if v < 0 else blue
    # 네 모서리 괘(건·감·이·곤): 대각선 방향으로 놓인 막대 3개, 가운데가 끊긴 막대는 0으로 적는다.
    for sx, sy, bars in ((-1, -1, (1, 1, 1)), (1, -1, (0, 1, 0)), (-1, 1, (1, 0, 1)), (1, 1, (0, 0, 0))):
        ux, uy = sx * ca, sy * sa
        along = dx * ux + dy * uy
        across = -dx * uy + dy * ux
        if abs(across) <= 16.0:
            for k in range(3):
                start = 47.0 + k * 8.0
                if start <= along <= start + 5.4 and (bars[k] or abs(across) >= 1.8):
                    return BLACK
    return WHITE


def japan(x, y):
    return (188, 0, 45) if math.hypot(x - 96, y - 64) <= 38 else WHITE


def usa(x, y):
    if x < 84 and y < 69:
        for row in range(9):
            count = 6 if row % 2 == 0 else 5
            for col in range(count):
                cx = 8.0 + col * 13.6 + (0.0 if row % 2 == 0 else 6.8)
                if star(x, y, cx, 7.0 + row * 6.9, 4.0):
                    return WHITE
        return (60, 59, 110)
    return (178, 34, 52) if int(y / (128 / 13)) % 2 == 0 else WHITE


def uk(x, y):
    blue, red = (1, 33, 105), (200, 16, 46)
    if abs(x - 96) <= 13 or abs(y - 64) <= 13:
        return red
    if abs(x - 96) <= 21 or abs(y - 64) <= 21:
        return WHITE
    for x0, y0, x1, y1 in ((0, 0, 192, 128), (192, 0, 0, 128)):
        vx, vy = x1 - x0, y1 - y0
        dist = ((x - x0) * vy - (y - y0) * vx) / math.hypot(vx, vy)
        side = dist if (x < 96) else -dist
        if x1 > x0:
            hit = 0.0 <= side <= 8.5
        else:
            hit = 0.0 <= side <= 8.5
        if hit:
            return red
    for x0, y0, x1, y1 in ((0, 0, 192, 128), (192, 0, 0, 128)):
        if near_line(x, y, x0, y0, x1, y1, 13.0):
            return WHITE
    return blue


def india(x, y):
    navy = (6, 3, 141)
    if 43 <= y <= 85:
        d = math.hypot(x - 96, y - 64)
        if 15.5 <= d <= 18.5 or d <= 3.2:
            return navy
        if d < 15.5:
            a = (math.atan2(y - 64, x - 96) % (math.tau / 24))
            if min(a, math.tau / 24 - a) * d <= 0.75:
                return navy
        return WHITE
    return (255, 153, 51) if y < 43 else (19, 136, 8)


def china(x, y):
    yellow = (255, 222, 0)
    if star(x, y, 32, 32, 19.2):
        return yellow
    for cx, cy in ((64, 12.8), (76.8, 25.6), (76.8, 44.8), (64, 57.6)):
        if star(x, y, cx, cy, 6.4, math.atan2(32 - cx, cy - 32)):
            return yellow
    return (222, 41, 16)


def tricolor_v(a, b, c):
    return lambda x, y: a if x < 64 else (b if x < 128 else c)


def switzerland(x, y):
    # 원래 정사각형 국기라 가운데 정사각형으로 그리고 양옆은 비워 둔다.
    if not 32 <= x < 160:
        return None
    u, v = abs(x - 96), abs(y - 64)
    return WHITE if (u <= 12 and v <= 40) or (v <= 12 and u <= 40) else (218, 41, 28)


def spain(x, y):
    return (241, 191, 0) if 32 <= y < 96 else (170, 21, 27)


def brazil(x, y):
    dx, dy = x - 96, y - 64
    if math.hypot(dx, dy) <= 32:
        # 흰 띠는 왼쪽 아래를 중심으로 한 호다.
        band = math.hypot(x - 78, y - 128)
        return WHITE if 64 <= band <= 71 else (0, 39, 118)
    if abs(dx) / 80.0 + abs(dy) / 49.0 <= 1.0:
        return (254, 221, 0)
    return (0, 151, 57)


def dairy(x, y):
    """하늘색 바탕의 우유병."""
    bg = (150, 205, 235)
    dx = abs(x - 96)
    if 14 <= y < 24 and dx <= 16:
        return (44, 110, 180)
    if 24 <= y < 42:
        half = 13
    elif 42 <= y < 60:
        half = 13 + (y - 42) * 0.85
    elif 60 <= y < 116:
        half = 28.5
    else:
        return bg
    if dx > half:
        return bg
    if dx > half - 3 or y > 112:
        return (235, 244, 250)
    return (255, 252, 244) if y > 50 else (218, 234, 244)


def himalaya(x, y):
    """해 질 녘 하늘 아래 눈 덮인 산."""
    sky = (108 + int(y * 0.5), 160 + int(y * 0.35), 214)
    for px, py, slope, rock in ((118, 22, 0.95, (92, 104, 132)), (58, 44, 1.0, (112, 124, 152))):
        edge = py + abs(x - px) * slope
        if y >= edge:
            jag = 10 * abs(((x * 0.11) % 2) - 1)
            return WHITE if y < py + 26 + jag and y < edge + 34 else rock
    return (96, 138, 92) if y > 112 else sky


FLAGS = [
    ("Dairy", dairy), ("Korea", korea), ("Japan", japan), ("USA", usa), ("UK", uk), ("India", india), ("China", china),
    ("Italy", tricolor_v((0, 140, 69), (244, 245, 240), (205, 33, 42))), ("Switzerland", switzerland),
    ("France", tricolor_v((0, 38, 84), WHITE, (206, 17, 38))), ("Spain", spain), ("Brazil", brazil), ("Himalaya", himalaya),
]


def draw(fn, path):
    rows = bytearray()
    for py in range(HEIGHT):
        rows.append(0)
        for px in range(WIDTH):
            r = g = b = a = 0.0
            for sy in range(SAMPLES):
                for sx in range(SAMPLES):
                    col = fn(px + (sx + 0.5) / SAMPLES, py + (sy + 0.5) / SAMPLES)
                    if col is not None:
                        r, g, b, a = r + col[0], g + col[1], b + col[2], a + 1
            if a:
                rows += bytes((int(r / a), int(g / a), int(b / a), int(255 * a / SAMPLES ** 2)))
            else:
                rows += b"\0\0\0\0"

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


def import_texture(png_path, asset_name):
    task = ue.AssetImportTask()
    task.set_editor_property("filename", png_path)
    task.set_editor_property("destination_path", UI_ASSET_DIR)
    task.set_editor_property("destination_name", asset_name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = ue.load_asset(f"{UI_ASSET_DIR}/{asset_name}")
    if tex is None:
        raise RuntimeError(f"텍스처 임포트 실패: {asset_name}")
    tex.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("srgb", True)
    if not ue.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False):
        raise RuntimeError(f"텍스처 저장 실패: {asset_name}")


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    for key, fn in FLAGS:
        png_path = os.path.join(RAW_UI_DIR, f"Flag_{key}.png")
        asset_name = f"T_ELB_Flag_{key}"
        done = os.path.isfile(png_path) and ue.EditorAssetLibrary.does_asset_exist(f"{UI_ASSET_DIR}/{asset_name}")
        log(f"{asset_name} ({'있음' if done and not REBUILD else '생성'})")
        if not APPLY or (done and not REBUILD):
            continue
        draw(fn, png_path)
        import_texture(png_path, asset_name)
    log("완료")


main()
