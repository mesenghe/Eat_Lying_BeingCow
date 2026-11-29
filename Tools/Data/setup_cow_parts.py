# 07-2 중립 소 부위의 로우폴리 메시를 만들고 플레이어 Blueprint에 배치한다.
# 기본은 미리보기다. 에디터 종료 후 -run=pythonscript -script="<이 파일> --apply"로 적용한다.
import sys

import unreal as ue


BP_PATH = "/Game/Blueprints/BP_ELB_PlayerCharacter"
MESH_DIR = "/Game/Meshes"
MATERIAL_PATH = "/Game/Materials/M_ELB_CowPartColors"


def make_material():
    """부위별로 칠한 버텍스 색을 표시하는 공용 머티리얼을 준비한다."""
    if ue.EditorAssetLibrary.does_asset_exist(MATERIAL_PATH):
        return ue.load_asset(MATERIAL_PATH)
    folder, name = MATERIAL_PATH.rsplit("/", 1)
    material = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, ue.Material, ue.MaterialFactoryNew())
    editor = ue.MaterialEditingLibrary
    colors = editor.create_material_expression(material, ue.MaterialExpressionVertexColor, -280, 0)
    if not editor.connect_material_property(colors, "", ue.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError("부위 메시의 버텍스 색을 머티리얼에 연결하지 못했습니다.")
    editor.recompile_material(material)
    if not ue.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"머티리얼 저장 실패: {MATERIAL_PATH}")
    return material


def append_colored(mesh, piece, rgb):
    """한 색으로 칠한 조각을 부위 메시에 합친다."""
    ue.GeometryScript_VertexColors.set_mesh_constant_vertex_color(
        piece, ue.LinearColor(*rgb, 1.0), ue.GeometryScriptColorFlags())
    ue.GeometryScript_MeshEdits.append_mesh(mesh, piece, ue.Transform())


def oval(mesh, center, radii, color, roll=0):
    """지정한 중심과 반지름으로 각진 타원체를 만든다."""
    transform = ue.Transform()
    transform.translation = ue.Vector(*center)
    transform.scale3d = ue.Vector(*radii)
    transform.rotation = ue.Rotator(roll=roll).quaternion()
    piece = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_sphere_lat_long(
        piece, ue.GeometryScriptPrimitiveOptions(), transform, 1, 6, 12)
    append_colored(mesh, piece, color)


def taper(mesh, start, end, base_radius, tip_radius, color):
    """두 지점을 잇는 끝이 가늘어지는 팔각 기둥을 만든다."""
    direction = ue.Vector(*end) - ue.Vector(*start)
    transform = ue.Transform()
    transform.translation = ue.Vector(*start)
    transform.rotation = ue.MathLibrary.make_rot_from_z(direction).quaternion()
    piece = ue.DynamicMesh()
    ue.GeometryScript_Primitives.append_cone(
        piece, ue.GeometryScriptPrimitiveOptions(), transform,
        base_radius, tip_radius, direction.length(), 8, 1)
    append_colored(mesh, piece, color)


# 머리 중심 기준, 좌우로 펼쳐진 회색 귀 앞면에 안쪽 귓바퀴를 넣는다.
def ears(mesh):
    for side in (-1, 1):
        oval(mesh, (0, side * 29, 9), (6, 18, 8), (0.34, 0.32, 0.30), side * 12)
        oval(mesh, (4.4, side * 31, 9), (2.1, 12, 4.7), (0.52, 0.42, 0.41), side * 12)


# 몸통 뒤에서 바깥으로 빠진 뒤 아래로 떨어지는 단색 꼬리와 끝의 털.
def tail(mesh):
    color = (0.21, 0.16, 0.13)
    bend = (-23, 3, -17)
    tip = (-31, 8, -43)
    taper(mesh, (-11, 0, -11), bend, 4.2, 3.5, color)
    oval(mesh, bend, (3.5, 3.5, 3.5), color)
    taper(mesh, bend, tip, 3.5, 2.7, color)
    oval(mesh, (-31, 8, -46), (5, 5, 7), color)
    taper(mesh, (-31, 8, -46), (-32, 9, -58), 5, 0.6, color)


def horns(mesh):
    """머리 위에 바깥으로 살짝 벌어진 짧은 뿔 한 쌍을 만든다."""
    for side in (-1, 1):
        taper(mesh, (-3, side * 13, 17), (-4, side * 21, 40), 7, 0.8, (0.80, 0.69, 0.47))


