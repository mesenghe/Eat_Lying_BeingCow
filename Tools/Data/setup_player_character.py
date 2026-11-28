# 플레이어 캐릭터와 눕기 가구를 07-1 구성으로 맞춘다.
# - 단색 머티리얼 M_ELB_SolidColor(색 파라미터 "Color")를 만든다.
# - BP_ELB_PlayerCharacter의 부모를 ELB_PlayerCharacter로 바꾸고, 임시로 붙어 있던 Cube 컴포넌트를 지운다.
# - 캐릭터 몸에 쓸 메시(엔진 기본 도형)와 머티리얼을 Class Defaults에 지정한다.
# - BP_Bed, BP_Sofa의 누울 자리(LiePoint)를 가구 윗면 가운데로 옮긴다.
#
# 기본 실행은 할 일만 출력하는 미리보기이고, --apply를 줄 때만 에셋을 만들고 저장한다. 여러 번 실행해도 결과가 같다.
# 실행 (에디터를 닫은 상태):
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi

import sys

import unreal

APPLY = "--apply" in sys.argv[1:]

MATERIAL_FOLDER = "/Game/Materials"
MATERIAL_NAME = "M_ELB_SolidColor"
CHARACTER_BP = "/Game/Blueprints/BP_ELB_PlayerCharacter"
BOX_MESH = "/Engine/BasicShapes/Cube.Cube"
BALL_MESH = "/Engine/BasicShapes/Sphere.Sphere"

# (가구 Blueprint, 누울 자리 위치). 가구 메시 윗면 높이에 맞춘다(침대 50cm, 소파 60cm).
LIE_POINTS = [
    ("/Game/Blueprints/BP_Bed", unreal.Vector(0.0, 0.0, 50.0)),
    ("/Game/Blueprints/BP_Sofa", unreal.Vector(0.0, 0.0, 60.0)),
]

SUBOBJECTS = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
LIB = unreal.SubobjectDataBlueprintFunctionLibrary


def log(message):
    unreal.log("[setup_player_character] " + message)


def ensure_material():
    path = MATERIAL_FOLDER + "/" + MATERIAL_NAME
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log(path + " 이미 있음")
        return unreal.load_asset(path)
    log(path + " 새로 만듦")
    if not APPLY:
        return None

    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(MATERIAL_NAME, MATERIAL_FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    color = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -400, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    roughness = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 250)
    roughness.set_editor_property("r", 0.85)
    unreal.MaterialEditingLibrary.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    return material


def find_subobject(blueprint, variable_name):
    handles = SUBOBJECTS.k2_gather_subobject_data_for_blueprint(blueprint)
    for handle in handles:
        data = LIB.get_data(handle)
        if str(LIB.get_variable_name(data)) == variable_name:
            return handles[0], handle, LIB.get_object(data)
    return handles[0], None, None


def setup_character(material):
    blueprint = unreal.load_asset(CHARACTER_BP)
    defaults = unreal.get_default_object(blueprint.generated_class())
    if not isinstance(defaults, unreal.ELB_PlayerCharacter):
        log(CHARACTER_BP + " 부모를 ELB_PlayerCharacter로 바꿈")
        if APPLY:
            unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.ELB_PlayerCharacter.static_class())
            unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    else:
        log(CHARACTER_BP + " 부모는 이미 ELB_PlayerCharacter")

    root_handle, cube_handle, _ = find_subobject(blueprint, "Cube")
    if cube_handle is not None:
        log(CHARACTER_BP + " 임시 Cube 컴포넌트 지움")
        if APPLY:
            SUBOBJECTS.delete_subobject(root_handle, cube_handle, blueprint)
    else:
        log(CHARACTER_BP + " 임시 Cube 컴포넌트 없음")

    log(CHARACTER_BP + " 몸 메시·머티리얼 지정")
    if APPLY:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        defaults = unreal.get_default_object(blueprint.generated_class())
        defaults.set_editor_property("box_mesh", unreal.load_asset(BOX_MESH))
        defaults.set_editor_property("ball_mesh", unreal.load_asset(BALL_MESH))
        defaults.set_editor_property("color_material", material)
        unreal.EditorAssetLibrary.save_asset(CHARACTER_BP, only_if_is_dirty=False)


def setup_lie_points():
    for path, location in LIE_POINTS:
        blueprint = unreal.load_asset(path)
        _, handle, component = find_subobject(blueprint, "LiePoint")
        if component is None:
            raise RuntimeError(path + "에 LiePoint가 없습니다. 정식 빌드가 됐는지 확인하세요.")
        log("{} LiePoint {} -> {}".format(path, component.get_editor_property("relative_location"), location))
        if APPLY:
            component.set_editor_property("relative_location", location)
            unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
            unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    material = ensure_material()
    setup_character(material)
    setup_lie_points()
    log("끝")


main()
