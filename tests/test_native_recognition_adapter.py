import json
from pathlib import Path

from forgepilot.cli import build_review_report
from forgepilot.domain import Feature, FeatureKind
from forgepilot.planning import SelectionStatus


def test_native_hole_geometry_selects_drill_but_unmeasured_features_need_review():
    job_path = Path("examples/vmc_tool_selection_job.json")
    job = json.loads(job_path.read_text(encoding="utf-8"))
    job["features"] = []

    native_report = {
        "status": "ok",
        "input": "sample-part.step",
        "hole_geometry": [
            {
                "kind": "through_hole",
                "diameter_mm": 8.0,
                "depth_mm": 20.0,
                "source_face_ids": ["F10", "F11"],
            }
        ],
        "three_axis_features": [
            {
                "kind": "blind_slot",
                "axis": "Z",
                "root_face_id": "F20",
                "face_ids": ["F20", "F21", "F22"],
            },
            {
                "kind": "blind_pocket",
                "axis": "Y",
                "root_face_id": "F30",
                "face_ids": ["F30", "F31"],
            },
        ],
        "outer_profile_features": [
            {
                "axis": "Z",
                "root_face_id": "F40",
                "machining_face_ids": ["F40", "F41"],
            }
        ],
    }

    report = build_review_report(job, native_report)
    results = report["features"]

    assert len(results) == 4
    assert results[0]["feature_kind"] == "through_hole"
    assert results[0]["status"] == SelectionStatus.CANDIDATE_SELECTED
    assert results[0]["selected_tool"]["tool_number"] == 1
    assert results[0]["recognition_confidence"] is None
    assert "F10" in results[0]["source"]

    assert results[1]["feature_kind"] == "slot"
    assert results[2]["feature_kind"] == "pocket"
    assert results[3]["feature_kind"] == "outer_profile"
    assert all(item["status"] == SelectionStatus.MANUAL_REVIEW for item in results[1:])


def test_native_recognition_report_must_be_successful():
    job = json.loads(
        Path("examples/vmc_tool_selection_job.json").read_text(encoding="utf-8")
    )
    job["features"] = []

    try:
        build_review_report(job, {"status": "read_failed"})
    except ValueError as error:
        assert "status" in str(error)
    else:
        raise AssertionError("failed native recognition reports must be rejected")


def test_feature_confidence_can_remain_unknown_without_fabricating_a_score():
    feature = Feature(
        FeatureKind.THROUGH_HOLE,
        "STEP-H-001",
        None,
        "Native feature recognizer; calibrated confidence not supplied",
        diameter_mm=8.0,
        depth_mm=20.0,
    )

    assert feature.confidence is None
