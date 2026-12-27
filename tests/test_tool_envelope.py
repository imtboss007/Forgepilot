import json

import pytest

from forgepilot.domain import AxialCylinderEnvelope, ToolAssemblyEnvelope


def segment(
    name="holder",
    role="holder",
    radius=25.0,
    z_min=-60.0,
    z_max=-10.0,
    source="measured holder drawing",
):
    return AxialCylinderEnvelope(name, role, radius, z_min, z_max, source)


def test_tool_assembly_envelope_accepts_explicit_segments():
    envelope = ToolAssemblyEnvelope(
        "BT40-ER32 + 10mm endmill",
        100.0,
        (
            segment("holder_body", radius=25.0, z_min=-60.0, z_max=-10.0),
            segment("shank", role="shank", radius=5.0, z_min=-75.0, z_max=-60.0),
            segment("cutter", role="cutter", radius=5.0, z_min=-100.0, z_max=-75.0),
        ),
        "drawing-rev-C",
    )
    assert envelope.maximum_radius_mm == 25.0
    assert envelope.minimum_z_mm == -100.0
    assert envelope.cutter_tip_z_mm == -100.0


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
            "assembly",
            100,
            (segment("same"), segment("same", role="shank", radius=5)),
            "rev-A",
        )


def test_tool_identity_is_all_or_nothing():
    with pytest.raises(ValueError):
        ToolAssemblyEnvelope("assembly", 100, (segment(),), "rev-A", tool_number=1)
    with pytest.raises(ValueError):
        ToolAssemblyEnvelope("assembly", 100, (segment(),), "rev-A", tool_id="T1")
    with pytest.raises(ValueError):
        ToolAssemblyEnvelope("assembly", 100, (segment(),), "rev-A", tool_number=0, tool_id="T1")


def test_native_payload_matches_the_versioned_bridge_contract():
    envelope = ToolAssemblyEnvelope(
        "CI measured tool assembly",
        100.0,
        (
            segment(
                "holder_body",
                radius=25.0,
                z_min=-60.0,
                z_max=-10.0,
                source="synthetic CI envelope fixture",
            ),
            segment(
                "shank",
                role="shank",
                radius=5.0,
                z_min=-75.0,
                z_max=-60.0,
                source="synthetic CI envelope fixture",
            ),
            segment(
                "cutter",
                role="cutter",
                radius=5.0,
                z_min=-100.0,
                z_max=-75.0,
                source="synthetic CI envelope fixture",
            ),
        ),
        "ci-synthetic-rev-1",
        tool_number=1,
        tool_id="demo-drill-6",
    )
    payload = envelope.to_native_payload()
    assert payload["schema_version"] == 1
    assert payload["tool_number"] == 1
    assert payload["tool_id"] == "demo-drill-6"
    assert payload["units"] == "mm"
    assert payload["coordinate_frame"] == "tool_gauge_plane"
    assert payload["geometry_type"] == "coaxial_cylinder_envelope"
    assert payload["accuracy_class"] == "declared_envelope_only_not_exact_component_cad"
    assert [item["role"] for item in payload["segments"]] == [
        "holder",
        "shank",
        "cutter",
    ]
    assert all(item["source"] == "synthetic CI envelope fixture" for item in payload["segments"])
    assert json.loads(json.dumps(payload)) == payload
