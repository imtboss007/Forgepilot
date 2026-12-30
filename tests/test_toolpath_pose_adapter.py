import pytest

from forgepilot.cam.pose_adapter import build_pose_bundle


def _envelope(tool_number=1, tool_id="demo-drill-6"):
    return {
        "schema_version": 1,
        "units": "mm",
        "coordinate_frame": "tool_gauge_plane",
        "coordinate_convention": "gauge_plane_origin_negative_z_toward_workpiece",
        "assembly_name": "measured CI assembly",
        "revision": "fixture-r1",
        "tool_number": tool_number,
        "tool_id": tool_id,
        "segments": [
            {"role": "cutter", "radius_mm": 3.0, "z_min_mm": -100.0, "z_max_mm": -75.0},
            {"role": "shank", "z_min_mm": -75.0, "z_max_mm": -60.0},
            {"role": "holder", "z_min_mm": -60.0, "z_max_mm": -10.0},
        ],
    }


def _operation(tool_number=1, tool_id="demo-drill-6"):
    return {
        "operation_id": "HOLE_T1_1",
        "tool_number": tool_number,
        "tool_id": tool_id,
        "entry_mm": [0.0, 0.0, 0.0],
        "bottom_mm": [0.0, 0.0, -20.0],
        "tool_diameter_mm": 6.0,
        "tool_axis_inward_step_world": [0.0, 0.0, -1.0],
        "moves": [
            {"from_mm": [0.0, 0.0, 0.0], "to_mm": [0.0, 0.0, -5.0]},
            {"from_mm": [0.0, 0.0, -5.0], "to_mm": [0.0, 0.0, -10.0]},
        ],
    }


def _preview(operations):
    return {
        "status": "preview_generated",
        "nc_generated": False,
        "coordinate_frame": "step_model_world",
        "path_point_reference": "cutter_end_reference_point",
        "operations": operations,
    }


IDENTITY = ((1.0, 0.0, 0.0), (0.0, 1.0, 0.0), (0.0, 0.0, 1.0))


def test_exports_tool_tip_path_as_gauge_plane_poses():
    result = build_pose_bundle(
        _preview([_operation()]), _envelope(), IDENTITY, (0.0, 0.0, 0.0), "identity.csv"
    )
    assert result["matched_operation_count"] == 1
    assert result["cutter_envelope_diameter_mm"] == pytest.approx(6.0)
    path = result["paths"][0]
    assert path["coordinate_frame"] == "machine_frame"
    assert path["pose_reference"] == "tool_gauge_plane"
    assert path["rotation_work_to_machine"] == pytest.approx(
        [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0]
    )
    expected_waypoints = [
        [0.0, 0.0, 100.0],
        [0.0, 0.0, 95.0],
        [0.0, 0.0, 90.0],
    ]
    assert len(path["waypoints_machine_mm"]) == len(expected_waypoints)
    assert all(
        actual == pytest.approx(expected)
        for actual, expected in zip(path["waypoints_machine_mm"], expected_waypoints, strict=True)
    )


def test_applies_step_to_machine_transform_and_rotates_tool_axis():
    operation = _operation()
    operation["entry_mm"] = [0.0, 0.0, 0.0]
    operation["bottom_mm"] = [-20.0, 0.0, 0.0]
    operation["tool_axis_inward_step_world"] = [-1.0, 0.0, 0.0]
    operation["moves"] = [
        {"from_mm": [0.0, 0.0, 0.0], "to_mm": [-10.0, 0.0, 0.0]}
    ]
    rotation = ((0.0, -1.0, 0.0), (1.0, 0.0, 0.0), (0.0, 0.0, 1.0))
    result = build_pose_bundle(
        _preview([operation]), _envelope(), rotation, (10.0, 20.0, 30.0), "step-to-machine.csv"
    )
    path = result["paths"][0]
    # Local +Z of the tool frame maps to machine +Y.
    assert [path["rotation_work_to_machine"][i] for i in (2, 5, 8)] == pytest.approx(
        [0.0, 1.0, 0.0]
    )
    expected_waypoints = [[10.0, 120.0, 30.0], [10.0, 110.0, 30.0]]
    assert len(path["waypoints_machine_mm"]) == len(expected_waypoints)
    assert all(
        actual == pytest.approx(expected)
        for actual, expected in zip(path["waypoints_machine_mm"], expected_waypoints, strict=True)
    )


