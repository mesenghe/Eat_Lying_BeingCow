# 프로젝트 Data 폴더의 CSV 원본을 데이터 테이블 에셋으로 만들고, 게임 모드 Blueprint의 Data 칸에 지정한다.
#
# 기본 실행은 할 일만 출력하는 미리보기이고, --apply를 줄 때만 에셋을 만들고 저장한다.
# 여러 번 실행해도 결과가 같다: 테이블이 없으면 새로 가져오고, 있으면 CSV 내용으로 다시 채운다.
#
# 실행 (에디터를 닫은 상태):
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi
# 또는 에디터 안: Output Log의 명령 입력을 Python으로 바꾸고 `<이 파일 경로> --apply`

import os
import sys

import unreal

APPLY = "--apply" in sys.argv[1:] or "--apply" in " ".join(sys.argv)

PROJECT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
DATA_FOLDER = "/Game/Data"
GAME_MODE_BP = "/Game/Blueprints/BP_ELB_GameMode"

# (CSV 파일, 만들 에셋 이름, 행 구조, 게임 모드의 칸 이름)
TABLES = [
    ("ELB_Foods.csv", "DT_Foods", "/Script/Eat_Lying_BeingCow.ELB_FoodRow", "food_table"),
    ("ELB_Cows.csv", "DT_Cows", "/Script/Eat_Lying_BeingCow.ELB_CowRow", "cow_table"),
    ("ELB_Zodiacs.csv", "DT_Zodiacs", "/Script/Eat_Lying_BeingCow.ELB_ZodiacRow", "zodiac_table"),
    ("ELB_LunarNewYear.csv", "DT_LunarNewYear", "/Script/Eat_Lying_BeingCow.ELB_LunarNewYearRow", "lunar_new_year_table"),
]


def log(message):
    unreal.log("[import_data_tables] " + message)


def import_new_table(csv_path, asset_name, row_struct):
    factory = unreal.CSVImportFactory()
    settings = factory.get_editor_property("automated_import_settings")
    settings.set_editor_property("import_type", unreal.CSVImportType.ECSV_DATA_TABLE)
    settings.set_editor_property("import_row_struct", row_struct)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", csv_path)
    task.set_editor_property("destination_path", DATA_FOLDER)
    task.set_editor_property("destination_name", asset_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("factory", factory)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])


def ensure_table(csv_name, asset_name, row_struct_path):
    csv_path = os.path.join(PROJECT_DIR, "Data", csv_name)
    asset_path = DATA_FOLDER + "/" + asset_name
    if not os.path.isfile(csv_path):
        raise RuntimeError("CSV 파일이 없습니다: " + csv_path)

    row_struct = unreal.load_object(None, row_struct_path)
    if row_struct is None:
        raise RuntimeError("행 구조를 찾지 못했습니다. 정식 빌드가 됐는지 확인하세요: " + row_struct_path)

    exists = unreal.EditorAssetLibrary.does_asset_exist(asset_path)
    log("{} -> {} ({})".format(csv_name, asset_path, "다시 채움" if exists else "새로 가져옴"))
    if not APPLY:
        return None

    if exists:
        table = unreal.load_asset(asset_path)
        if not unreal.DataTableFunctionLibrary.fill_data_table_from_csv_file(table, csv_path, row_struct):
            raise RuntimeError("CSV로 다시 채우지 못했습니다: " + asset_path)
        unreal.EditorAssetLibrary.save_asset(asset_path, only_if_is_dirty=False)
    else:
        import_new_table(csv_path, asset_name, row_struct)

    table = unreal.load_asset(asset_path)
    if table is None:
        raise RuntimeError("데이터 테이블을 만들지 못했습니다: " + asset_path)
    row_count = len(unreal.DataTableFunctionLibrary.get_data_table_row_names(table))
    log("  행 {}개".format(row_count))
    return table


def assign_to_game_mode(assignments):
    blueprint = unreal.load_asset(GAME_MODE_BP)
    if blueprint is None:
        raise RuntimeError("게임 모드 Blueprint가 없습니다: " + GAME_MODE_BP)
    defaults = unreal.get_default_object(blueprint.generated_class())

    for property_name, table in assignments:
        current = defaults.get_editor_property(property_name)
        log("{}.{}: {} -> {}".format(GAME_MODE_BP, property_name,
                                    current.get_path_name() if current else "없음",
                                    table.get_path_name() if table else "(미리보기)"))
        if APPLY:
            defaults.set_editor_property(property_name, table)

    if APPLY:
        unreal.EditorAssetLibrary.save_asset(GAME_MODE_BP, only_if_is_dirty=False)


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    assignments = []
    for csv_name, asset_name, row_struct_path, property_name in TABLES:
        table = ensure_table(csv_name, asset_name, row_struct_path)
        assignments.append((property_name, table))
    assign_to_game_mode(assignments)
    log("끝")


main()
