"""Convert pinned OpenAutoPath hole-preview moves to machine-frame gauge-plane poses.

The adapter requires declared STEP model-world preview coordinates, a measured
tool envelope matched by tool number and id, and an operator-supplied rigid
STEP-world-to-machine transform. It rejects discontinuous move sequences
instead of inventing connecting segments or datums.
"""
from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
from typing import Any


def _finite_number(value: Any, label: str) -> float:
    if isinstance(value, bool):
        raise TypeError(f"{label} must be a finite number")
    try:
        result = float(value)
    except (TypeError, ValueError) as error:
        raise ValueError(f"{label} must be a finite number") from error
    if not math.isfinite(result):
        raise ValueError(f"{label} must be finite")
    return result


def _vector3(value: Any, label: str) -> tuple[float, float, float]:
    if not isinstance(value, (list, tuple)) or len(value) != 3:
        raise ValueError(f"{label} must contain exactly three coordinates")
    return tuple(_finite_number(item, label) for item in value)  # type: ignore[return-value]


def _dot(a: tuple[float, float, float], b: tuple[float, float, float]) -> float:
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def _cross(a: tuple[float, float, float], b: tuple[float, float, float]) -> tuple[float, float, float]:
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def _normalize(value: tuple[float, float, float], label: str) -> tuple[float, float, float]:
    length = math.sqrt(_dot(value, value))
    if not math.isfinite(length) or length <= 1.0e-10:
        raise ValueError(f"{label} has zero or invalid magnitude")
    return (value[0] / length, value[1] / length, value[2] / length)


def read_rigid_transform_csv(path: Path) -> tuple[
    tuple[tuple[float, float, float], ...], tuple[float, float, float]
]:
    """Read a right-handed orthonormal 3x4 STEP-world-to-machine transform."""
    try:
        raw = path.read_text(encoding="utf-8")
    except OSError as error:
        raise ValueError(f"Cannot read transform file {path}: {error}") from error
    tokens = raw.replace(",", " ").replace(";", " ").split()
    values = [_finite_number(token, "transform value") for token in tokens]
    if len(values) != 12:
        raise ValueError(f"Transform CSV must contain exactly 12 numbers; found {len(values)}")
    rotation = (
        (values[0], values[1], values[2]),
        (values[4], values[5], values[6]),
        (values[8], values[9], values[10]),
    )
    translation = (values[3], values[7], values[11])
    for row_index in range(3):
        for other_index in range(3):
            dot = _dot(rotation[row_index], rotation[other_index])
            expected = 1.0 if row_index == other_index else 0.0
            if abs(dot - expected) > 1.0e-6:
                raise ValueError("Transform rotation must be orthonormal; scale/shear is not allowed")
    determinant = (
        rotation[0][0] * (rotation[1][1] * rotation[2][2] - rotation[1][2] * rotation[2][1])
        - rotation[0][1] * (rotation[1][0] * rotation[2][2] - rotation[1][2] * rotation[2][0])
        + rotation[0][2] * (rotation[1][0] * rotation[2][1] - rotation[1][1] * rotation[2][0])
    )
    if abs(determinant - 1.0) > 1.0e-6:
        raise ValueError("Transform rotation must be right-handed with determinant +1")
    return rotation, translation


def _rotate(
    rotation: tuple[tuple[float, float, float], ...],
    value: tuple[float, float, float],
) -> tuple[float, float, float]:
    return tuple(_dot(row, value) for row in rotation)  # type: ignore[return-value]


def _transform_point(
    rotation: tuple[tuple[float, float, float], ...],
    translation: tuple[float, float, float],
    value: tuple[float, float, float],
) -> tuple[float, float, float]:
    rotated = _rotate(rotation, value)
    return tuple(rotated[index] + translation[index] for index in range(3))  # type: ignore[return-value]