def test_other_tool_operations_are_explicitly_excluded():
    operation = _operation(tool_number=2, tool_id="demo-drill-8")
    with pytest.raises(ValueError, match="No hole operations matched"):
        build_pose_bundle(
            _preview([operation]), _envelope(), IDENTITY, (0.0, 0.0, 0.0), "identity.csv"
        )


def test_discontinuous_move_sequence_is_rejected():
    operation = _operation()
    operation["moves"][1]["from_mm"] = [1.0, 0.0, 0.0]
    with pytest.raises(ValueError, match="discontinuous"):
        build_pose_bundle(
            _preview([operation]), _envelope(), IDENTITY, (0.0, 0.0, 0.0), "identity.csv"
        )


def test_unknown_preview_coordinate_semantics_are_rejected():
    preview = _preview([_operation()])
    preview["coordinate_frame"] = "unknown"
    with pytest.raises(ValueError, match="step_model_world"):
        build_pose_bundle(preview, _envelope(), IDENTITY, (0.0, 0.0, 0.0), "identity.csv")


def test_unknown_path_point_reference_is_rejected():
    preview = _preview([_operation()])
    preview["path_point_reference"] = "undefined"
    with pytest.raises(ValueError, match="cutter-end reference"):
        build_pose_bundle(preview, _envelope(), IDENTITY, (0.0, 0.0, 0.0), "identity.csv")


def test_no_tool_identity_cannot_be_inferred():
    envelope = _envelope()
    envelope.pop("tool_id")
    with pytest.raises(ValueError, match="tool_id"):
        build_pose_bundle(_preview([_operation()]), envelope, IDENTITY, (0.0, 0.0, 0.0), "identity.csv")


def test_cutter_diameter_must_match_selected_preview_tool():
    operation = _operation()
    operation["tool_diameter_mm"] = 8.0
    with pytest.raises(ValueError, match="does not match measured cutter envelope"):
        build_pose_bundle(
            _preview([operation]), _envelope(), IDENTITY, (0.0, 0.0, 0.0), "identity.csv"
        )



def _pocket_operation(tool_number=1, tool_id="demo-drill-6"):
    return {
        "operation_id": "POCKET_T1_1",
        "kind": "pocket",
        "source_region_index": 0,
        "floor_face_id": "face-12",
        "tool_number": tool_number,
        "tool_id": tool_id,
        "tool_diameter_mm": 6.0,
        "moves": [
            {"type": "rapid", "from_mm": [0.0, 0.0, 5.0], "to_mm": [0.0, 0.0, 0.0]},
            {"type": "plunge", "from_mm": [0.0, 0.0, 0.0], "to_mm": [0.0, 0.0, -2.0]},
            {"type": "cut", "from_mm": [0.0, 0.0, -2.0], "to_mm": [10.0, 0.0, -2.0]},
            {"type": "retract", "from_mm": [10.0, 0.0, -2.0], "to_mm": [10.0, 0.0, 5.0]},
        ],
    }


def _pocket_preview(operations):
    return {
        "status": "preview_generated",
        "nc_generated": False,
        "coordinate_frame": "step_model_world",
        "path_point_reference": "cutter_end_reference_point",
        "operations": operations,
    }


def test_pocket_adapter_converts_explicit_axis_and_preserves_move_types():
    from forgepilot.cam.pose_adapter import build_pocket_pose_bundle

    result = build_pocket_pose_bundle(
        _pocket_preview([_pocket_operation()]),
        _envelope(),
        IDENTITY,
        (100.0, 200.0, 300.0),
        "operator-transform.csv",
        (0.0, 0.0, -1.0),
    )
    assert result["matched_operation_count"] == 1
    path = result["paths"][0]
    assert path["feature_kind"] == "pocket"
    assert path["move_types"] == ["rapid", "plunge", "cut", "retract"]
    expected_waypoints = [
        [100.0, 200.0, 405.0],
        [100.0, 200.0, 400.0],
        [100.0, 200.0, 398.0],
        [110.0, 200.0, 398.0],
        [110.0, 200.0, 405.0],
    ]
    assert len(path["waypoints_machine_mm"]) == len(expected_waypoints)
    assert all(
        actual == pytest.approx(expected)
        for actual, expected in zip(path["waypoints_machine_mm"], expected_waypoints, strict=True)
    )
    assert result["collision_certificate"] is False
    assert result["nc_generated"] is False


