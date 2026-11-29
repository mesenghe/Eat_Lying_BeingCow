# 10-15 음식 도감 그림. 음식 메시를 투명 배경으로 찍은 Data/UI/Food_<음식>.png를 Content/UI/T_ELB_Food_<음식>으로 가져온다.
# 1) 찍기(그래픽 장치 필요): UnrealEditor.exe <uproject> /Game/Maps/L_Room -unattended -ExecCmds="py <이 파일 경로> --capture <출력 폴더>"
#      맵을 저장하지 않고 원본 픽셀을 <출력 폴더>/*.raw로 남긴 뒤 에디터를 끝낸다.
# 2) 변환(일반 Python, Pillow 필요):  python <이 파일 경로> --convert <출력 폴더>
# 3) 가져오기(에디터를 닫고): UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi
# 인자가 없으면 변경 없이 대상만 출력한다. 이미 있는 에셋은 건너뛴다(--rebuild면 다시 가져온다).

import csv
import os
import sys

ARGS = " ".join(sys.argv)
SIZE = 256
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
RAW_UI_DIR = os.path.join(ROOT, "Data", "UI")
UI_ASSET_DIR = "/Game/UI"


def food_keys():
    with open(os.path.join(ROOT, "Data", "ELB_Foods.csv"), encoding="utf-8-sig", newline="") as f:
        return [row["---"] for row in csv.DictReader(f)]


def convert(raw_dir):
    """선형 색과 투명도(알파 = 1 - 불투명도)를 감마 색 PNG로 바꾸고 음식에 맞춰 잘라 낸다."""
    import struct

    from PIL import Image

    for key in food_keys():
        data = open(os.path.join(raw_dir, key + ".raw"), "rb").read()
        vals = struct.unpack("<%df" % (SIZE * SIZE * 4), data)
        covered = [vals[i:i + 3] for i in range(0, len(vals), 4) if vals[i + 3] < 0.5]
        # 음식마다 밝기를 맞춘다: 밝은 쪽 2% 픽셀이 거의 흰색이 되게 한다.
        lum = sorted(max(c) for c in covered)
        gain = 0.82 / max(1e-4, lum[int(len(lum) * 0.98)])
        img = Image.new("RGBA", (SIZE, SIZE))
        px = []
        for i in range(0, len(vals), 4):
            cover = max(0.0, min(1.0, 1.0 - vals[i + 3]))
            rgb = [max(0.0, v * gain / max(cover, 1e-3)) if cover > 0.01 else 0.0 for v in vals[i:i + 3]]
            px.append(tuple(int(255 * min(1.0, v) ** (1 / 2.2) + 0.5) for v in rgb) + (int(255 * cover + 0.5),))
        img.putdata(px)
        box = img.getbbox()
        img = img.crop(box)
        side = int(max(img.size) * 1.06)
        out = Image.new("RGBA", (side, side))
        out.paste(img, ((side - img.width) // 2, (side - img.height) // 2))
        out.resize((SIZE, SIZE), Image.LANCZOS).save(os.path.join(RAW_UI_DIR, "Food_%s.png" % key))
    print("변환 %d개" % len(food_keys()))


def capture(out_dir):
    """음식 메시 하나씩을 장면 캡처로 찍어 픽셀을 파일로 남긴다. 맵은 저장하지 않는다."""
    import struct
    import time

    import unreal as ue

    os.makedirs(out_dir, exist_ok=True)
    keys = food_keys()
    state = {"i": -1, "t": time.time() + 15.0, "actors": None}

    def tick(_):
        if time.time() < state["t"]:
            return
        actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
        origin = ue.Vector(0.0, 0.0, -4000.0)
        if state["actors"] is None:
            # 방 조명이 닿지 않는 아래쪽에 전용 조명을 두고 찍는다.
            food = actors.spawn_actor_from_class(ue.StaticMeshActor, origin)
            for loc, power in ((ue.Vector(-70, -60, 120), 2600.0), (ue.Vector(-90, 80, 60), 1200.0), (ue.Vector(60, 0, 130), 900.0)):
                light = actors.spawn_actor_from_class(ue.PointLight, origin + loc)
                light.point_light_component.set_mobility(ue.ComponentMobility.MOVABLE)
                light.point_light_component.set_intensity(power)
                light.point_light_component.set_attenuation_radius(600.0)
            cam_loc = origin + ue.Vector(-95, 0, 78)
            cap = actors.spawn_actor_from_class(ue.SceneCapture2D, cam_loc, ue.MathLibrary.find_look_at_rotation(cam_loc, origin + ue.Vector(0, 0, 6)))
            comp = cap.capture_component2d
            world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
            rt = ue.RenderingLibrary.create_render_target2d(world, SIZE, SIZE, ue.TextureRenderTargetFormat.RTF_RGBA16F, ue.LinearColor(0, 0, 0, 1), False)
            comp.set_editor_property("texture_target", rt)
            comp.set_editor_property("capture_source", ue.SceneCaptureSource.SCS_SCENE_COLOR_HDR)
            comp.set_editor_property("primitive_render_mode", ue.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST)
            comp.set_editor_property("fov_angle", 24.0)
            comp.set_editor_property("capture_every_frame", False)
            comp.set_editor_property("capture_on_movement", False)
            comp.show_only_actor_components(food)
            state["actors"] = (food, comp, rt, world)
            state["t"] = time.time() + 1.0
            return
        food, comp, rt, world = state["actors"]
        if state["i"] >= 0:
            comp.capture_scene()
            pixels = ue.RenderingLibrary.read_render_target_raw(world, rt, False)
            pixels = pixels[1] if isinstance(pixels, tuple) else pixels
            with open(os.path.join(out_dir, keys[state["i"]] + ".raw"), "wb") as f:
                f.write(b"".join(struct.pack("<4f", p.r, p.g, p.b, p.a) for p in pixels))
        state["i"] += 1
        if state["i"] >= len(keys):
            ue.unregister_slate_post_tick_callback(handle)
            ue.log("[10-15] 찍기 완료 %d" % len(keys))
            ue.SystemLibrary.quit_editor()
            return
        food.static_mesh_component.set_static_mesh(ue.load_asset("/Game/Meshes/SM_ELB_Food_%s" % keys[state["i"]]))
        food.set_actor_rotation(ue.Rotator(0.0, 0.0, -150.0), True)
        comp.capture_scene()
        state["t"] = time.time() + 0.7

    handle = ue.register_slate_post_tick_callback(tick)


def import_all(apply, rebuild):
    import unreal as ue

    for key in food_keys():
        png_path = os.path.join(RAW_UI_DIR, f"Food_{key}.png")
        asset_name = f"T_ELB_Food_{key}"
        exists = ue.EditorAssetLibrary.does_asset_exist(f"{UI_ASSET_DIR}/{asset_name}")
        ue.log(f"[10-15] {asset_name} (PNG {'있음' if os.path.isfile(png_path) else '없음'}, 에셋 {'있음' if exists else '임포트'})")
        if not apply or (exists and not rebuild):
            continue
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
    ue.log("[10-15] 완료")


if "--convert" in ARGS:
    convert(sys.argv[sys.argv.index("--convert") + 1])
elif "--capture" in ARGS:
    capture(sys.argv[sys.argv.index("--capture") + 1])
else:
    import_all("--apply" in ARGS, "--rebuild" in ARGS)
