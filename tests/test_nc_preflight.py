from forgepilot.safety import Severity, preflight_nc


def test_empty_program_is_error():
    findings = preflight_nc("", max_spindle_rpm=12000, max_feed_mm_min=10000)
    assert findings[0].code == "EMPTY_PROGRAM"
    assert findings[0].severity == Severity.ERROR


def test_spindle_and_feed_limits_are_checked():
    findings = preflight_nc(
        "S15000 M03\nG01 X10 F12001",
        max_spindle_rpm=12000,
        max_feed_mm_min=12000,
    )
    assert {finding.code for finding in findings} == {"SPINDLE_LIMIT", "FEED_LIMIT"}


def test_unknown_tool_is_rejected():
    findings = preflight_nc(
        "T9 M06",
        max_spindle_rpm=12000,
        max_feed_mm_min=12000,
        allowed_tool_numbers={1, 2, 3},
    )
    assert any(f.code == "UNKNOWN_TOOL" for f in findings)


def test_comments_are_ignored():
    findings = preflight_nc(
        "G01 X10 F500 (S99999) ; T99",
        max_spindle_rpm=12000,
        max_feed_mm_min=12000,
    )
    assert findings == []


def test_unknown_controller_words_are_flagged():
    findings = preflight_nc(
        "G65 P1000",
        max_spindle_rpm=12000,
        max_feed_mm_min=12000,
    )
    assert any(f.code in {"UNSUPPORTED_WORD", "UNPARSED_TEXT"} for f in findings)
