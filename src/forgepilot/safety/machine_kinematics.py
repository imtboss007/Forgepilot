"""Fixed-spindle 3-axis kinematics checks for tool gauge-plane pose bundles.

The machine envelope is an operator-supplied reachable AABB for the tool
gauge-plane reference point, not a claim about table-slide encoder coordinates.
Only fixed-spindle Cartesian 3-axis machines are evaluated in this module.
"""
from __future__ import annotations

import argparse
import json
import math
from dataclasses import dataclass
from pathlib import Path
from typing import TYPE_CHECKING, Any

if TYPE_CHECKING:
    from forgepilot.domain import AxisAlignedEnvelope


Vector3 = tuple[float, float, float]


def _finite_number(value: Any, label: str) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise TypeError(f"{label} must be a finite number")
    result = float(value)
    if not math.isfinite(result):
        raise ValueError(f"{label} must be finite")
    return result


def _vector3(value: Any, label: str) -> Vector3:
    if not isinstance(value, (list, tuple)) or len(value) != 3:
        raise TypeError(f"{label} must contain exactly three coordinates")
    return tuple(
        _finite_number(item, label) for item in value
    )  # type: ignore[return-value]


@dataclass(frozen=True)
class MachineKinematicsProfile:
    """Measured reachable volume and fixed spindle direction for one machine."""

    name: str
    controller: str
    supported_axes: int
    tool_gauge_plane_reach_machine: AxisAlignedEnvelope
    spindle_axis_outward_machine: Vector3 = (0.0, 0.0, 1.0)
    orientation_tolerance_deg: float = 0.25

    def __post_init__(self) -> None:
        if not self.name.strip() or not self.controller.strip():
            raise ValueError("Machine name and controller are required")
        if self.supported_axes not in (3, 4, 5):
            raise ValueError("supported_axes must be 3, 4 or 5")
        axis = self.spindle_axis_outward_machine
        if len(axis) != 3 or not all(math.isfinite(value) for value in axis):
            raise ValueError("Spindle axis must contain three finite values")
        magnitude = math.sqrt(sum(value * value for value in axis))
        if abs(magnitude - 1.0) > 1.0e-6:
            raise ValueError("Spindle axis must be a unit vector")
        if (
            not math.isfinite(self.orientation_tolerance_deg)
            or self.orientation_tolerance_deg <= 0.0
            or self.orientation_tolerance_deg > 5.0
        ):
            raise ValueError("Orientation tolerance must be in the range (0, 5] degrees")


def _rotation_tool_z_machine(rotation_value: Any) -> tuple[Vector3 | None, str | None]:
    if not isinstance(rotation_value, (list, tuple)) or len(rotation_value) != 9:
        return None, "Rotation must contain exactly nine row-major values"
    try:
        values = [_finite_number(value, "rotation value") for value in rotation_value]
    except (TypeError, ValueError) as error:
        return None, str(error)

    matrix = (
        (values[0], values[1], values[2]),
        (values[3], values[4], values[5]),
        (values[6], values[7], values[8]),
    )
    tolerance = 1.0e-6
    for row_a in range(3):
        for row_b in range(3):
            dot = sum(matrix[row_a][column] * matrix[row_b][column] for column in range(3))
            expected = 1.0 if row_a == row_b else 0.0
            if abs(dot - expected) > tolerance:
                return None, "Tool rotation is not orthonormal"

    determinant = (
        matrix[0][0] * (matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1])
        - matrix[0][1] * (matrix[1][0] * matrix[2][2] - matrix[1][2] * matrix[2][0])
        + matrix[0][2] * (matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0])
    )
    if abs(determinant - 1.0) > tolerance:
        return None, "Tool rotation must be right-handed with determinant +1"

    # Local +Z is the third column of a row-major local-to-machine rotation.
    return (matrix[0][2], matrix[1][2], matrix[2][2]), None


def _point_reach_violations(
    point: Vector3,
    reach: AxisAlignedEnvelope,
) -> list[dict[str, float | str]]:
    violations: list[dict[str, float | str]] = []
    labels = ("X", "Y", "Z")
    for axis, label in enumerate(labels):
        value = point[axis]
        minimum = reach.minimum_machine_mm[axis]
        maximum = reach.maximum_machine_mm[axis]
        if value < minimum or value > maximum:
            violations.append({
                "axis": label,
                "value_mm": value,
                "minimum_mm": minimum,
                "maximum_mm": maximum,
            })
    return violations


