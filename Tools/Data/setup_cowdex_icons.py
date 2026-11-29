# 10-1 도감 12개 항목(1차 소 8종 + 잡종소·황금소·반인반소·사람)의 투명 배경 초상 텍스처(256x256 RGBA PNG)를 생성해
# Content/UI/T_ELB_Dex_<Key>로 임포트한다. 미발견 상태에서는 알파 채널 윤곽만 어둡게 칠해 품종별 실루엣으로 표시된다.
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
REBUILD = "--rebuild" in sys.argv[1:] or "--rebuild" in " ".join(sys.argv)

# --new-only를 함께 주면 아직 없는 아이콘만 만들고 기존 아이콘은 다시 저장하지 않는다.
NEW_ONLY = "--new-only" in sys.argv[1:] or "--new-only" in " ".join(sys.argv)

SIZE = 256
PROJECT_DIR = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
RAW_UI_DIR = os.path.join(PROJECT_DIR, "Data", "UI")
UI_ASSET_DIR = "/Game/UI"


def log(msg):
    ue.log(f"[10-1] {msg}")


class Canvas:
    def __init__(self, w=SIZE, h=SIZE):
        self.w = w
        self.h = h
        self.buf = bytearray(w * h * 4)

    def blend_px(self, x, y, r, g, b, a):
        if x < 0 or x >= self.w or y < 0 or y >= self.h or a <= 0.0:
            return
        idx = (y * self.w + x) * 4
        sa = max(0.0, min(1.0, a))
        da = self.buf[idx + 3] / 255.0
        out_a = sa + da * (1.0 - sa)
        if out_a <= 1e-5:
            return
        dr = self.buf[idx] / 255.0
        dg = self.buf[idx + 1] / 255.0
        db = self.buf[idx + 2] / 255.0
        or_c = (r * sa + dr * da * (1.0 - sa)) / out_a
        og_c = (g * sa + dg * da * (1.0 - sa)) / out_a
        ob_c = (b * sa + db * da * (1.0 - sa)) / out_a
        self.buf[idx] = int(max(0.0, min(1.0, or_c)) * 255.0 + 0.5)
        self.buf[idx + 1] = int(max(0.0, min(1.0, og_c)) * 255.0 + 0.5)
        self.buf[idx + 2] = int(max(0.0, min(1.0, ob_c)) * 255.0 + 0.5)
        self.buf[idx + 3] = int(max(0.0, min(1.0, out_a)) * 255.0 + 0.5)

    def ellipse(self, cx, cy, rx, ry, col, angle_deg=0.0):
        r, g, b = col[0], col[1], col[2]
        base_a = col[3] if len(col) > 3 else 1.0
        ang = math.radians(angle_deg)
        ca, sa = math.cos(ang), math.sin(ang)
        bound = int(max(rx, ry) + 3)
        x0, x1 = max(0, int(cx - bound)), min(self.w - 1, int(cx + bound))
        y0, y1 = max(0, int(cy - bound)), min(self.h - 1, int(cy + bound))
        for y in range(y0, y1 + 1):
            dy = y + 0.5 - cy
            for x in range(x0, x1 + 1):
                dx = x + 0.5 - cx
                ux = (dx * ca + dy * sa) / max(0.5, rx)
                uy = (-dx * sa + dy * ca) / max(0.5, ry)
                dist = math.sqrt(ux * ux + uy * uy)
                edge = (1.0 - dist) * min(rx, ry)
                if edge > -1.0:
                    aa = max(0.0, min(1.0, edge + 0.5))
                    self.blend_px(x, y, r, g, b, base_a * aa)

    def capsule(self, x0, y0, x1, y1, r0, r1, col):
        steps = max(8, int(math.hypot(x1 - x0, y1 - y0) / 2.2))
        for i in range(steps + 1):
            u = i / float(steps)
            rad = r0 + (r1 - r0) * u
            self.ellipse(x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, rad, rad, col)

    def round_rect(self, cx, cy, hw, hh, rad, col):
        r, g, b = col[0], col[1], col[2]
        base_a = col[3] if len(col) > 3 else 1.0
        x0, x1 = max(0, int(cx - hw - 2)), min(self.w - 1, int(cx + hw + 2))
        y0, y1 = max(0, int(cy - hh - 2)), min(self.h - 1, int(cy + hh + 2))
        ix = max(0.0, hw - rad)
        iy = max(0.0, hh - rad)
        for y in range(y0, y1 + 1):
            dy = abs(y + 0.5 - cy) - iy
            for x in range(x0, x1 + 1):
                dx = abs(x + 0.5 - cx) - ix
                ox, oy = max(0.0, dx), max(0.0, dy)
                sdf = math.hypot(ox, oy) + min(0.0, max(dx, dy)) - rad
                if sdf < 1.0:
                    aa = max(0.0, min(1.0, 0.5 - sdf))
                    self.blend_px(x, y, r, g, b, base_a * aa)

    def clip_split_tint(self, left_col, right_col):
        # 좌우 반반 색상(잡종소용): 기존 알파는 유지하면서 중심 X=128 기준으로 왼쪽·오른쪽 털 색을 입힌다.
        for y in range(self.h):
            for x in range(self.w):
                idx = (y * self.w + x) * 4
                if self.buf[idx + 3] == 0:
                    continue
                lum = (self.buf[idx] * 0.3 + self.buf[idx + 1] * 0.59 + self.buf[idx + 2] * 0.11) / 255.0
                tgt = left_col if x < self.w // 2 else right_col
                for ch in range(3):
                    mixed = min(1.0, tgt[ch] * (0.55 + 0.65 * lum))
                    self.buf[idx + ch] = int(mixed * 255.0 + 0.5)

    def write_png(self, filepath):
        os.makedirs(os.path.dirname(filepath), exist_ok=True)
        raw_rows = bytearray()
        stride = self.w * 4
        for y in range(self.h):
            raw_rows.append(0)
            raw_rows.extend(self.buf[y * stride:(y + 1) * stride])

        def chunk(tag, data):
            return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

        ihdr = struct.pack(">IIBBBBB", self.w, self.h, 8, 6, 0, 0, 0)
        idat = zlib.compress(bytes(raw_rows), 9)
        png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")
        with open(filepath, "wb") as f:
            f.write(png)