def _tool_rotation_from_outward_axis(outward_axis: tuple[float, float, float]) -> list[float]:
    """Return row-major local-tool-to-machine rotation with local +Z outward."""
    z_axis = _normalize(outward_axis, "outward tool axis")
    reference = (1.0, 0.0, 0.0) if abs(z_axis[0]) < 0.9 else (0.0, 1.0, 0.0)
    projection = _dot(reference, z_axis)
    x_axis = _normalize(
        (
            reference[0] - projection * z_axis[0],
            reference[1] - projection * z_axis[1],
            reference[2] - projection * z_axis[2],
        ),
        "tool local X axis",
    )
    y_axis = _normalize(_cross(z_axis, x_axis), "tool local Y axis")
    # Columns are tool-local basis vectors expressed in machine coordinates.
    return [
        x_axis[0], y_axis[0], z_axis[0],
        x_axis[1], y_axis[1], z_axis[1],
        x_axis[2], y_axis[2], z_axis[2],
    ]


def _read_json(path: Path, label: str) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise ValueError(f"Cannot read {label} JSON {path}: {error}") from error
    if not isinstance(value, dict):
        raise TypeError(f"{label} JSON root must be an object")
    return value


def build_pose_bundle(
    preview: dict[str, Any],
    envelope: dict[str, Any],
    rotation_step_to_machine: tuple[tuple[float, float, float], ...],
    translation_step_to_machine: tuple[float, float, float],
    transform_source: str,
) -> dict[str, Any]:
    """Build an explicit multi-operation machine-frame gauge-plane pose bundle."""
    if preview.get("status") != "preview_generated":
        raise ValueError("Hole preview status must be 'preview_generated'")
    if preview.get("nc_generated") is not False:
        raise ValueError("Only a neutral preview with nc_generated=false is accepted")
    if preview.get("coordinate_frame") != "step_model_world":
        raise ValueError("Hole preview does not declare step_model_world coordinates")
    if preview.get("path_point_reference") != "cutter_end_reference_point":
        raise ValueError("Hole preview does not declare the supported cutter-end reference point")
    if envelope.get("schema_version") != 1 or envelope.get("units") != "mm":
        raise ValueError("Tool envelope must use schema_version 1 and millimetres")
    if envelope.get("coordinate_frame") != "tool_gauge_plane":
        raise ValueError("Tool envelope must use the tool_gauge_plane frame")
    if envelope.get("coordinate_convention") != "gauge_plane_origin_negative_z_toward_workpiece":
        raise ValueError("Unsupported tool-envelope coordinate convention")

    tool_number = envelope.get("tool_number")
    tool_id = envelope.get("tool_id")
    if isinstance(tool_number, bool) or not isinstance(tool_number, int) or tool_number < 1:
        raise ValueError("Tool envelope must declare a positive tool_number")
    if not isinstance(tool_id, str) or not tool_id.strip():
        raise ValueError("Tool envelope must declare a non-empty tool_id")

    segments = envelope.get("segments")
    if not isinstance(segments, list):
        raise TypeError("Tool envelope segments must be an array")
    cutter_tip_positions = [
        _finite_number(item.get("z_min_mm"), "cutter z_min_mm")
        for item in segments
        if isinstance(item, dict) and item.get("role") == "cutter"
    ]
    if not cutter_tip_positions:
        raise ValueError("Tool envelope must include a measured cutter component")
    cutter_tip_z_mm = min(cutter_tip_positions)
    cutter_diameter_mm = 2.0 * max(
        _finite_number(item.get("radius_mm"), "cutter radius_mm")
        for item in segments
        if isinstance(item, dict) and item.get("role") == "cutter"
    )
    if cutter_tip_z_mm >= 0:
        raise ValueError("Cutter-end reference must lie below the gauge plane")

    operations = preview.get("operations")
    if not isinstance(operations, list):
        raise TypeError("Hole preview operations must be an array")

    paths: list[dict[str, Any]] = []
    excluded: list[dict[str, Any]] = []
    for index, operation in enumerate(operations):
        if not isinstance(operation, dict):
            raise TypeError(f"Operation {index} must be a JSON object")
        operation_tool_number = operation.get("tool_number")
        operation_tool_id = operation.get("tool_id")
        if operation_tool_number != tool_number or operation_tool_id != tool_id:
            excluded.append({
                "operation_id": operation.get("operation_id", f"operation-{index + 1}"),
                "tool_number": operation_tool_number,
                "tool_id": operation_tool_id,
                "reason": "tool identity does not match the supplied measured envelope",
            })
            continue

        operation_id = operation.get("operation_id")
        if not isinstance(operation_id, str) or not operation_id.strip():
            raise ValueError(f"Matched operation {index} has no operation_id")
        entry = _vector3(operation.get("entry_mm"), f"{operation_id}.entry_mm")
        bottom = _vector3(operation.get("bottom_mm"), f"{operation_id}.bottom_mm")
        inward = _normalize(
            (bottom[0] - entry[0], bottom[1] - entry[1], bottom[2] - entry[2]),
            f"{operation_id} entry-to-bottom axis",
        )
        operation_tool_diameter = _finite_number(
            operation.get("tool_diameter_mm"), f"{operation_id}.tool_diameter_mm"
        )
        diameter_tolerance = max(1.0e-3, operation_tool_diameter * 1.0e-4)
        if abs(operation_tool_diameter - cutter_diameter_mm) > diameter_tolerance:
            raise ValueError(
                f"{operation_id} tool diameter {operation_tool_diameter:g} mm does not "
                f"match measured cutter envelope diameter {cutter_diameter_mm:g} mm"
            )
        axis_metadata = _normalize(
            _vector3(
                operation.get("tool_axis_inward_step_world"),
                f"{operation_id}.tool_axis_inward_step_world",
            ),
            f"{operation_id} tool axis metadata",
        )
        if math.sqrt(sum((axis_metadata[i] - inward[i]) ** 2 for i in range(3))) > 1.0e-6:
            raise ValueError(f"{operation_id} axis metadata does not match entry_mm to bottom_mm")

        outward_step = (-inward[0], -inward[1], -inward[2])
        outward_machine = _normalize(
            _rotate(rotation_step_to_machine, outward_step),
            f"{operation_id} transformed tool axis",
        )
        tool_rotation = _tool_rotation_from_outward_axis(outward_machine)

        moves = operation.get("moves")
        if not isinstance(moves, list) or not moves:
            raise ValueError(f"{operation_id} has no moves to sweep")
        step_reference_points: list[tuple[float, float, float]] = []
        for move_index, move in enumerate(moves):
            if not isinstance(move, dict):
                raise TypeError(f"{operation_id} move {move_index} is not an object")
            start = _vector3(move.get("from_mm"), f"{operation_id} move {move_index} from_mm")
            end = _vector3(move.get("to_mm"), f"{operation_id} move {move_index} to_mm")
            if not step_reference_points:
                step_reference_points.append(start)
            else:
                previous = step_reference_points[-1]
                gap = math.sqrt(sum((previous[i] - start[i]) ** 2 for i in range(3)))
                if gap > 1.0e-5:
                    raise ValueError(
                        f"{operation_id} move sequence is discontinuous at move {move_index}; "
                        "refusing to invent a connecting segment"
                    )
            if math.sqrt(sum((step_reference_points[-1][i] - end[i]) ** 2 for i in range(3))) > 1.0e-8:
                step_reference_points.append(end)

        gauge_plane_waypoints: list[list[float]] = []
        for step_point in step_reference_points:
            reference_machine = _transform_point(
                rotation_step_to_machine, translation_step_to_machine, step_point
            )
            gauge_machine = tuple(
                reference_machine[i] - outward_machine[i] * cutter_tip_z_mm
                for i in range(3)
            )
            gauge_plane_waypoints.append([float(value) for value in gauge_machine])

        paths.append({
            "path_id": operation_id,
            "source": f"holepaths preview operation {operation_id}",
            "coordinate_frame": "machine_frame",
            "pose_reference": "tool_gauge_plane",
            "orientation_mode": "fixed",
            "rotation_work_to_machine": tool_rotation,
            "waypoints_machine_mm": gauge_plane_waypoints,
            "tool_number": tool_number,
            "tool_id": tool_id,
            "source_hole_index": operation.get("source_hole_index"),
            "setup_index": operation.get("setup_index"),
            "setup_face": operation.get("setup_face"),
            "strategy": operation.get("strategy"),
            "source_coordinate_frame": "step_model_world",
            "source_path_point_reference": "cutter_end_reference_point",
            "cutter_tip_z_mm": cutter_tip_z_mm,
            "cutter_envelope_diameter_mm": cutter_diameter_mm,
            "gauge_plane_offset_from_cutter_end_mm": -cutter_tip_z_mm,
        })

    if not paths:
        raise ValueError(
            f"No hole operations matched tool T{tool_number} ({tool_id}); "
            "no pose bundle was written"
        )

    return {
        "product": "ForgePilot",
        "report_type": "toolpath_gauge_plane_pose_bundle",
        "status": "pose_bundle_generated_for_review",
        "schema_version": 1,
        "units": "mm",
        "source_preview_coordinate_frame": "step_model_world",
        "source_path_point_reference": "cutter_end_reference_point",
        "step_to_machine_transform_source": transform_source,
        "step_to_machine_rotation": [value for row in rotation_step_to_machine for value in row],
        "step_to_machine_translation_mm": list(translation_step_to_machine),
        "tool_number": tool_number,
        "tool_id": tool_id,
        "tool_envelope_assembly": envelope.get("assembly_name"),
        "tool_envelope_revision": envelope.get("revision"),
        "cutter_tip_z_mm": cutter_tip_z_mm,
        "cutter_envelope_diameter_mm": cutter_diameter_mm,
        "matched_operation_count": len(paths),
        "excluded_operation_count": len(excluded),
        "excluded_operations": excluded,
        "paths": paths,
        "machine_frame_alignment_supplied": True,
        "collision_certificate": False,
        "nc_generated": False,
        "safety_notice": (
            "Pose conversion only. STEP model-world coordinates were transformed using the "
            "operator-supplied rigid transform. The cutter-end reference is mapped to the "
            "declared cutter z_min relative to the tool gauge plane. Verify tool identity, "
            "tool envelope dimensions, work datum, transform direction and setup alignment. "
            "This file is not a collision certificate or NC program."
        ),
    }