def nose(mesh):
    """머리 앞쪽에 분홍 주둥이와 어두운 콧구멍 두 개를 만든다."""
    oval(mesh, (22, 0, -5), (10, 17, 10), (0.92, 0.42, 0.47))
    for side in (-1, 1):
        oval(mesh, (30.2, side * 6.8, -3), (1.7, 3, 2.7), (0.22, 0.08, 0.09))


PARTS = (
    ("Ears", ue.ELB_CowPart.EARS, "Head", ears),
    ("Tail", ue.ELB_CowPart.TAIL, "Torso", tail),
    ("Horns", ue.ELB_CowPart.HORNS, "Head", horns),
    ("Nose", ue.ELB_CowPart.NOSE, "Head", nose),
)


def ensure_mesh(name, sculpt, material):
    """완성된 부위를 충돌 없는 정적 메시로 저장하고 기존 에셋은 재사용한다."""
    path = f"{MESH_DIR}/SM_ELB_Cow{name}"
    if ue.EditorAssetLibrary.does_asset_exist(path):
        mesh = ue.load_asset(path)
        if mesh.get_material(0) != material:
            mesh.set_material(0, material)
            if not ue.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False):
                raise RuntimeError(f"메시 저장 실패: {path}")
        return mesh
    geometry = ue.DynamicMesh()
    sculpt(geometry)
    ue.GeometryScript_Normals.set_per_face_normals(geometry)
    options = ue.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.enable_collision = False
    mesh, result = ue.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
        geometry, path, options)
    if result != ue.GeometryScriptOutcomePins.SUCCESS:
        raise RuntimeError(f"메시 생성 실패: {path}")
    mesh.set_material(0, material)
    if not ue.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"메시 저장 실패: {path}")
    return mesh


def attach_part(blueprint, name, part, parent_name, mesh):
    """Blueprint의 머리 또는 몸통 아래에 성장 단계와 메시를 지정한다."""
    subsystem = ue.get_engine_subsystem(ue.SubobjectDataSubsystem)
    lib = ue.SubobjectDataBlueprintFunctionLibrary
    handles = {str(lib.get_variable_name(lib.get_data(h))): h
               for h in subsystem.k2_gather_subobject_data_for_blueprint(blueprint)}
    parent = handles[parent_name]
    component_name = "Cow" + name
    handle = handles.get(component_name)
    created = handle is None
    if created:
        params = ue.AddNewSubobjectParams(
            parent_handle=parent, new_class=ue.ELB_CowPartMeshComponent.static_class(),
            blueprint_context=blueprint)
        handle, reason = subsystem.add_new_subobject(params)
        if not lib.is_handle_valid(handle) or not subsystem.rename_subobject(handle, component_name):
            raise RuntimeError(f"{component_name} 배치 실패: {reason}")
    component = lib.get_associated_object(lib.get_data(handle))
    # 몸통과 머리의 원본 도형에 적용된 비균일 배율을 상쇄해 부위 제작 단위(cm)를 유지한다.
    scale = lib.get_associated_object(lib.get_data(parent)).get_editor_property("relative_scale3d")
    properties = {"part": part, "static_mesh": mesh, "relative_location": ue.Vector(),
                  "relative_rotation": ue.Rotator(),
                  "relative_scale3d": ue.Vector(1 / scale.x, 1 / scale.y, 1 / scale.z)}
    changed = created
    for key, value in properties.items():
        if component.get_editor_property(key) != value:
            component.set_editor_property(key, value)
            changed = True
    return changed


def main():
    """작업 대상을 표시하고 적용 모드에서는 변경된 Blueprint를 저장한다."""
    for name, _, parent, _ in PARTS:
        ue.log(f"[07-2] {MESH_DIR}/SM_ELB_Cow{name} → {BP_PATH}.{parent}")
    if "--apply" not in sys.argv[1:]:
        return
    blueprint = ue.load_asset(BP_PATH)
    material = make_material()
    changed = False
    for name, part, parent, sculpt in PARTS:
        mesh = ensure_mesh(name, sculpt, material)
        if attach_part(blueprint, name, part, parent, mesh):
            changed = True
    if changed:
        ue.BlueprintEditorLibrary.compile_blueprint(blueprint)
        if not ue.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False):
            raise RuntimeError(f"캐릭터 Blueprint 저장 실패: {BP_PATH}")


main()
