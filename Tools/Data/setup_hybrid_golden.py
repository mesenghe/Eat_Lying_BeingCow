# 08-3 잡종소(좌우 반반)와 황금소 전용 머티리얼 4종을 만들고 BP_ELB_DisplayCow 기본값에 연결한다.
# 기본 실행은 변경 없이 작업 대상만 출력하는 미리보기다.
# 정식 빌드 후 에디터를 닫고 아래처럼 --apply로 적용한다:
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<이 파일 경로> --apply" -unattended -nosplash -nullrhi

import sys

import unreal as ue

APPLY = "--apply" in sys.argv[1:] or "--apply" in " ".join(sys.argv)

MAT_DIR = "/Game/Materials"
DISPLAY_COW_BP = "/Game/Blueprints/BP_ELB_DisplayCow"
WHITE_TEX = "/Engine/EngineResources/WhiteSquareTexture"

GOLDEN_MAT = f"{MAT_DIR}/M_ELB_GoldenCow"
HYBRID_COAT_MAT = f"{MAT_DIR}/M_ELB_HybridCoat"
HYBRID_SIDE_COAT_MAT = f"{MAT_DIR}/M_ELB_HybridSideCoat"
HYBRID_SIDE_VERTEX_MAT = f"{MAT_DIR}/M_ELB_HybridSideVertex"


def log(msg):
    ue.log(f"[08-3] {msg}")


def build_signed_side_distance(mat, editor, x_base=-920, y_base=0):
    """액터 중심 평면(SplitAxis 기준)으로부터의 부호 있는 거리(cm) 식을 만든다."""
    world_pos = editor.create_material_expression(mat, ue.MaterialExpressionWorldPosition, x_base, y_base)
    actor_pos = editor.create_material_expression(mat, ue.MaterialExpressionActorPositionWS, x_base, y_base + 140)
    offset = editor.create_material_expression(mat, ue.MaterialExpressionSubtract, x_base + 220, y_base + 40)
    editor.connect_material_expressions(world_pos, "", offset, "A")
    editor.connect_material_expressions(actor_pos, "", offset, "B")

    split_axis = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, x_base, y_base + 280)
    split_axis.set_editor_property("parameter_name", "SplitAxis")
    split_axis.set_editor_property("default_value", ue.LinearColor(0.0, 1.0, 0.0, 0.0))

    signed_dist = editor.create_material_expression(mat, ue.MaterialExpressionDotProduct, x_base + 420, y_base + 120)
    editor.connect_material_expressions(offset, "", signed_dist, "A")
    editor.connect_material_expressions(split_axis, "", signed_dist, "B")
    return signed_dist


def ensure_golden_material():
    log(f"황금소 머티리얼: {GOLDEN_MAT}")
    if not APPLY:
        return None
    if ue.EditorAssetLibrary.does_asset_exist(GOLDEN_MAT):
        return ue.load_asset(GOLDEN_MAT)

    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_ELB_GoldenCow", MAT_DIR, ue.Material, ue.MaterialFactoryNew()
    )
    editor = ue.MaterialEditingLibrary

    base_col = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -380, -120)
    base_col.set_editor_property("parameter_name", "GoldColor")
    base_col.set_editor_property("default_value", ue.LinearColor(1.0, 0.74, 0.14, 1.0))
    editor.connect_material_property(base_col, "", ue.MaterialProperty.MP_BASE_COLOR)

    metallic = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -380, 80)
    metallic.set_editor_property("r", 0.88)
    editor.connect_material_property(metallic, "", ue.MaterialProperty.MP_METALLIC)

    roughness = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -380, 180)
    roughness.set_editor_property("r", 0.24)
    editor.connect_material_property(roughness, "", ue.MaterialProperty.MP_ROUGHNESS)

    glow = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -380, 290)
    glow.set_editor_property("parameter_name", "GoldGlow")
    glow.set_editor_property("default_value", ue.LinearColor(0.22, 0.14, 0.02, 1.0))
    editor.connect_material_property(glow, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)

    editor.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError(f"저장 실패: {GOLDEN_MAT}")
    return mat