def test_pocket_adapter_rejects_undeclared_point_reference():
    from forgepilot.cam.pose_adapter import build_pocket_pose_bundle

    preview = _pocket_preview([_pocket_operation()])
    preview.pop("path_point_reference")
    with pytest.raises(ValueError, match="cutter_end_reference_point"):
        build_pocket_pose_bundle(
            preview, _envelope(), IDENTITY, (0.0, 0.0, 0.0),
            "operator-transform.csv", (0.0, 0.0, -1.0)
        )


def test_pocket_adapter_rejects_discontinuous_moves():
    from forgepilot.cam.pose_adapter import build_pocket_pose_bundle

    operation = _pocket_operation()
    operation["moves"][2]["from_mm"] = [11.0, 0.0, -2.0]
    with pytest.raises(ValueError, match="discontinuous"):
        build_pocket_pose_bundle(
            _pocket_preview([operation]), _envelope(), IDENTITY,
            (0.0, 0.0, 0.0), "operator-transform.csv", (0.0, 0.0, -1.0)
        )


def test_pocket_adapter_rejects_tool_diameter_mismatch():
    from forgepilot.cam.pose_adapter import build_pocket_pose_bundle

    operation = _pocket_operation()
    operation["tool_diameter_mm"] = 8.0
    with pytest.raises(ValueError, match="does not match measured cutter envelope"):
        build_pocket_pose_bundle(
            _pocket_preview([operation]), _envelope(), IDENTITY,
            (0.0, 0.0, 0.0), "operator-transform.csv", (0.0, 0.0, -1.0)
        )


def test_pocket_adapter_rejects_unknown_move_type():
    from forgepilot.cam.pose_adapter import build_pocket_pose_bundle

    operation = _pocket_operation()
    operation["moves"][0]["type"] = "unknown"
    with pytest.raises(ValueError, match="unsupported move type"):
        build_pocket_pose_bundle(
            _pocket_preview([operation]), _envelope(), IDENTITY,
            (0.0, 0.0, 0.0), "operator-transform.csv", (0.0, 0.0, -1.0)
        )


def test_pocket_pose_cli_requires_and_applies_explicit_semantic_attestations(tmp_path):
    import json

    from forgepilot.cam.pose_adapter import pocket_main

    preview = _pocket_preview([_pocket_operation()])
    preview.pop("coordinate_frame")
    preview.pop("path_point_reference")
    preview_path = tmp_path / "preview.json"
    envelope_path = tmp_path / "envelope.json"
    transform_path = tmp_path / "transform.csv"
    output_path = tmp_path / "poses.json"
    preview_path.write_text(json.dumps(preview), encoding="utf-8")
    envelope_path.write_text(json.dumps(_envelope()), encoding="utf-8")
    transform_path.write_text("1,0,0,100\n0,1,0,200\n0,0,1,300\n", encoding="utf-8")

    result = pocket_main([
        str(preview_path), str(envelope_path), str(transform_path), str(output_path),
        "--tool-axis-inward-step-world", "0", "0", "-1",
        "--assert-coordinate-frame", "step_model_world",
        "--assert-path-point-reference", "cutter_end_reference_point",
    ])

    assert result == 0
    bundle = json.loads(output_path.read_text(encoding="utf-8"))
    assert bundle["matched_operation_count"] == 1
    assert bundle["tool_axis_source"] == "operator_supplied"
    assert bundle["collision_certificate"] is False
    assert bundle["nc_generated"] is False


def test_pocket_adapter_rejects_preview_that_claims_nc_was_generated():
    from forgepilot.cam.pose_adapter import build_pocket_pose_bundle

    preview = _pocket_preview([_pocket_operation()])
    preview["nc_generated"] = True
    with pytest.raises(ValueError, match="nc_generated=false"):
        build_pocket_pose_bundle(
            preview, _envelope(), IDENTITY, (0.0, 0.0, 0.0),
            "operator-transform.csv", (0.0, 0.0, -1.0)
        )


def test_pocket_adapter_rejects_wrong_coordinate_frame():
    from forgepilot.cam.pose_adapter import build_pocket_pose_bundle

    preview = _pocket_preview([_pocket_operation()])
    preview["coordinate_frame"] = "machine_frame"
    with pytest.raises(ValueError, match="step_model_world"):
        build_pocket_pose_bundle(
            preview, _envelope(), IDENTITY, (0.0, 0.0, 0.0),
            "operator-transform.csv", (0.0, 0.0, -1.0)
        )
