import pytest

from forgepilot.domain import (
    AxisLimits,
    CuttingTool,
    Feature,
    FeatureKind,
    MachineProfile,
    Stock,
    ToolAssembly,
)


def test_machine_profile_accepts_valid_vmc_limits():
    machine = MachineProfile(
        "VMC-1200", "Fanuc-compatible", AxisLimits(0, 1200),
        AxisLimits(0, 600), AxisLimits(-600, 0), 12000, 12000,
    )
    assert machine.supported_axes == 3


def test_tool_rejects_flute_longer_than_overall_length():
    with pytest.raises(ValueError):
        CuttingTool(1, "10 mm end mill", "end_mill", 10, 60, 50, 10000, 3000)


def test_tool_assembly_requires_holder_data():
    tool = CuttingTool(1, "10 mm end mill", "end_mill", 10, 25, 75, 10000, 3000)
    with pytest.raises(ValueError):
        ToolAssembly(tool, "", 80, 12000)


def test_stock_requires_material_and_positive_dimensions():
    with pytest.raises(ValueError):
        Stock("Aluminium", 100, 0, 50)


def test_feature_retains_confidence_and_provenance():
    feature = Feature(FeatureKind.THROUGH_HOLE, "H1", 0.98, "STEP face set", diameter_mm=10)
    assert feature.source == "STEP face set"
    assert feature.requires_review is True