def ensure_hybrid_coat_material():
    log(f"잡종소 반반 몸통 머티리얼: {HYBRID_COAT_MAT}")
    if not APPLY:
        return None
    if ue.EditorAssetLibrary.does_asset_exist(HYBRID_COAT_MAT):
        return ue.load_asset(HYBRID_COAT_MAT)

    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_ELB_HybridCoat", MAT_DIR, ue.Material, ue.MaterialFactoryNew()
    )
    editor = ue.MaterialEditingLibrary
    white_tex = ue.load_asset(WHITE_TEX)

    col_a = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -680, -340)
    col_a.set_editor_property("parameter_name", "CoatColorA")
    col_a.set_editor_property("default_value", ue.LinearColor(1.0, 1.0, 1.0, 1.0))
    tex_a = editor.create_material_expression(mat, ue.MaterialExpressionTextureSampleParameter2D, -680, -160)
    tex_a.set_editor_property("parameter_name", "CoatTextureA")
    tex_a.set_editor_property("texture", white_tex)
    coat_a = editor.create_material_expression(mat, ue.MaterialExpressionMultiply, -400, -240)
    editor.connect_material_expressions(col_a, "", coat_a, "A")
    editor.connect_material_expressions(tex_a, "", coat_a, "B")

    col_b = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -680, 40)
    col_b.set_editor_property("parameter_name", "CoatColorB")
    col_b.set_editor_property("default_value", ue.LinearColor(0.68, 0.22, 0.04, 1.0))
    tex_b = editor.create_material_expression(mat, ue.MaterialExpressionTextureSampleParameter2D, -680, 220)
    tex_b.set_editor_property("parameter_name", "CoatTextureB")
    tex_b.set_editor_property("texture", white_tex)
    coat_b = editor.create_material_expression(mat, ue.MaterialExpressionMultiply, -400, 120)
    editor.connect_material_expressions(col_b, "", coat_b, "A")
    editor.connect_material_expressions(tex_b, "", coat_b, "B")

    signed_dist = build_signed_side_distance(mat, editor, -1080, 420)
    sharp = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -640, 620)
    sharp.set_editor_property("r", 80.0)
    scaled = editor.create_material_expression(mat, ue.MaterialExpressionMultiply, -480, 520)
    editor.connect_material_expressions(signed_dist, "", scaled, "A")
    editor.connect_material_expressions(sharp, "", scaled, "B")

    half = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -480, 650)
    half.set_editor_property("r", 0.5)
    biased = editor.create_material_expression(mat, ue.MaterialExpressionAdd, -330, 540)
    editor.connect_material_expressions(scaled, "", biased, "A")
    editor.connect_material_expressions(half, "", biased, "B")

    alpha = editor.create_material_expression(mat, ue.MaterialExpressionSaturate, -200, 540)
    editor.connect_material_expressions(biased, "", alpha, "")

    lerp = editor.create_material_expression(mat, ue.MaterialExpressionLinearInterpolate, -140, 0)
    editor.connect_material_expressions(coat_a, "", lerp, "A")
    editor.connect_material_expressions(coat_b, "", lerp, "B")
    editor.connect_material_expressions(alpha, "", lerp, "Alpha")
    editor.connect_material_property(lerp, "", ue.MaterialProperty.MP_BASE_COLOR)

    roughness = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -140, 200)
    roughness.set_editor_property("r", 0.85)
    editor.connect_material_property(roughness, "", ue.MaterialProperty.MP_ROUGHNESS)

    editor.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError(f"저장 실패: {HYBRID_COAT_MAT}")
    return mat


def build_side_opacity_mask(mat, editor):
    """KeepSide(-1=왼쪽 유지, +1=오른쪽 유지)에 따라 반대쪽 절반을 잘라내는 OpacityMask 식을 연결한다."""
    mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
    mat.set_editor_property("two_sided", True)

    signed_dist = build_signed_side_distance(mat, editor, -1060, 260)
    keep_side = editor.create_material_expression(mat, ue.MaterialExpressionScalarParameter, -640, 480)
    keep_side.set_editor_property("parameter_name", "KeepSide")
    keep_side.set_editor_property("default_value", -1.0)

    directed = editor.create_material_expression(mat, ue.MaterialExpressionMultiply, -460, 380)
    editor.connect_material_expressions(signed_dist, "", directed, "A")
    editor.connect_material_expressions(keep_side, "", directed, "B")

    bias = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -460, 520)
    bias.set_editor_property("r", 0.5)
    shifted = editor.create_material_expression(mat, ue.MaterialExpressionAdd, -300, 400)
    editor.connect_material_expressions(directed, "", shifted, "A")
    editor.connect_material_expressions(bias, "", shifted, "B")

    mask = editor.create_material_expression(mat, ue.MaterialExpressionSaturate, -160, 400)
    editor.connect_material_expressions(shifted, "", mask, "")
    editor.connect_material_property(mask, "", ue.MaterialProperty.MP_OPACITY_MASK)


