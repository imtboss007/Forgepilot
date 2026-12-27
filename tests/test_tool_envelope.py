import pytest

from forgepilot.domain import AxialCylinderEnvelope, ToolAssemblyEnvelope


def segment(name="holder", role="holder", radius=25.0, z_min=-60.0, z_max=-10.0, source="measured holder drawing"):
    return AxialCylinderEnvelope(name, role, radius, z_min, z_max, source)


def test_tool_assembly_envelope_accepts_explicit_segments():
    envelope = ToolAssemblyEnvelope(
        "BT40-ER32 + 10mm endmill",
        100.0,
        (
            segment("holder_body", radius=25.0, z_min=-60.0, z_max=-10.0),
            segment("shank", role="shank", radius=5.0, z_min=-100.0, z_max=-60.0),
            segment("cutter", role="cutter", radius=5.0, z_min=-100.0, z_max=-75.0),
        ),
        "drawing-rev-C",
    )
    assert envelope.maximum_radius_mm == 25.0
    assert envelope.minimum_z_mm == -100.0


@pytest.mark.parametrize(
    "kwargs",
    [
        {"radius": 0.0},
        {"z_min": -20.0, "z_max": -20.0},
        {"z_min": -20.0, "z_max": 1.0},
    ],
)
def test_axial_segment_rejects_invalid_geometry(kwargs):
    with pytest.raises(ValueError):
        segment(**kwargs)


def test_envelope_requires_measured_source_and_revision():
    with pytest.raises(ValueError):
        AxialCylinderEnvelope("holder", "holder", 20, -50, -5, "")
    with pytest.raises(ValueError):
        ToolAssemblyEnvelope("assembly", 80, (segment(),), "")


def test_envelope_rejects_segments_beyond_gauge_length():
    with pytest.raises(ValueError):
        ToolAssemblyEnvelope("assembly", 50, (segment(z_min=-60),), "rev-A")


def test_envelope_rejects_duplicate_component_names():
    with pytest.raises(ValueError):
        ToolAssemblyEnvelope(
            "assembly", 100,
            (segment("same"), segment("same", role="shank", radius=5)),
            "rev-A",
        )