def build_pocket_pose_bundle(
    preview: dict[str, Any],
    envelope: dict[str, Any],
    rotation_step_to_machine: tuple[tuple[float, float, float], ...],
    translation_step_to_machine: tuple[float, float, float],
    transform_source: str,
    tool_axis_inward_step_world: tuple[float, float, float],
) -> dict[str, Any]:
    """Convert explicitly declared slot/pocket move points to gauge-plane poses.

    Pocket preview currently does not encode its point-reference or tool axis.
    The caller must supply those semantics explicitly; this function never
    guesses them from the move geometry.
    """
    if preview.get("status") != "preview_generated":
        raise ValueError("Pocket preview status must be 'preview_generated'")
    if preview.get("nc_generated") is not False:
        raise ValueError("Only a neutral preview with nc_generated=false is accepted")
    if preview.get("coordinate_frame") != "step_model_world":
        raise ValueError("Pocket preview must explicitly declare step_model_world coordinates")
    if preview.get("path_point_reference") != "cutter_end_reference_point":
        raise ValueError("Pocket preview must explicitly declare cutter_end_reference_point semantics")
    if envelope.get("schema_version") != 1 or envelope.get("units") != "mm":
        raise ValueError("Tool envelope must use schema_version 1 and millimetres")
    if envelope.get("coordinate_frame") != "tool_gauge_plane":
        raise ValueError("Tool envelope must use the tool_gauge_plane frame")
    if envelope.get("coordinate_convention") != "gauge_plane_origin_negative_z_toward_workpiece":
        raise ValueError("Unsupported tool-envelope coordinate convention")

    tool_number = envelope.get("tool_number")
    tool_id = envelope.get("tool_id")
    if isinstance(tool_number, bool) or not isinstance(tool_number, int) or tool_number < 1:
        raise ValueError("Tool envelope must declare a positive tool_number")
    if not isinstance(tool_id, str) or not tool_id.strip():
        raise ValueError("Tool envelope must declare a non-empty tool_id")

    segments = envelope.get("segments")
    if not isinstance(segments, list):
        raise TypeError("Tool envelope segments must be an array")
    cutters = [item for item in segments if isinstance(item, dict) and item.get("role") == "cutter"]
    if not cutters:
        raise ValueError("Tool envelope must include a measured cutter component")
    cutter_tip_z_mm = min(_finite_number(item.get("z_min_mm"), "cutter z_min_mm") for item in cutters)
    cutter_diameter_mm = 2.0 * max(_finite_number(item.get("radius_mm"), "cutter radius_mm") for item in cutters)
    if cutter_tip_z_mm >= 0:
        raise ValueError("Cutter-end reference must lie below the gauge plane")

    inward = _normalize(tool_axis_inward_step_world, "operator-supplied inward tool axis")
    outward_machine = _normalize(
        _rotate(rotation_step_to_machine, (-inward[0], -inward[1], -inward[2])),
        "transformed outward tool axis",
    )
    tool_rotation = _tool_rotation_from_outward_axis(outward_machine)

    operations = preview.get("operations")
    if not isinstance(operations, list):
        raise TypeError("Pocket preview operations must be an array")
    paths: list[dict[str, Any]] = []
    excluded: list[dict[str, Any]] = []
    for index, operation in enumerate(operations):
        if not isinstance(operation, dict):
            raise TypeError(f"Operation {index} must be a JSON object")
        if operation.get("tool_number") != tool_number or operation.get("tool_id") != tool_id:
            excluded.append({
                "operation_id": operation.get("operation_id", f"operation-{index + 1}"),
                "tool_number": operation.get("tool_number"),
                "tool_id": operation.get("tool_id"),
                "reason": "tool identity does not match the supplied measured envelope",
            })
            continue
        operation_id = operation.get("operation_id")
        if not isinstance(operation_id, str) or not operation_id.strip():
            raise ValueError(f"Matched operation {index} has no operation_id")
        diameter = _finite_number(operation.get("tool_diameter_mm"), f"{operation_id}.tool_diameter_mm")
        if abs(diameter - cutter_diameter_mm) > max(1.0e-3, diameter * 1.0e-4):
            raise ValueError(f"{operation_id} tool diameter does not match measured cutter envelope")
        moves = operation.get("moves")
        if not isinstance(moves, list) or not moves:
            raise ValueError(f"{operation_id} has no moves to sweep")
        points: list[tuple[float, float, float]] = []
        move_types: list[str] = []
        for move_index, move in enumerate(moves):
            if not isinstance(move, dict):
                raise TypeError(f"{operation_id} move {move_index} is not an object")
            move_type = move.get("type")
            if move_type not in {"rapid", "plunge", "cut", "retract"}:
                raise ValueError(f"{operation_id} move {move_index} has unsupported move type")
            start = _vector3(move.get("from_mm"), f"{operation_id} move {move_index} from_mm")
            end = _vector3(move.get("to_mm"), f"{operation_id} move {move_index} to_mm")
            if not points:
                points.append(start)
            elif math.dist(points[-1], start) > 1.0e-5:
                raise ValueError(
                    f"{operation_id} move sequence is discontinuous at move {move_index}; "
                    "refusing to invent a connecting segment"
                )
            if math.dist(points[-1], end) > 1.0e-8:
                points.append(end)
            move_types.append(move_type)

        waypoints: list[list[float]] = []
        for point in points:
            machine_reference = _transform_point(
                rotation_step_to_machine, translation_step_to_machine, point
            )
            gauge = tuple(
                machine_reference[i] - outward_machine[i] * cutter_tip_z_mm
                for i in range(3)
            )
            waypoints.append([float(value) for value in gauge])
        paths.append({
            "path_id": operation_id,
            "source": f"pocketpaths preview operation {operation_id}",
            "feature_kind": operation.get("kind"),
            "coordinate_frame": "machine_frame",
            "pose_reference": "tool_gauge_plane",
            "orientation_mode": "fixed",
            "rotation_work_to_machine": tool_rotation,
            "waypoints_machine_mm": waypoints,
            "move_types": move_types,
            "tool_number": tool_number,
            "tool_id": tool_id,
            "tool_diameter_mm": diameter,
            "source_region_index": operation.get("source_region_index"),
            "floor_face_id": operation.get("floor_face_id"),
            "source_coordinate_frame": "step_model_world",
            "source_path_point_reference": "cutter_end_reference_point",
            "tool_axis_source": "operator_supplied",
            "cutter_tip_z_mm": cutter_tip_z_mm,
            "cutter_envelope_diameter_mm": cutter_diameter_mm,
        })
    if not paths:
        raise ValueError(f"No pocket operations matched tool T{tool_number} ({tool_id})")
    return {
        "product": "ForgePilot",
        "report_type": "slot_pocket_gauge_plane_pose_bundle",
        "status": "pose_bundle_generated_for_review",
        "schema_version": 1,
        "units": "mm",
        "source_preview_coordinate_frame": "step_model_world",
        "source_path_point_reference": "cutter_end_reference_point",
        "tool_axis_source": "operator_supplied",
        "step_to_machine_transform_source": transform_source,
        "step_to_machine_rotation": [value for row in rotation_step_to_machine for value in row],
        "step_to_machine_translation_mm": list(translation_step_to_machine),
        "tool_number": tool_number,
        "tool_id": tool_id,
        "matched_operation_count": len(paths),
        "excluded_operation_count": len(excluded),
        "excluded_operations": excluded,
        "paths": paths,
        "collision_certificate": False,
        "nc_generated": False,
        "safety_notice": (
            "Pose conversion only. Pocket path-point semantics and tool axis must be explicitly "
            "declared by the caller; no axis or datum is inferred. Verify the upstream move "
            "reference convention, tool identity, measured envelope, transform and setup. "
            "This output is not a collision certificate or NC program."
        ),
    }

