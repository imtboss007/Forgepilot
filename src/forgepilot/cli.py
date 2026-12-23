"""Command-line review planner for a manually confirmed VMC job JSON file."""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

from forgepilot.domain import (
    AxisLimits,
    CuttingTool,
    Feature,
    FeatureKind,
    MachineProfile,
    ToolAssembly,
)
from forgepilot.planning import select_tool_for_feature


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
            confidence=float(item["confidence"]),
            source=str(item["source"]),
            diameter_mm=_optional_float(item, "diameter_mm"),
            width_mm=_optional_float(item, "width_mm"),
            depth_mm=_optional_float(item, "depth_mm"),
            tolerance_mm=_optional_float(item, "tolerance_mm"),
            requires_review=bool(item.get("requires_review", True)),
        )
        for item in data["features"]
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


def build_review_report(data: dict[str, Any]) -> dict[str, Any]:
    """Build a review-only tool selection report from a validated job request."""
    machine, material, features, assemblies = _load_request(data)
    results = []
    for feature in features:
        selection = select_tool_for_feature(
            feature, assemblies, machine, material=material
        )
        selected = selection.selected
        results.append(
            {
                "feature_id": selection.feature_id,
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
    args = parser.parse_args(argv)

    try:
        request = json.loads(args.job_json.read_text(encoding="utf-8"))
        if not isinstance(request, dict):
            raise ValueError("Job JSON root must be an object")
        report = build_review_report(request)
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