def ensure_hybrid_side_coat_material():
    log(f"잡종소 반쪽 털 파츠 머티리얼: {HYBRID_SIDE_COAT_MAT}")
    if not APPLY:
        return None
    if ue.EditorAssetLibrary.does_asset_exist(HYBRID_SIDE_COAT_MAT):
        return ue.load_asset(HYBRID_SIDE_COAT_MAT)

    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_ELB_HybridSideCoat", MAT_DIR, ue.Material, ue.MaterialFactoryNew()
    )
    editor = ue.MaterialEditingLibrary

    col = editor.create_material_expression(mat, ue.MaterialExpressionVectorParameter, -520, -140)
    col.set_editor_property("parameter_name", "CoatColor")
    col.set_editor_property("default_value", ue.LinearColor(1.0, 1.0, 1.0, 1.0))

    tex = editor.create_material_expression(mat, ue.MaterialExpressionTextureSampleParameter2D, -520, 40)
    tex.set_editor_property("parameter_name", "CoatTexture")
    tex.set_editor_property("texture", ue.load_asset(WHITE_TEX))

    mul = editor.create_material_expression(mat, ue.MaterialExpressionMultiply, -220, -40)
    editor.connect_material_expressions(col, "", mul, "A")
    editor.connect_material_expressions(tex, "", mul, "B")
    editor.connect_material_property(mul, "", ue.MaterialProperty.MP_BASE_COLOR)

    rough = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -220, 120)
    rough.set_editor_property("r", 0.85)
    editor.connect_material_property(rough, "", ue.MaterialProperty.MP_ROUGHNESS)

    build_side_opacity_mask(mat, editor)
    editor.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError(f"저장 실패: {HYBRID_SIDE_COAT_MAT}")
    return mat


def ensure_hybrid_side_vertex_material():
    log(f"잡종소 반쪽 버텍스 색 파츠 머티리얼: {HYBRID_SIDE_VERTEX_MAT}")
    if not APPLY:
        return None
    if ue.EditorAssetLibrary.does_asset_exist(HYBRID_SIDE_VERTEX_MAT):
        return ue.load_asset(HYBRID_SIDE_VERTEX_MAT)

    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_ELB_HybridSideVertex", MAT_DIR, ue.Material, ue.MaterialFactoryNew()
    )
    editor = ue.MaterialEditingLibrary

    vcol = editor.create_material_expression(mat, ue.MaterialExpressionVertexColor, -340, -60)
    editor.connect_material_property(vcol, "", ue.MaterialProperty.MP_BASE_COLOR)

    rough = editor.create_material_expression(mat, ue.MaterialExpressionConstant, -340, 100)
    rough.set_editor_property("r", 0.80)
    editor.connect_material_property(rough, "", ue.MaterialProperty.MP_ROUGHNESS)

    build_side_opacity_mask(mat, editor)
    editor.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False):
        raise RuntimeError(f"저장 실패: {HYBRID_SIDE_VERTEX_MAT}")
    return mat


def assign_to_display_cow(golden_mat, hybrid_coat_mat, hybrid_side_coat_mat, hybrid_side_vcol_mat):
    log(f"{DISPLAY_COW_BP} 기본값에 잡종소·황금소 머티리얼 연결")
    if not APPLY:
        return

    bp = ue.load_asset(DISPLAY_COW_BP)
    if bp is None:
        raise RuntimeError(f"Blueprint 없음: {DISPLAY_COW_BP}")

    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    cdo = ue.get_default_object(bp.generated_class())
    cdo.set_editor_property("golden_material", golden_mat)
    cdo.set_editor_property("hybrid_coat_material", hybrid_coat_mat)
    cdo.set_editor_property("hybrid_side_coat_material", hybrid_side_coat_mat)
    cdo.set_editor_property("hybrid_side_vertex_material", hybrid_side_vcol_mat)
    ue.BlueprintEditorLibrary.compile_blueprint(bp)
    if not ue.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False):
        raise RuntimeError(f"Blueprint 저장 실패: {DISPLAY_COW_BP}")


def main():
    log("모드: " + ("적용" if APPLY else "미리보기 (--apply를 주면 적용)"))
    golden = ensure_golden_material()
    h_coat = ensure_hybrid_coat_material()
    h_side_coat = ensure_hybrid_side_coat_material()
    h_side_vcol = ensure_hybrid_side_vertex_material()
    assign_to_display_cow(golden, h_coat, h_side_coat, h_side_vcol)
    log("완료")


main()
