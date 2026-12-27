"""Conservative tool candidate selection for explicitly recognized 3-axis features.

This module does not recognize CAD geometry, calculate cutting parameters, generate
toolpaths, or certify machining safety. It ranks compatible tool assemblies for
engineer review using only the dimensions and limits supplied by the caller.
"""
from __future__ import annotations

import re
from collections.abc import Iterable
from dataclasses import dataclass
from enum import StrEnum

from forgepilot.domain import CuttingTool, Feature, FeatureKind, MachineProfile, ToolAssembly


class SelectionStatus(StrEnum):
    CANDIDATE_SELECTED = "candidate_selected"
    NO_COMPATIBLE_TOOL = "no_compatible_tool"
    MANUAL_REVIEW = "manual_review"


@dataclass(frozen=True)
class ToolSelection:
    feature_id: str
    status: SelectionStatus
    selected: ToolAssembly | None
    alternatives: tuple[ToolAssembly, ...]
    reasons: tuple[str, ...]
    spindle_ceiling_rpm: int | None = None
    feed_ceiling_mm_min: float | None = None
    requires_engineer_review: bool = True


def _normalise_tool_type(value: str) -> str:
    return re.sub(r"[^a-z0-9]+", "_", value.strip().lower()).strip("_")


def _family_for_feature(kind: FeatureKind) -> frozenset[str] | None:
    if kind in {FeatureKind.THROUGH_HOLE, FeatureKind.BLIND_HOLE}:
        return frozenset({"drill", "twist_drill", "drilling"})
    if kind in {FeatureKind.SLOT, FeatureKind.POCKET, FeatureKind.OUTER_PROFILE}:
        return frozenset({"end_mill", "endmill", "flat_end_mill"})
    return None


def _required_dimensions_present(feature: Feature) -> bool:
    if feature.kind in {FeatureKind.THROUGH_HOLE, FeatureKind.BLIND_HOLE}:
        return feature.diameter_mm is not None and feature.depth_mm is not None
    if feature.kind in {FeatureKind.SLOT, FeatureKind.POCKET}:
        return feature.width_mm is not None and feature.depth_mm is not None
    if feature.kind == FeatureKind.OUTER_PROFILE:
        return feature.depth_mm is not None
    return False


def _tool_fits(feature: Feature, tool: CuttingTool) -> bool:
    family = _family_for_feature(feature.kind)
    if family is None or _normalise_tool_type(tool.tool_type) not in family:
        return False

    if feature.depth_mm is None or tool.flute_length_mm < feature.depth_mm:
        return False

    if feature.kind in {FeatureKind.THROUGH_HOLE, FeatureKind.BLIND_HOLE}:
        # Do not infer drilling allowance or use an undersize/oversize drill.
        return abs(tool.diameter_mm - (feature.diameter_mm or 0.0)) <= 0.01

    if feature.kind in {FeatureKind.SLOT, FeatureKind.POCKET}:
        return feature.width_mm is not None and tool.diameter_mm <= feature.width_mm

    return feature.kind == FeatureKind.OUTER_PROFILE


def select_tool_for_feature(
    feature: Feature,
    tool_assemblies: Iterable[ToolAssembly],
    machine: MachineProfile,
    *,
    material: str,
) -> ToolSelection:
    """Rank candidate assemblies for a supplied feature; always require human review.

    Empty material-compatibility metadata is not treated as proof of compatibility.
    The returned spindle/feed values are hard ceilings, not recommended cutting data.
    """
    if machine.supported_axes < 3:
        return ToolSelection(
            feature.identifier,
            SelectionStatus.MANUAL_REVIEW,
            None,
            (),
            ("The initial planner requires a machine with at least 3 supported axes.",),
        )

    if not material.strip():
        raise ValueError("Workpiece material is required for tool selection")

    family = _family_for_feature(feature.kind)
    if family is None or not _required_dimensions_present(feature):
        return ToolSelection(
            feature.identifier,
            SelectionStatus.MANUAL_REVIEW,
            None,
            (),
            (
                "Feature type or required dimensions are not supported by this selector.",
                "Add the missing geometry/process detail or select the tool manually.",
            ),
        )

    compatible: list[ToolAssembly] = []
    for assembly in tool_assemblies:
        tool = assembly.tool
        if not _tool_fits(feature, tool):
            continue
        if tool.material_compatibility and material.casefold() not in {
            entry.casefold() for entry in tool.material_compatibility
        }:
            continue
        compatible.append(assembly)

    if not compatible:
        return ToolSelection(
            feature.identifier,
            SelectionStatus.NO_COMPATIBLE_TOOL,
            None,
            (),
            (
                (
                    (
                        "No supplied tool assembly satisfies the feature family, geometry, reach "
                        + "and declared material compatibility constraints."
                    )
                ),
                "Do not substitute a tool by guesswork; review the feature and tool library.",
            ),
        )

    if feature.kind in {FeatureKind.THROUGH_HOLE, FeatureKind.BLIND_HOLE}:
        compatible.sort(
            key=lambda item: abs(item.tool.diameter_mm - (feature.diameter_mm or 0.0))
        )
    else:
        # Prefer the largest cutter that remains within the supplied feature width.
        compatible.sort(key=lambda item: item.tool.diameter_mm, reverse=True)

    selected = compatible[0]
    tool = selected.tool
    reasons = [
        "Tool family and supplied feature dimensions match the supported selection rules.",
        "Flute length meets the supplied feature depth.",
        "Returned spindle/feed values are upper limits only, not cutting recommendations.",
        "Engineer review, holder/fixture clearance checks, toolpath simulation and prove-out remain mandatory.",
    ]
    if not tool.material_compatibility:
        reasons.append(
            "Tool material compatibility is unspecified; verify substrate, coating and workpiece."
        )

    return ToolSelection(
        feature.identifier,
        SelectionStatus.CANDIDATE_SELECTED,
        selected,
        tuple(compatible[1:]),
        tuple(reasons),
        spindle_ceiling_rpm=min(
            machine.max_spindle_rpm, tool.max_rpm, selected.holder_max_rpm
        ),
        feed_ceiling_mm_min=min(machine.max_feed_mm_min, tool.max_feed_mm_min),
    )