def draw_cow_base(
    c,
    coat,
    coat_dark,
    horn_style="standard",
    ear_style="standard",
    hump=None,
    udder=False,
    spots=None,
    forelock=False,
    shaggy=False,
    tall=False,
    halo=False,
    muscle=False,
    skirt=False,
):
    muzzle = (0.97, 0.75, 0.77)
    nostril = (0.38, 0.16, 0.18)
    eye = (0.10, 0.08, 0.07)
    hoof = (0.20, 0.16, 0.14)
    horn_col = (0.93, 0.89, 0.76) if horn_style != "dark_crescent" else (0.24, 0.23, 0.25)

    if halo:
        # 황금소 전용 별빛 왕관·광채(실루엣에서도 고유하게 구분됨)
        star_col = (1.0, 0.90, 0.32)
        for ang_deg in range(0, 360, 45):
            a = math.radians(ang_deg)
            c.capsule(76, 62, 76 + 34 * math.cos(a), 62 + 34 * math.sin(a), 4.5, 1.5, star_col)
        c.capsule(128, 22, 128, 46, 5.0, 2.0, star_col)
        c.capsule(116, 34, 140, 34, 4.5, 2.0, star_col)

    leg_top = 152 if not tall else 142
    leg_bot = 224
    # 다리 4개(측면 3/4 시점)
    for lx, col_l in ((98, coat_dark), (176, coat_dark), (82, coat), (160, coat)):
        c.capsule(lx, leg_top, lx, leg_bot, 11.0, 9.0, col_l)
        c.round_rect(lx, leg_bot + 4, 10.5, 6.5, 3.0, hoof)

    if udder:
        c.ellipse(144, 182, 20, 14, (0.96, 0.72, 0.76))
        for tx in (136, 145, 154):
            c.capsule(tx, 191, tx, 200, 3.2, 2.5, (0.92, 0.62, 0.68))

    # 꼬리
    c.capsule(202, 126, 228, 166, 5.5, 3.8, coat_dark)
    c.ellipse(231, 173, 8.0, 11.0, hoof, angle_deg=-20)

    # 몸통 + 등 혹
    body_cy = 140 if not tall else 130
    body_ry = 44 if not tall else 40
    if hump == "shoulder":
        c.ellipse(112, body_cy - 36, 36, 28, coat_dark, angle_deg=-12)
    elif hump == "back":
        c.ellipse(134, body_cy - 38, 26, 25, coat, angle_deg=8)

    c.round_rect(138, body_cy, 68, body_ry, 34, coat)
    if shaggy:
        for sx in (96, 118, 140, 162, 182):
            c.ellipse(sx, body_cy + body_ry - 2, 16, 14, coat_dark)

    if muscle:
        for mx, my in ((102, 128), (186, 126)):
            c.ellipse(mx, my, 34, 40, coat)
        c.ellipse(186, 168, 22, 26, coat)
        c.ellipse(96, 172, 20, 24, coat)
    if skirt:
        for sx in range(78, 208, 14):
            c.capsule(sx, 140, sx - 2, 222, 13.0, 8.0, coat_dark)
        c.capsule(206, 128, 232, 214, 9.0, 13.0, coat_dark)

    if spots == "holstein":
        patch = (0.13, 0.13, 0.15)
        c.ellipse(122, body_cy - 12, 24, 20, patch, angle_deg=20)
        c.ellipse(168, body_cy + 6, 22, 18, patch, angle_deg=-15)
        c.ellipse(146, body_cy - 24, 15, 12, patch)

    # 목과 머리(왼쪽 앞을 바라보는 귀여운 3/4 시점)
    hx, hy = 72, 98 if not tall else 88
    c.capsule(102, body_cy - 10, hx + 8, hy + 8, 26, 22, coat)
    if shaggy:
        c.ellipse(92, hy + 28, 28, 26, coat_dark)

    # 뿔 스타일(실루엣 차별화 핵심)
    if horn_style == "standard":
        c.capsule(hx - 14, hy - 22, hx - 26, hy - 48, 6.5, 2.8, horn_col)
        c.capsule(hx + 16, hy - 22, hx + 28, hy - 48, 6.5, 2.8, horn_col)
    elif horn_style == "short":
        c.capsule(hx - 14, hy - 20, hx - 21, hy - 36, 5.5, 2.8, horn_col)
        c.capsule(hx + 16, hy - 20, hx + 23, hy - 36, 5.5, 2.8, horn_col)
    elif horn_style == "wide":
        c.capsule(hx - 14, hy - 18, hx - 56, hy - 32, 7.0, 2.6, horn_col)
        c.capsule(hx + 16, hy - 18, hx + 58, hy - 32, 7.0, 2.6, horn_col)
    elif horn_style == "dark_crescent":
        c.capsule(hx - 12, hy - 18, hx - 54, hy - 6, 8.0, 5.0, horn_col)
        c.capsule(hx - 54, hy - 6, hx - 44, hy - 40, 5.0, 2.5, horn_col)
        c.capsule(hx + 14, hy - 18, hx + 58, hy - 6, 8.0, 5.0, horn_col)
        c.capsule(hx + 58, hy - 6, hx + 48, hy - 40, 5.0, 2.5, horn_col)
    elif horn_style == "sharp":
        for s in (-1, 1):
            c.capsule(hx + s * 14, hy - 18, hx + s * 42, hy - 26, 7.0, 5.0, horn_col)
            c.capsule(hx + s * 42, hy - 26, hx + s * 40, hy - 64, 5.0, 1.4, horn_col)
    elif horn_style == "yak":
        for s in (-1, 1):
            c.capsule(hx + s * 14, hy - 18, hx + s * 44, hy - 18, 7.5, 6.0, (0.50, 0.48, 0.46))
            c.capsule(hx + s * 44, hy - 18, hx + s * 54, hy - 46, 6.0, 4.0, (0.50, 0.48, 0.46))
            c.capsule(hx + s * 54, hy - 46, hx + s * 40, hy - 72, 4.0, 1.4, (0.30, 0.28, 0.27))
    elif horn_style == "curved_back":
        c.capsule(hx - 10, hy - 22, hx - 4, hy - 52, 6.5, 2.8, horn_col)
        c.capsule(hx + 14, hy - 22, hx + 28, hy - 50, 6.5, 2.8, horn_col)

    # 귀 스타일
    if ear_style == "long":
        c.ellipse(hx - 42, hy + 8, 30, 9, coat_dark, angle_deg=-34)
        c.ellipse(hx + 44, hy + 8, 30, 9, coat_dark, angle_deg=34)
    elif ear_style == "droopy":
        c.ellipse(hx - 28, hy + 12, 10, 26, coat_dark, angle_deg=18)
        c.ellipse(hx + 30, hy + 12, 10, 26, coat_dark, angle_deg=-18)
    else:
        c.ellipse(hx - 30, hy - 8, 14, 8, coat_dark, angle_deg=-18)
        c.ellipse(hx + 32, hy - 8, 14, 8, coat_dark, angle_deg=18)

    # 얼굴 본체 + 주둥이 + 눈
    c.ellipse(hx, hy, 31, 29, coat)
    if forelock:
        for fx in (-14, -4, 6, 15):
            c.ellipse(hx + fx, hy - 14, 11, 16, coat_dark, angle_deg=fx * 1.2)
    c.ellipse(hx - 2, hy + 15, 24, 15, muzzle)
    c.ellipse(hx - 10, hy + 15, 3.6, 4.5, nostril)
    c.ellipse(hx + 6, hy + 15, 3.6, 4.5, nostril)
    if not forelock:
        c.ellipse(hx - 12, hy - 4, 4.2, 4.6, eye)
        c.ellipse(hx + 10, hy - 4, 4.2, 4.6, eye)


