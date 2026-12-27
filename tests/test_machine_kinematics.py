import pytest

from forgepilot.domain import AxisAlignedEnvelope
from forgepilot.safety.machine_kinematics import (
    MachineKinematicsProfile,
    validate_machine_kinematics,
)


def profile(*, axes=3, spindle=(0.0, 0.0, 1.0)):
    return MachineKinematicsProfile(
        name="CI vertical VMC",
        controller="synthetic controller profile",
        supported_axes=axes,
        tool_gauge_plane_reach_machine=AxisAlignedEnvelope(
            "tool_gauge_plane_reach",
            (-100.0, -100.0, -300.0),
            (500.0, 400.0, 100.0),
        ),
        spindle_axis_outward_machine=spindle,
        orientation_tolerance_deg=0.25,
    )


def path(
    *,
    path_id="HOLE_T1_1",
    rotation=(1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0),
    points=((0.0, 0.0, 0.0), (20.0, 10.0, -100.0)),
    coordinate_frame="machine_frame",
    pose_reference="tool_gauge_plane",
    orientation_mode="fixed",
):
    return {
        "path_id": path_id,
        "tool_number": 1,
        "tool_id": "demo-drill-6",
        "coordinate_frame": coordinate_frame,
        "pose_reference": pose_reference,
        "orientation_mode": orientation_mode,
        "rotation_work_to_machine": list(rotation),
        "waypoints_machine_mm": [list(point) for point in points],
    }


def bundle(paths):
    return {
        "report_type": "toolpath_gauge_plane_pose_bundle",
        "status": "pose_bundle_generated_for_review",
        "schema_version": 1,
        "units": "mm",
        "paths": paths,
        "collision_certificate": False,
        "nc_generated": False,
    }


def test_vertical_fixed_spindle_path_within_reachable_box_passes():
    report = validate_machine_kinematics(profile(), bundle([path()]))
    assert report["status"] == "machine_kinematics_passed"
    assert report["passed_path_count"] == 1
    assert report["path_results"][0]["spindle_axis_angle_deg"] == pytest.approx(0.0)
    assert all(
        item["status"] == "within_gauge_plane_reach"
        for item in report["path_results"][0]["waypoint_checks"]
    )
    assert report["kinematics_certificate"] is False
    assert report["collision_certificate"] is False


def test_out_of_reach_waypoint_blocks_path():
    report = validate_machine_kinematics(
        profile(),
        bundle([path(points=((0.0, 0.0, 0.0), (501.0, 0.0, -20.0)))]),
    )
    assert report["status"] == "machine_kinematics_blocked"
    issue = report["path_results"][0]["issues"][0]
    assert issue["code"] == "GAUGE_PLANE_OUT_OF_TRAVEL"
    assert issue["axis_violations"][0]["axis"] == "X"


def test_sideways_tool_axis_is_blocked_on_fixed_vertical_spindle():
    rotation = (
        0.0, 0.0, 1.0,
        0.0, 1.0, 0.0,
        -1.0, 0.0, 0.0,
    )
    report = validate_machine_kinematics(
        profile(),
        bundle([path(rotation=rotation)]),
    )
    assert report["status"] == "machine_kinematics_blocked"
    assert report["path_results"][0]["issues"][0]["code"] == "FIXED_SPINDLE_AXIS_MISMATCH"
    assert report["path_results"][0]["spindle_axis_angle_deg"] == pytest.approx(90.0)


def test_horizontal_spindle_direction_can_be_declared_explicitly():
    rotation = (
        0.0, 0.0, 1.0,
        0.0, 1.0, 0.0,
        -1.0, 0.0, 0.0,
    )
    report = validate_machine_kinematics(
        profile(spindle=(1.0, 0.0, 0.0)),
        bundle([path(rotation=rotation)]),
    )
    assert report["status"] == "machine_kinematics_passed"


def test_four_axis_machine_is_not_misrepresented_as_three_axis():
    report = validate_machine_kinematics(profile(axes=4), bundle([path()]))
    assert report["status"] == "machine_kinematics_unsupported"
    assert report["path_results"][0]["issues"][0]["code"] == "UNSUPPORTED_KINEMATIC_MODEL"


def test_coordinate_contract_mismatch_blocks_path():
    report = validate_machine_kinematics(
        profile(),
        bundle([path(coordinate_frame="step_model_world")]),
    )
    assert report["status"] == "machine_kinematics_blocked"
    assert report["path_results"][0]["issues"][0]["code"] == "COORDINATE_FRAME_MISMATCH"


def test_variable_orientation_is_not_accepted():
    report = validate_machine_kinematics(
        profile(),
        bundle([path(orientation_mode="per_waypoint")]),
    )
    assert report["status"] == "machine_kinematics_blocked"
    assert any(
        issue["code"] == "VARIABLE_ORIENTATION_UNSUPPORTED"
        for issue in report["path_results"][0]["issues"]
    )


def test_invalid_rotation_matrix_blocks_path():
    rotation = (
        1.0, 0.1, 0.0,
        0.0, 1.0, 0.0,
        0.0, 0.0, 1.0,
    )
    report = validate_machine_kinematics(
        profile(),
        bundle([path(rotation=rotation)]),
    )
    assert report["status"] == "machine_kinematics_blocked"
    assert any(
        issue["code"] == "INVALID_TOOL_ORIENTATION"
        for issue in report["path_results"][0]["issues"]
    )


def test_mixed_bundle_reports_all_paths_and_blocks_on_one_unreachable_path():
    report = validate_machine_kinematics(
        profile(),
        bundle([
            path(path_id="reachable"),
            path(path_id="outside", points=((700.0, 0.0, 0.0),)),
        ]),
    )
    assert report["path_count"] == 2
    assert report["passed_path_count"] == 1
    assert report["blocked_path_count"] == 1
    assert report["status"] == "machine_kinematics_blocked"
