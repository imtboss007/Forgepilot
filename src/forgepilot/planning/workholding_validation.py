"""Conservative setup checks; this is not a full 3D collision engine."""
from __future__ import annotations

from typing import Any

from forgepilot.domain import AxisAlignedEnvelope, MachineProfile, WorkholdingSetup


def _within_machine(
    envelope: AxisAlignedEnvelope, machine: MachineProfile
) -> tuple[bool, list[str]]:
    limits = (machine.x, machine.y, machine.z)
    labels = ("X", "Y", "Z")
    failures = []
    for axis, label, limit in zip(range(3), labels, limits):
        low = envelope.minimum_machine_mm[axis]
        high = envelope.maximum_machine_mm[axis]
        if low < limit.minimum_mm or high > limit.maximum_mm:
            failures.append(
                f"{envelope.name} {label} range [{low:g}, {high:g}] mm is outside "
                f"machine travel [{limit.minimum_mm:g}, {limit.maximum_mm:g}] mm"
            )
    return not failures, failures


def _overlap(
    first_min: tuple[float, float, float],
    first_max: tuple[float, float, float],
    second_min: tuple[float, float, float],
    second_max: tuple[float, float, float],
) -> bool:
    return all(
        first_min[axis] < second_max[axis]
        and first_max[axis] > second_min[axis]
        for axis in range(3)
    )


def validate_workholding_setup(
    machine: MachineProfile, setup: WorkholdingSetup
) -> dict[str, Any]:
    """Check travel and conservative AABB clearances, retaining human review."""
    stock_box = setup.stock_machine_aabb()
    stock_in_travel, stock_travel_errors = _within_machine(stock_box, machine)

    fixture_travel_errors: list[str] = []
    for fixture in setup.fixture_keepouts:
        _, errors = _within_machine(fixture, machine)
        fixture_travel_errors.extend(errors)

    expanded_stock_min = tuple(
        stock_box.minimum_machine_mm[i] - setup.clearance_mm for i in range(3)
    )
    expanded_stock_max = tuple(
        stock_box.maximum_machine_mm[i] + setup.clearance_mm for i in range(3)
    )
    stock_fixture_overlaps = [
        fixture.name
        for fixture in setup.fixture_keepouts
        if _overlap(
            fixture.minimum_machine_mm,
            fixture.maximum_machine_mm,
            expanded_stock_min,  # type: ignore[arg-type]
            expanded_stock_max,  # type: ignore[arg-type]
        )
    ]

    fixture_pair_overlaps = []
    for index, first in enumerate(setup.fixture_keepouts):
        for second in setup.fixture_keepouts[index + 1:]:
            if _overlap(
                first.minimum_machine_mm,
                first.maximum_machine_mm,
                second.minimum_machine_mm,
                second.maximum_machine_mm,
            ):
                fixture_pair_overlaps.append([first.name, second.name])

    checks = [
        {
            "id": "stock_within_machine_travel",
            "result": "passed" if stock_in_travel else "failed",
            "details": stock_travel_errors or ["Transformed stock AABB is inside declared axis travel."],
        },
        {
            "id": "fixture_keepouts_within_machine_travel",
            "result": (
                "not_supplied" if not setup.fixture_keepouts
                else "failed" if fixture_travel_errors
                else "passed"
            ),
            "details": fixture_travel_errors or (
                ["No fixture keep-out envelopes were supplied."]
                if not setup.fixture_keepouts
                else ["All supplied fixture keep-out AABBs are inside declared axis travel."]
            ),
        },
        {
            "id": "fixture_keepout_vs_stock_aabb",
            "result": (
                "not_supplied" if not setup.fixture_keepouts
                else "potential_overlap" if stock_fixture_overlaps
                else "no_aabb_overlap"
            ),
            "details": (
                [f"Potential AABB overlap with stock clearance zone: {name}." for name in stock_fixture_overlaps]
                if stock_fixture_overlaps
                else ["No overlap found between supplied fixture AABBs and the expanded stock AABB."]
                if setup.fixture_keepouts
                else ["No fixture keep-out envelopes were supplied."]
            ),
        },
        {
            "id": "fixture_keepout_pair_overlap",
            "result": (
                "not_supplied" if len(setup.fixture_keepouts) < 2
                else "potential_overlap" if fixture_pair_overlaps
                else "no_aabb_overlap"
            ),
            "details": (
                [f"Potential AABB overlap between {pair[0]} and {pair[1]}." for pair in fixture_pair_overlaps]
                if fixture_pair_overlaps
                else ["No pairwise AABB overlap found between fixture keep-outs."]
                if len(setup.fixture_keepouts) >= 2
                else ["Fewer than two fixture keep-out envelopes were supplied."]
            ),
        },
    ]

    blocking = (
        not stock_in_travel
        or bool(fixture_travel_errors)
        or bool(stock_fixture_overlaps)
        or bool(fixture_pair_overlaps)
    )
    return {
        "setup_id": setup.setup_id,
        "status": "blocked_for_review" if blocking else "review_required",
        "wcs": {
            "name": setup.wcs.name,
            "origin_machine_mm": list(setup.wcs.origin_machine_mm),
            "rotation_work_to_machine": [
                list(row) for row in setup.wcs.rotation_work_to_machine
            ],
        },
        "stock_machine_aabb_mm": {
            "minimum": list(stock_box.minimum_machine_mm),
            "maximum": list(stock_box.maximum_machine_mm),
        },
        "fixture_keepouts": [
            {
                "name": fixture.name,
                "minimum_machine_mm": list(fixture.minimum_machine_mm),
                "maximum_machine_mm": list(fixture.maximum_machine_mm),
            }
            for fixture in setup.fixture_keepouts
        ],
        "clearance_mm": setup.clearance_mm,
        "checks": checks,
        "requires_engineer_review": True,
        "collision_certificate": False,
        "limitations": [
            "Fixture and stock checks use axis-aligned bounding boxes only.",
            "A rotated stock model is reduced to a conservative machine-coordinate AABB.",
            "No exact solid intersection, toolpath sweep, cutter, shank, holder, spindle, clamp motion or machine-body collision is computed.",
            "A clear AABB result is not proof of collision-free machining; validate the actual CAD setup in a qualified CAM simulation and prove-out.",
        ],
    }