def draw_bell(c):
    """브라운 스위스의 목줄과 소방울(몸을 그린 뒤 덧그린다)."""
    c.capsule(84, 138, 124, 122, 6.0, 6.0, (0.64, 0.12, 0.10))
    c.capsule(102, 144, 102, 170, 9.0, 17.0, (0.92, 0.70, 0.22))
    c.round_rect(102, 176, 20, 5, 4, (0.76, 0.52, 0.12))
    c.ellipse(102, 184, 5, 6, (0.34, 0.22, 0.12))


def draw_human(c, half_cow=False):
    skin = (0.97, 0.84, 0.72)
    shirt = (0.28, 0.58, 0.84)
    pants = (0.30, 0.32, 0.38)
    eye = (0.12, 0.10, 0.09)

    if half_cow:
        # 머리 위 소 뿔과 양옆 소 귀 + 꼬리
        c.capsule(168, 182, 206, 164, 6.0, 4.0, (0.58, 0.56, 0.54))
        c.ellipse(210, 162, 8.0, 6.0, (0.26, 0.24, 0.24))
        c.capsule(104, 62, 92, 30, 7.0, 2.8, (0.93, 0.89, 0.76))
        c.capsule(152, 62, 164, 30, 7.0, 2.8, (0.93, 0.89, 0.76))
        c.ellipse(78, 84, 18, 9, (0.62, 0.60, 0.58), angle_deg=-16)
        c.ellipse(178, 84, 18, 9, (0.62, 0.60, 0.58), angle_deg=16)
        c.ellipse(80, 85, 11, 5, (0.94, 0.68, 0.72), angle_deg=-16)
        c.ellipse(176, 85, 11, 5, (0.94, 0.68, 0.72), angle_deg=16)

    # 다리·몸통·팔·머리
    c.round_rect(114, 208, 12, 24, 6, pants)
    c.round_rect(142, 208, 12, 24, 6, pants)
    c.capsule(90, 138, 76, 178, 10, 9, shirt)
    c.capsule(166, 138, 180, 178, 10, 9, shirt)
    c.ellipse(75, 182, 9, 9, skin)
    c.ellipse(181, 182, 9, 9, skin)
    c.round_rect(128, 158, 30, 34, 12, shirt)
    c.ellipse(128, 86, 38, 38, skin)
    c.ellipse(114, 82, 4.2, 4.8, eye)
    c.ellipse(142, 82, 4.2, 4.8, eye)

    if half_cow:
        c.ellipse(128, 99, 18, 12, (0.96, 0.68, 0.73))
        c.ellipse(122, 99, 3.2, 4.0, (0.42, 0.18, 0.22))
        c.ellipse(134, 99, 3.2, 4.0, (0.42, 0.18, 0.22))
    else:
        c.capsule(120, 101, 136, 101, 2.5, 2.5, (0.78, 0.42, 0.38))