def validate_machine_kinematics(
    profile: MachineKinematicsProfile,
    pose_bundle: dict[str, Any],
) -> dict[str, Any]:
    """Check all fixed-orientation paths against a 3-axis fixed spindle machine.

    The reachable region is an axis-aligned box for the tool gauge-plane
    reference point. A straight segment whose endpoints are inside this convex
    box remains inside it. This check does not simulate axis dynamics or
    machine-body collisions.
    """
    if (
        pose_bundle.get("schema_version") != 1
        or pose_bundle.get("units") != "mm"
        or pose_bundle.get("report_type") != "toolpath_gauge_plane_pose_bundle"
        or pose_bundle.get("status") != "pose_bundle_generated_for_review"
    ):
        raise ValueError("Input must be a version-1 machine-frame toolpath pose bundle")

    paths = pose_bundle.get("paths")
    if not isinstance(paths, list) or not paths:
        raise TypeError("Pose bundle paths must be a non-empty array")

    path_reports: list[dict[str, Any]] = []
    for path_index, path in enumerate(paths):
        if not isinstance(path, dict):
            raise TypeError(f"Pose path {path_index} must be an object")

        path_id = path.get("path_id")
        if not isinstance(path_id, str) or not path_id.strip():
            path_id = f"path-{path_index + 1}"

        issues: list[dict[str, Any]] = []
        if profile.supported_axes != 3:
            issues.append({
                "code": "UNSUPPORTED_KINEMATIC_MODEL",
                "message": (
                    "This validator supports fixed-spindle Cartesian 3-axis machines only; "
                    f"the supplied profile declares {profile.supported_axes} axes."
                ),
            })

        if path.get("coordinate_frame") != "machine_frame":
            issues.append({
                "code": "COORDINATE_FRAME_MISMATCH",
                "message": "Path positions must be in the machine_frame coordinate system.",
            })
        if path.get("pose_reference") != "tool_gauge_plane":
            issues.append({
                "code": "POSE_REFERENCE_MISMATCH",
                "message": "Path positions must reference the tool_gauge_plane origin.",
            })
        if path.get("orientation_mode") != "fixed":
            issues.append({
                "code": "VARIABLE_ORIENTATION_UNSUPPORTED",
                "message": "This 3-axis validator requires one fixed tool orientation per path.",
            })

        tool_axis, rotation_error = _rotation_tool_z_machine(
            path.get("rotation_work_to_machine")
        )
        spindle_angle_deg: float | None = None
        if rotation_error is not None:
            issues.append({
                "code": "INVALID_TOOL_ORIENTATION",
                "message": rotation_error,
            })
        elif tool_axis is not None and profile.supported_axes == 3:
            dot = sum(
                tool_axis[index] * profile.spindle_axis_outward_machine[index]
                for index in range(3)
            )
            spindle_angle_deg = math.degrees(
                math.acos(max(-1.0, min(1.0, dot)))
            )
            if spindle_angle_deg > profile.orientation_tolerance_deg:
                issues.append({
                    "code": "FIXED_SPINDLE_AXIS_MISMATCH",
                    "message": (
                        f"Tool outward axis differs from the fixed spindle axis by "
                        f"{spindle_angle_deg:.6g} degrees; tolerance is "
                        f"{profile.orientation_tolerance_deg:.6g} degrees."
                    ),
                })

        waypoint_checks: list[dict[str, Any]] = []
        waypoints = path.get("waypoints_machine_mm")
        if not isinstance(waypoints, list) or not waypoints:
            issues.append({
                "code": "MISSING_WAYPOINTS",
                "message": "Path must contain at least one machine-frame gauge-plane waypoint.",
            })
        else:
            for waypoint_index, waypoint_value in enumerate(waypoints):
                try:
                    point = _vector3(
                        waypoint_value,
                        f"{path_id} waypoint {waypoint_index}",
                    )
                except (TypeError, ValueError) as error:
                    issue = {
                        "code": "INVALID_WAYPOINT",
                        "message": str(error),
                        "waypoint_index": waypoint_index,
                    }
                    issues.append(issue)
                    waypoint_checks.append({
                        "waypoint_index": waypoint_index,
                        "status": "invalid",
                        "issue": issue,
                    })
                    continue

                violations = _point_reach_violations(
                    point, profile.tool_gauge_plane_reach_machine
                )
                waypoint_checks.append({
                    "waypoint_index": waypoint_index,
                    "position_machine_mm": list(point),
                    "status": (
                        "outside_gauge_plane_reach"
                        if violations
                        else "within_gauge_plane_reach"
                    ),
                    "axis_violations": violations,
                })
                if violations:
                    issues.append({
                        "code": "GAUGE_PLANE_OUT_OF_TRAVEL",
                        "message": (
                            f"Waypoint {waypoint_index} is outside the declared "
                            "tool gauge-plane reachable envelope."
                        ),
                        "waypoint_index": waypoint_index,
                        "axis_violations": violations,
                    })

        path_reports.append({
            "path_id": path_id,
            "tool_number": path.get("tool_number"),
            "tool_id": path.get("tool_id"),
            "setup_index": path.get("setup_index"),
            "setup_face": path.get("setup_face"),
            "status": "passed" if not issues else "blocked",
            "spindle_axis_angle_deg": spindle_angle_deg,
            "orientation_tolerance_deg": profile.orientation_tolerance_deg,
            "waypoint_count": len(waypoints) if isinstance(waypoints, list) else 0,
            "waypoint_checks": waypoint_checks,
            "issues": issues,
        })

    passed_count = sum(item["status"] == "passed" for item in path_reports)
    blocked_count = len(path_reports) - passed_count
    unsupported = profile.supported_axes != 3
    all_passed = blocked_count == 0 and not unsupported

    return {
        "product": "ForgePilot",
        "report_type": "cartesian_3axis_machine_kinematics",
        "status": (
            "machine_kinematics_unsupported"
            if unsupported
            else "machine_kinematics_passed" if all_passed
            else "machine_kinematics_blocked"
        ),
        "schema_version": 1,
        "units": "mm",
        "machine_name": profile.name,
        "controller": profile.controller,
        "kinematic_model": "fixed_spindle_cartesian_3axis",
        "supported_axes": profile.supported_axes,
        "coordinate_frame": "machine_frame",
        "pose_reference": "tool_gauge_plane",
        "tool_gauge_plane_reach_machine_mm": {
            "minimum": list(profile.tool_gauge_plane_reach_machine.minimum_machine_mm),
            "maximum": list(profile.tool_gauge_plane_reach_machine.maximum_machine_mm),
        },
        "spindle_axis_outward_machine": list(profile.spindle_axis_outward_machine),
        "orientation_tolerance_deg": profile.orientation_tolerance_deg,
        "path_count": len(path_reports),
        "passed_path_count": passed_count,
        "blocked_path_count": blocked_count,
        "all_paths_kinematically_reachable": all_passed,
        "path_results": path_reports,
        "reachability_method": (
            "all gauge-plane waypoints checked against a convex axis-aligned reachable box; "
            "straight segments between in-range endpoints remain inside that box"
        ),
        "kinematics_certificate": False,
        "collision_certificate": False,
        "nc_generated": False,
        "limitations": [
            "Only fixed-spindle Cartesian 3-axis machines are evaluated.",
            (
                "The reachable box must be supplied for the tool gauge-plane reference point; "
                "it is not inferred from slide travel labels."
            ),
            (
                "No acceleration, velocity, jerk, following error, backlash, servo or controller "
                "dynamics are modeled."
            ),
            "No machine-body, spindle-head, table, fixture or clamp collision is modeled.",
            "Rotary/tilting axes and changing tool orientation are unsupported.",
            "A passed reachability report is not a kinematics certificate or permission to run NC.",
        ],
    }


