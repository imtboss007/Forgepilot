"""Command-line review planner for a manually confirmed VMC job JSON file."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

from forgepilot.domain import (
    AxisAlignedEnvelope,
    AxisLimits,
    CuttingTool,
    Feature,
    FeatureKind,
    MachineProfile,
    Stock,
    ToolAssembly,
    WorkCoordinateSystem,
    WorkholdingSetup,
)
from forgepilot.planning import select_tool_for_feature, validate_workholding_setup


def _axis_limits(value: list[float], axis: str) -> AxisLimits:
    if not isinstance(value, list) or len(value) != 2:
        raise ValueError(f"machine.{axis}_limits_mm must be [minimum, maximum]")
    return AxisLimits(float(value[0]), float(value[1]))


def _load_request(data: dict[str, Any]) -> tuple[MachineProfile, str, list[Feature], list[ToolAssembly]]:
    machine_data = data["machine"]
    machine = MachineProfile(
        name=str(machine_data["name"]),
        controller=str(machine_data["controller"]),
        x=_axis_limits(machine_data["x_limits_mm"], "x"),
        y=_axis_limits(machine_data["y_limits_mm"], "y"),
        z=_axis_limits(machine_data["z_limits_mm"], "z"),
        max_spindle_rpm=int(machine_data["max_spindle_rpm"]),
        max_feed_mm_min=float(machine_data["max_feed_mm_min"]),
        supported_axes=int(machine_data.get("supported_axes", 3)),
    )

    material = str(data["material"])
    features = [
        Feature(
            kind=FeatureKind(item["kind"]),
            identifier=str(item["identifier"]),
            confidence=_optional_float(item, "confidence"),
            source=str(item["source"]),
            diameter_mm=_optional_float(item, "diameter_mm"),
            width_mm=_optional_float(item, "width_mm"),
            depth_mm=_optional_float(item, "depth_mm"),
            tolerance_mm=_optional_float(item, "tolerance_mm"),
            requires_review=bool(item.get("requires_review", True)),
        )
        for item in data.get("features", [])
    ]

    assemblies: list[ToolAssembly] = []
    for item in data["tool_assemblies"]:
        tool_data = item["tool"]
        tool = CuttingTool(
            tool_number=int(tool_data["tool_number"]),
            name=str(tool_data["name"]),
            tool_type=str(tool_data["tool_type"]),
            diameter_mm=float(tool_data["diameter_mm"]),
            flute_length_mm=float(tool_data["flute_length_mm"]),
            overall_length_mm=float(tool_data["overall_length_mm"]),
            max_rpm=int(tool_data["max_rpm"]),
            max_feed_mm_min=float(tool_data["max_feed_mm_min"]),
            material_compatibility=tuple(tool_data.get("material_compatibility", [])),
        )
        assemblies.append(
            ToolAssembly(
                tool=tool,
                holder_name=str(item["holder_name"]),
                gauge_length_mm=float(item["gauge_length_mm"]),
                holder_max_rpm=int(item["holder_max_rpm"]),
            )
        )
    return machine, material, features, assemblies


def _optional_float(data: dict[str, Any], key: str) -> float | None:
    value = data.get(key)
    return None if value is None else float(value)

def _vector3(value: Any, label: str) -> tuple[float, float, float]:
    if not isinstance(value, (list, tuple)) or len(value) != 3:
        raise ValueError(f"{label} must contain exactly three numbers")
    return (float(value[0]), float(value[1]), float(value[2]))


def _rotation3(value: Any) -> tuple[tuple[float, float, float], ...]:
    if not isinstance(value, (list, tuple)) or len(value) != 3:
        raise ValueError("workholding.wcs.rotation_work_to_machine must be a 3x3 matrix")
    return tuple(_vector3(row, "WCS rotation row") for row in value)


def _load_workholding(data: dict[str, Any], default_material: str) -> WorkholdingSetup | None:
    raw = data.get("workholding")
    if raw is None:
        return None
    if not isinstance(raw, dict):
        raise TypeError("workholding must be a JSON object")

    stock_data = raw["stock"]
    stock = Stock(
        material=str(stock_data.get("material", default_material)),
        x_mm=float(stock_data["x_mm"]),
        y_mm=float(stock_data["y_mm"]),
        z_mm=float(stock_data["z_mm"]),
        allowance_mm=float(stock_data.get("allowance_mm", 0.0)),
    )
    wcs_data = raw["wcs"]
    wcs = WorkCoordinateSystem(
        name=str(wcs_data["name"]),
        origin_machine_mm=_vector3(wcs_data["origin_machine_mm"], "WCS origin"),
        rotation_work_to_machine=_rotation3(wcs_data.get(
            "rotation_work_to_machine",
            [[1, 0, 0], [0, 1, 0], [0, 0, 1]],
        )),
    )
    fixture_items = raw.get("fixture_keepouts", [])
    if not isinstance(fixture_items, list):
        raise TypeError("workholding.fixture_keepouts must be a JSON array")
    fixtures = tuple(
        AxisAlignedEnvelope(
            name=str(item["name"]),
            minimum_machine_mm=_vector3(
                item["minimum_machine_mm"], "Fixture minimum"
            ),
            maximum_machine_mm=_vector3(
                item["maximum_machine_mm"], "Fixture maximum"
            ),
        )
        for item in fixture_items
    )
    return WorkholdingSetup(
        setup_id=str(raw["setup_id"]),
        wcs=wcs,
        stock=stock,
        stock_origin_wcs_mm=_vector3(
            raw["stock_origin_wcs_mm"], "Stock origin in WCS"
        ),
        fixture_keepouts=fixtures,
        clearance_mm=float(raw.get("clearance_mm", 0.0)),
    )



def _features_from_native_report(report: dict[str, Any]) -> list[Feature]:
    """Convert native recognition evidence without inventing confidence or dimensions."""
    if report.get("status") != "ok":
        raise ValueError("Native recognition report status must be 'ok'")

    source_file = str(report.get("input", "STEP model"))
    features: list[Feature] = []

    def add_feature(
        *,
        kind: FeatureKind,
        identifier: str,
        provenance: str,
        diameter_mm: float | None = None,
        width_mm: float | None = None,
        depth_mm: float | None = None,
    ) -> None:
        features.append(
            Feature(
                kind=kind,
                identifier=identifier,
                confidence=None,
                source=f"OpenAutoPath recognition of {source_file}: {provenance}",
                diameter_mm=diameter_mm,
                width_mm=width_mm,
                depth_mm=depth_mm,
                requires_review=True,
            )
        )

    for index, hole in enumerate(report.get("hole_geometry", []), start=1):
        raw_kind = str(hole.get("kind", "unknown"))
        kind = {
            "countersink_hole": FeatureKind.COUNTERSINK,
        }.get(raw_kind)
        if kind is None:
            try:
                kind = FeatureKind(raw_kind)
            except ValueError:
                kind = FeatureKind.UNKNOWN

        face_ids = hole.get("source_face_ids", [])
        provenance = (
            f"hole geometry; source faces {', '.join(map(str, face_ids))}"
            if face_ids
            else "hole geometry; source faces not supplied"
        )
        add_feature(
            kind=kind,
            identifier=f"STEP-H-{index:03d}",
            provenance=provenance,
            diameter_mm=_optional_float(hole, "diameter_mm"),
            depth_mm=_optional_float(hole, "depth_mm"),
        )

    for index, traced in enumerate(report.get("three_axis_features", []), start=1):
        raw_kind = str(traced.get("kind", "unknown"))
        kind = (
            FeatureKind.SLOT if raw_kind == "blind_slot"
            else FeatureKind.POCKET if raw_kind == "blind_pocket"
            else FeatureKind.UNKNOWN
        )
        faces = traced.get("face_ids", [])
        axis = str(traced.get("axis", "unspecified"))
        root = str(traced.get("root_face_id", "unspecified"))
        add_feature(
            kind=kind,
            identifier=f"STEP-3AX-{index:03d}",
            provenance=(
                f"three-axis {raw_kind} topology trace; axis {axis}; root face {root}; "
                f"faces {', '.join(map(str, faces))}. Width/depth are not measured."
            ),
        )

    for index, profile in enumerate(report.get("outer_profile_features", []), start=1):
        axis = str(profile.get("axis", "unspecified"))
        root = str(profile.get("root_face_id", "unspecified"))
        faces = profile.get("machining_face_ids", [])
        add_feature(
            kind=FeatureKind.OUTER_PROFILE,
            identifier=f"STEP-PROFILE-{index:03d}",
            provenance=(
                f"three-axis outer-profile trace; axis {axis}; root face {root}; "
                f"machining faces {', '.join(map(str, faces))}. Profile depth is not measured."
            ),
        )

    return features

def build_review_report(
    data: dict[str, Any],
    native_recognition: dict[str, Any] | None = None,
) -> dict[str, Any]:
    """Build a review-only tool report from confirmed and/or native features."""
    machine, material, features, assemblies = _load_request(data)
    workholding = _load_workholding(data, material)
    workholding_validation = (
        validate_workholding_setup(machine, workholding)
        if workholding is not None
        else None
    )
    if native_recognition is not None:
        features.extend(_features_from_native_report(native_recognition))
    results = []
    for feature in features:
        selection = select_tool_for_feature(
            feature, assemblies, machine, material=material
        )
        selected = selection.selected
        results.append(
            {
                "feature_id": selection.feature_id,
                "feature_kind": feature.kind.value,
                "source": feature.source,
                "recognition_confidence": feature.confidence,
                "status": selection.status.value,
                "requires_engineer_review": selection.requires_engineer_review,
                "selected_tool": (
                    {
                        "tool_number": selected.tool.tool_number,
                        "name": selected.tool.name,
                        "tool_type": selected.tool.tool_type,
                        "diameter_mm": selected.tool.diameter_mm,
                        "holder_name": selected.holder_name,
                        "gauge_length_mm": selected.gauge_length_mm,
                    }
                    if selected
                    else None
                ),
                "alternative_tool_numbers": [
                    assembly.tool.tool_number for assembly in selection.alternatives
                ],
                "spindle_ceiling_rpm": selection.spindle_ceiling_rpm,
                "feed_ceiling_mm_min": selection.feed_ceiling_mm_min,
                "reasons": list(selection.reasons),
            }
        )

    return {
        "product": "ForgePilot",
        "report_type": "review_only_tool_selection",
        "machine": machine.name,
        "controller": machine.controller,
        "material": material,
        "features": results,
        "workholding_validation": workholding_validation,
        "recognition_evidence": (
            {
                "source_step": native_recognition.get("input"),
                "three_axis_scan_ok": native_recognition.get("three_axis_ok"),
                "three_axis_scan_error": native_recognition.get("three_axis_error"),
                "hole_geometry": native_recognition.get("hole_geometry", []),
                "three_axis_features": native_recognition.get("three_axis_features", []),
                "outer_profile_features": native_recognition.get(
                    "outer_profile_features", []
                ),
            }
            if native_recognition is not None
            else None
        ),
        "safety_notice": (
            "This report does not contain toolpaths or NC code. It is not a safety "
            "certificate. Verify geometry, datums, stock, fixtures, holder clearance, "
            "cutting data and the target controller using qualified review and simulation."
        ),
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="forgepilot-plan",
        description="Create a review-only VMC tool candidate report from confirmed job data.",
    )
    parser.add_argument("job_json", type=Path, help="Path to the ForgePilot job JSON file")
    parser.add_argument("-o", "--output", type=Path, help="Write report JSON to this path")
    parser.add_argument(
        "-r",
        "--recognition-report",
        type=Path,
        help="Optional JSON output from forgepilot-step-recognize",
    )
    args = parser.parse_args(argv)

    try:
        request = json.loads(args.job_json.read_text(encoding="utf-8"))
        if not isinstance(request, dict):
            raise TypeError("Job JSON root must be an object")
        native_recognition = None
        if args.recognition_report:
            recognition_path = args.recognition_report
            if not recognition_path.is_absolute():
                recognition_path = args.job_json.parent / recognition_path
            native_recognition = json.loads(
                recognition_path.read_text(encoding="utf-8")
            )
            if not isinstance(native_recognition, dict):
                raise TypeError("Native recognition report root must be an object")
        report = build_review_report(request, native_recognition)
        rendered = json.dumps(report, indent=2) + "\n"
        if args.output:
            args.output.write_text(rendered, encoding="utf-8")
        else:
            sys.stdout.write(rendered)
    except (OSError, json.JSONDecodeError, KeyError, TypeError, ValueError) as error:
        parser.error(str(error))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
