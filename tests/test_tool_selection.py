from forgepilot.domain import (
    AxisLimits,
    CuttingTool,
    Feature,
    FeatureKind,
    MachineProfile,
    ToolAssembly,
)
from forgepilot.planning import SelectionStatus, select_tool_for_feature


def machine():
    return MachineProfile(
        "VMC-1200",
        "Fanuc-compatible",
        AxisLimits(0, 1200),
        AxisLimits(0, 600),
        AxisLimits(-600, 0),
        12000,
        12000,
    )


def assembly(number, diameter, flute, tool_type="end_mill", materials=("aluminium",)):
    tool = CuttingTool(
        number,
        f"{diameter:g} mm {tool_type}",
        tool_type,
        diameter,
        flute,
        flute + 40,
        10000,
        5000,
        materials,
    )
    return ToolAssembly(tool, "ER32", 80, 9000)


def test_slot_selects_largest_cutter_that_fits_and_reaches_depth():
    feature = Feature(
        FeatureKind.SLOT, "S1", 0.95, "operator-confirmed drawing",
        width_mm=12, depth_mm=15,
    )
    tools = [
        assembly(1, 10, 20),
        assembly(2, 12.5, 20),
        assembly(3, 8, 10),
    ]

    result = select_tool_for_feature(feature, tools, machine(), material="aluminium")

    assert result.status == SelectionStatus.CANDIDATE_SELECTED
    assert result.selected.tool.tool_number == 1
    assert result.spindle_ceiling_rpm == 9000
    assert result.feed_ceiling_mm_min == 5000
    assert result.requires_engineer_review is True


def test_hole_selection_requires_diameter_match():
    feature = Feature(
        FeatureKind.THROUGH_HOLE, "H1", 0.99, "confirmed hole callout",
        diameter_mm=8, depth_mm=20,
    )
    tools = [assembly(1, 7.9, 25, "drill"), assembly(2, 8, 25, "twist_drill")]

    result = select_tool_for_feature(feature, tools, machine(), material="aluminium")

    assert result.selected.tool.tool_number == 2


def test_material_mismatch_does_not_select_tool():
    feature = Feature(
        FeatureKind.POCKET, "P1", 0.9, "operator-confirmed drawing",
        width_mm=20, depth_mm=10,
    )
    result = select_tool_for_feature(
        feature, [assembly(1, 10, 20, materials=("steel",))],
        machine(), material="aluminium",
    )

    assert result.status == SelectionStatus.NO_COMPATIBLE_TOOL
    assert result.selected is None


def test_threaded_hole_requires_manual_process_review():
    feature = Feature(
        FeatureKind.THREADED_HOLE, "TH1", 0.98, "drawing thread note",
        diameter_mm=8, depth_mm=15,
    )

    result = select_tool_for_feature(feature, [assembly(1, 8, 25, "drill")],
                                     machine(), material="aluminium")

    assert result.status == SelectionStatus.MANUAL_REVIEW
    assert result.selected is None


def test_missing_depth_cannot_produce_tool_candidate():
    feature = Feature(
        FeatureKind.POCKET, "P2", 0.9, "drawing outline", width_mm=20,
    )

    result = select_tool_for_feature(feature, [assembly(1, 10, 25)],
                                     machine(), material="aluminium")

    assert result.status == SelectionStatus.MANUAL_REVIEW