def _read_json(path: Path, label: str) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        raise ValueError(f"Cannot read {label} JSON {path}: {error}") from error
    if not isinstance(value, dict):
        raise TypeError(f"{label} JSON root must be an object")
    return value


def _profile_from_payload(payload: dict[str, Any]) -> MachineKinematicsProfile:
    from forgepilot.domain import AxisAlignedEnvelope

    if payload.get("schema_version") != 1 or payload.get("units") != "mm":
        raise ValueError("Machine kinematics profile must use schema_version 1 and millimetres")
    if payload.get("kinematic_model") != "fixed_spindle_cartesian_3axis":
        raise ValueError("Unsupported machine kinematic_model")
    reach = payload.get("tool_gauge_plane_reach_machine_mm")
    if not isinstance(reach, dict):
        raise TypeError("tool_gauge_plane_reach_machine_mm must be an object")
    minimum = _vector3(reach.get("minimum"), "gauge-plane reach minimum")
    maximum = _vector3(reach.get("maximum"), "gauge-plane reach maximum")
    envelope = AxisAlignedEnvelope(
        "tool_gauge_plane_reach",
        minimum,
        maximum,
    )
    spindle_axis = _vector3(
        payload.get("spindle_axis_outward_machine", [0.0, 0.0, 1.0]),
        "spindle_axis_outward_machine",
    )
    return MachineKinematicsProfile(
        name=str(payload.get("machine_name", "")),
        controller=str(payload.get("controller", "")),
        supported_axes=int(payload.get("supported_axes", 3)),
        tool_gauge_plane_reach_machine=envelope,
        spindle_axis_outward_machine=spindle_axis,
        orientation_tolerance_deg=_finite_number(
            payload.get("orientation_tolerance_deg", 0.25),
            "orientation_tolerance_deg",
        ),
    )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="forgepilot-machine-kinematics",
        description="Check fixed-spindle 3-axis reachability of gauge-plane pose bundles.",
    )
    parser.add_argument("machine_profile_json", type=Path)
    parser.add_argument("pose_bundle_json", type=Path)
    parser.add_argument("report_json", nargs="?", type=Path)
    args = parser.parse_args(argv)
    try:
        profile = _profile_from_payload(
            _read_json(args.machine_profile_json, "machine profile")
        )
        pose_bundle = _read_json(args.pose_bundle_json, "pose bundle")
        report = validate_machine_kinematics(profile, pose_bundle)
        rendered = json.dumps(report, indent=2, allow_nan=False) + "\n"
        if args.report_json is None:
            print(rendered, end="")
        else:
            args.report_json.write_text(rendered, encoding="utf-8")
    except (OSError, ValueError, TypeError, KeyError) as error:
        parser.error(str(error))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
