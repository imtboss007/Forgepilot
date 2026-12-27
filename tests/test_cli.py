import json
from pathlib import Path

from forgepilot.cli import build_review_report


def test_example_job_builds_review_only_report():
    job_path = Path("examples/vmc_tool_selection_job.json")
    request = json.loads(job_path.read_text(encoding="utf-8"))

    report = build_review_report(request)

    assert report["report_type"] == "review_only_tool_selection"
    assert len(report["features"]) == 2
    assert report["features"][0]["selected_tool"]["tool_number"] == 1
    assert report["features"][1]["selected_tool"]["tool_number"] == 2
    assert all(item["requires_engineer_review"] for item in report["features"])
    assert "not a safety certificate" in report["safety_notice"]


def test_workholding_example_is_reported_as_review_required_not_certified():
    request = json.loads(
        Path("examples/vmc_tool_selection_job.json").read_text(encoding="utf-8")
    )
    report = build_review_report(request)
    validation = report["workholding_validation"]

    assert validation["status"] == "review_required"
    assert validation["checks"][0]["result"] == "passed"
    assert validation["checks"][2]["result"] == "no_aabb_overlap"
    assert validation["collision_certificate"] is False