DEX_PAINTERS = [
    ("Cow_Dairy", lambda c: draw_cow_base(c, (0.97, 0.97, 0.96), (0.86, 0.86, 0.88), horn_style="short", udder=True, spots="holstein")),
    ("Cow_Korea", lambda c: draw_cow_base(c, (0.84, 0.56, 0.26), (0.68, 0.42, 0.18), horn_style="standard")),
    ("Cow_Japan", lambda c: draw_cow_base(c, (0.22, 0.19, 0.18), (0.14, 0.12, 0.12), horn_style="short")),
    ("Cow_USA", lambda c: draw_cow_base(c, (0.38, 0.23, 0.13), (0.24, 0.14, 0.08), horn_style="standard", hump="shoulder", shaggy=True)),
    ("Cow_UK", lambda c: draw_cow_base(c, (0.76, 0.38, 0.16), (0.60, 0.28, 0.10), horn_style="wide", forelock=True, shaggy=True)),
    ("Cow_India", lambda c: draw_cow_base(c, (0.82, 0.74, 0.66), (0.66, 0.46, 0.36), horn_style="curved_back", ear_style="droopy", hump="back")),
    ("Cow_China", lambda c: draw_cow_base(c, (0.34, 0.36, 0.40), (0.24, 0.26, 0.30), horn_style="dark_crescent")),
    ("Cow_Italy", lambda c: draw_cow_base(c, (0.96, 0.95, 0.92), (0.84, 0.82, 0.78), horn_style="short", tall=True)),
    ("Cow_Switzerland", lambda c: (draw_cow_base(c, (0.60, 0.50, 0.42), (0.44, 0.36, 0.30), horn_style="short"), draw_bell(c))),
    ("Cow_France", lambda c: draw_cow_base(c, (0.96, 0.89, 0.76), (0.86, 0.76, 0.60), horn_style="none", muscle=True)),
    ("Cow_Spain", lambda c: draw_cow_base(c, (0.16, 0.14, 0.15), (0.09, 0.08, 0.09), horn_style="sharp", hump="shoulder")),
    ("Cow_Brazil", lambda c: draw_cow_base(c, (0.93, 0.94, 0.95), (0.76, 0.78, 0.81), horn_style="short", ear_style="long", hump="back")),
    ("Cow_Himalaya", lambda c: draw_cow_base(c, (0.34, 0.25, 0.20), (0.24, 0.17, 0.14), horn_style="yak", forelock=True, skirt=True)),
    ("Hybrid", lambda c: (draw_cow_base(c, (0.88, 0.88, 0.88), (0.72, 0.72, 0.72), horn_style="wide", hump="back"), c.clip_split_tint((0.85, 0.56, 0.26), (0.32, 0.52, 0.78)))),
    ("Golden", lambda c: draw_cow_base(c, (1.0, 0.82, 0.22), (0.88, 0.64, 0.10), horn_style="standard", halo=True)),
    ("HalfCow", lambda c: draw_human(c, half_cow=True)),
    ("Human", lambda c: draw_human(c, half_cow=False)),
]


