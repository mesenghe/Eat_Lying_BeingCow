# 프로젝트 Data/Fonts의 Noto Sans KR 글꼴 파일을 글꼴 면(Font Face) 에셋으로 가져오고, 게임 모드 Blueprint의 UI 글꼴 칸에 지정한다.
# 여러 굵기를 묶는 글꼴(Font) 에셋 구성(FontData)은 Python에서 지정할 수 없어서, 위젯 쪽 C++이 글꼴 면을 받아 묶는다.
# 라이선스: SIL Open Font License 1.1 (Data/Fonts/OFL.txt). 출처: https://github.com/notofonts/noto-cjk (Sans/SubsetOTF/KR)
#
# 기본 실행은 할 일만 출력하는 미리보기이고, --apply를 줄 때만 에셋을 만들고 저장한다.
# 여러 번 실행해도 결과가 같다: 이미 있는 글꼴 면은 건너뛴다.
#
# 글꼴 가져오기는 에디터 화면(Slate)이 있어야 해서 명령줄 전용 실행(-run=pythonscript)에서는 멈춘다. 아래처럼 에디터를 띄워 실행한다.
# 실행 (에디터를 닫은 상태, 끝나면 --quit으로 에디터가 스스로 닫힘):
#   UnrealEditor.exe <uproject> -ExecutePythonScript="<이 파일 경로> --apply --quit" -unattended -nosplash
# 또는 에디터 안: Output Log의 명령 입력을 Python으로 바꾸고 `<이 파일 경로> --apply`

import os
import sys

import unreal

APPLY = "--apply" in sys.argv[1:]
QUIT = "--quit" in sys.argv[1:]

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
FONT_FOLDER = "/Game/Fonts"

# (파일 이름, 글꼴 면 에셋 이름)
FACES = [
    ("NotoSansKR-Regular.otf", "FF_NotoSansKR_Regular"),
    ("NotoSansKR-Bold.otf", "FF_NotoSansKR_Bold"),
]


def log(message):
    unreal.log("[import_fonts] " + message)


def ensure_face(file_name, asset_name):
    source = os.path.join(PROJECT_DIR, "Data", "Fonts", file_name)
    asset_path = FONT_FOLDER + "/" + asset_name
    if not os.path.isfile(source):
        raise RuntimeError("글꼴 파일이 없습니다: " + source)

    exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path)
    log("{} -> {} ({})".format(file_name, asset_path, "이미 있음" if exists else "새로 가져옴"))
    if APPLY and not exists:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source)
        task.set_editor_property("destination_path", FONT_FOLDER)
        task.set_editor_property("destination_name", asset_name)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        task.set_editor_property("factory", unreal.FontFileImportFactory())
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return unreal.load_asset(asset_path) if APPLY else None


GAME_MODE_BP = "/Game/Blueprints/BP_ELB_GameMode"

# 게임 모드의 UI 글꼴 칸 이름과 넣을 글꼴 면
FONT_ASSIGNMENTS = [
    ("ui_regular_font_face", "FF_NotoSansKR_Regular"),
    ("ui_bold_font_face", "FF_NotoSansKR_Bold"),
]


def assign_to_game_mode():
    blueprint = unreal.load_asset(GAME_MODE_BP)
    if blueprint is None:
        raise RuntimeError("게임 모드 Blueprint가 없습니다: " + GAME_MODE_BP)
    defaults = unreal.get_default_object(blueprint.generated_class())
    for property_name, asset_name in FONT_ASSIGNMENTS:
        face = unreal.load_asset(FONT_FOLDER + "/" + asset_name) if APPLY else None
        current = defaults.get_editor_property(property_name)
        log("{}.{}: {} -> {}".format(GAME_MODE_BP, property_name, current.get_path_name() if current else "없음",
                                    face.get_path_name() if face else asset_name + " (미리보기)"))
        if APPLY:
            defaults.set_editor_property(property_name, face)
    if APPLY:
        unreal.EditorAssetLibrary.save_asset(GAME_MODE_BP, only_if_is_dirty=False)


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    try:
        for file_name, asset_name in FACES:
            ensure_face(file_name, asset_name)
        assign_to_game_mode()
        log("끝")
    except Exception as error:
        unreal.log_error("[import_fonts] 실패: {}".format(error))
    finally:
        if QUIT:
            unreal.SystemLibrary.quit_editor()


main()
