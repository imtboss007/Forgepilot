import pytest

from forgepilot.domain import (
    AxisAlignedEnvelope,
    AxisLimits,
    MachineProfile,
    Stock,
    WorkCoordinateSystem,
    WorkholdingSetup,
)
from forgepilot.planning import validate_workholding_setup


def machine():
    return MachineProfile(
        "Test VMC",
        "Test controller",
        AxisLimits(0, 1000),
        AxisLimits(0, 800),
        AxisLimits(-500, 0),
        12000,
        10000,
    )


def setup(fixtures=(), *, origin=(600, 300, -60), stock_origin=(-150, -100, -60)):
    return WorkholdingSetup(
        "SETUP-1",
        WorkCoordinateSystem("G54", origin),
        Stock("Aluminium 6061", 300, 200, 60),
        stock_origin,
        tuple(fixtures),
        clearance_mm=3.0,
    )


def test_identity_wcs_transforms_stock_to_machine_coordinates():
    result = validate_workholding_setup(machine(), setup())
    assert result["stock_machine_aabb_mm"] == {
        "minimum": [450.0, 200.0, -120.0],
        "maximum": [750.0, 400.0, -60.0],
    }


def test_fixture_keepouts_clear_of_stock_and_inside_travel_still_need_review():
    fixtures = (
        AxisAlignedEnvelope("left_clamp", (400, 180, -140), (444, 420, -100)),
        AxisAlignedEnvelope("right_clamp", (756, 180, -140), (800, 420, -100)),
    )
    result = validate_workholding_setup(machine(), setup(fixtures))
    assert result["status"] == "review_required"
    assert result["checks"][2]["result"] == "no_aabb_overlap"
    assert result["requires_engineer_review"] is True
    assert result["collision_certificate"] is False


def test_fixture_overlap_with_stock_clearance_zone_blocks_setup():
    fixture = AxisAlignedEnvelope("clamp", (740, 250, -110), (790, 350, -80))
    result = validate_workholding_setup(machine(), setup((fixture,)))
    assert result["status"] == "blocked_for_review"
    assert result["checks"][2]["result"] == "potential_overlap"


def test_stock_outside_machine_travel_blocks_setup():
    result = validate_workholding_setup(
        machine(), setup(origin=(900, 300, -60))
    )
    assert result["status"] == "blocked_for_review"
    assert result["checks"][0]["result"] == "failed"


def test_wcs_rejects_non_orthonormal_or_left_handed_rotation():
    with pytest.raises(ValueError, match="orthonormal"):
        WorkCoordinateSystem(
            "G54",
            (0, 0, 0),
            ((1, 0, 0), (0, 2, 0), (0, 0, 1)),
        )
    with pytest.raises(ValueError, match="right-handed"):
        WorkCoordinateSystem(
            "G54",
            (0, 0, 0),
            ((-1, 0, 0), (0, 1, 0), (0, 0, 1)),
        )


def test_fixture_envelope_requires_positive_extent():
    with pytest.raises(ValueError, match="less than maximum"):
        AxisAlignedEnvelope("bad", (0, 0, 0), (0, 10, 10))


def test_empty_fixture_data_is_not_reported_as_clearance_verified():
    result = validate_workholding_setup(machine(), setup())
    assert result["checks"][1]["result"] == "not_supplied"
    assert result["checks"][2]["result"] == "not_supplied"
    assert result["status"] == "review_required"