def ensure_dex_icon(key, paint_fn):
    png_path = os.path.join(RAW_UI_DIR, f"Dex_{key}.png")
    asset_name = f"T_ELB_Dex_{key}"
    asset_path = f"{UI_ASSET_DIR}/{asset_name}"
    png_exists = os.path.isfile(png_path)
    asset_exists = ue.EditorAssetLibrary.does_asset_exist(asset_path)
    log(f"도감 아이콘: {key} -> {asset_path} (PNG {'있음' if png_exists else '생성'}, 에셋 {'있음' if asset_exists else '임포트'})")

    if not APPLY or (NEW_ONLY and png_exists and asset_exists):
        return

    if REBUILD or not png_exists:
        canvas = Canvas(SIZE, SIZE)
        paint_fn(canvas)
        canvas.write_png(png_path)

    if REBUILD or not asset_exists:
        task = ue.AssetImportTask()
        task.set_editor_property("filename", png_path)
        task.set_editor_property("destination_path", UI_ASSET_DIR)
        task.set_editor_property("destination_name", asset_name)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    tex = ue.load_asset(asset_path)
    if tex is None:
        raise RuntimeError(f"도감 텍스처 임포트 실패: {asset_path}")

    tex.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("srgb", True)
    if not ue.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False):
        raise RuntimeError(f"도감 텍스처 저장 실패: {asset_path}")


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    for key, paint_fn in DEX_PAINTERS:
        ensure_dex_icon(key, paint_fn)
    log("완료")


main()