def _write_bundle(output_path: Path, bundle: dict[str, Any]) -> int:
    rendered = json.dumps(bundle, indent=2, allow_nan=False) + "\n"
    output_path.write_text(rendered, encoding="utf-8")
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="forgepilot-holepath-poses",
        description="Convert neutral hole-preview operations to machine-frame gauge-plane poses.",
    )
    parser.add_argument("hole_preview_json", type=Path)
    parser.add_argument("tool_envelope_json", type=Path)
    parser.add_argument("step_to_machine_csv", type=Path)
    parser.add_argument("output_json", type=Path)
    args = parser.parse_args(argv)
    try:
        preview = _read_json(args.hole_preview_json, "hole preview")
        envelope = _read_json(args.tool_envelope_json, "tool envelope")
        rotation, translation = read_rigid_transform_csv(args.step_to_machine_csv)
        bundle = build_pose_bundle(
            preview, envelope, rotation, translation, str(args.step_to_machine_csv)
        )
        return _write_bundle(args.output_json, bundle)
    except (OSError, ValueError, TypeError, KeyError) as error:
        parser.error(str(error))
    return 2


def pocket_main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="forgepilot-pocketpath-poses",
        description=(
            "Convert slot/pocket preview moves to machine-frame gauge-plane poses. "
            "The caller must explicitly attest source coordinate and point-reference semantics."
        ),
    )
    parser.add_argument("pocket_preview_json", type=Path)
    parser.add_argument("tool_envelope_json", type=Path)
    parser.add_argument("step_to_machine_csv", type=Path)
    parser.add_argument("output_json", type=Path)
    parser.add_argument(
        "--tool-axis-inward-step-world", nargs=3, type=float, required=True,
        metavar=("X", "Y", "Z"),
        help="Operator-supplied inward tool-axis vector in STEP model-world coordinates.",
    )
    parser.add_argument(
        "--assert-coordinate-frame", choices=("step_model_world",), required=True,
        help="Attest that preview move points use STEP model-world coordinates.",
    )
    parser.add_argument(
        "--assert-path-point-reference", choices=("cutter_end_reference_point",), required=True,
        help="Attest that preview move points track the cutter-end reference point.",
    )
    args = parser.parse_args(argv)
    try:
        preview = _read_json(args.pocket_preview_json, "pocket preview")
        preview["coordinate_frame"] = args.assert_coordinate_frame
        preview["path_point_reference"] = args.assert_path_point_reference
        envelope = _read_json(args.tool_envelope_json, "tool envelope")
        rotation, translation = read_rigid_transform_csv(args.step_to_machine_csv)
        bundle = build_pocket_pose_bundle(
            preview, envelope, rotation, translation, str(args.step_to_machine_csv),
            tuple(args.tool_axis_inward_step_world),
        )
        return _write_bundle(args.output_json, bundle)
    except (OSError, ValueError, TypeError, KeyError) as error:
        parser.error(str(error))
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
