"""Conservative NC text preflight for a deliberately small G-code subset.

This module does NOT prove a program safe. It does not model machine kinematics,
fixtures, tool holders, cutter engagement, controller dialects, macros, canned
cycles, offsets, subprograms or actual machine state. Unknown constructs are
reported for qualified review rather than interpreted optimistically.
"""
from __future__ import annotations

import re
from dataclasses import dataclass
from enum import StrEnum


class Severity(StrEnum):
    ERROR = "error"
    WARNING = "warning"


@dataclass(frozen=True)
class Finding:
    line: int
    severity: Severity
    code: str
    message: str


_WORD = re.compile(r"([A-Z])\s*([+-]?(?:\d+(?:\.\d*)?|\.\d+))", re.IGNORECASE)
_ALLOWED_LETTERS = set("NGXYZIJKRFSTHPM")
# Deliberately narrow generic subset. Controller-specific extensions remain unsupported.
_SUPPORTED_G = {0, 1, 2, 3, 17, 18, 19, 20, 21, 40, 43, 49, 54, 55, 56, 57, 58, 59, 80, 90, 91}
_SUPPORTED_M = {0, 1, 3, 4, 5, 6, 8, 9, 30}


def _strip_comments(line: str) -> str:
    line = re.sub(r"\([^)]*\)", "", line)
    return line.split(";", 1)[0].strip().upper()


def preflight_nc(
    program: str,
    *,
    max_spindle_rpm: int,
    max_feed_mm_min: float,
    allowed_tool_numbers: set[int] | None = None,
) -> list[Finding]:
    """Inspect simple G-code words against declared limits.

    A clean result means only that this limited text scan found no listed issue.
    It is not approval to execute the program.
    """
    findings: list[Finding] = []
    if max_spindle_rpm <= 0 or max_feed_mm_min <= 0:
        raise ValueError("Machine limits must be positive")

    if not program.strip():
        return [Finding(1, Severity.ERROR, "EMPTY_PROGRAM", "NC program is empty")]

    for line_number, raw in enumerate(program.splitlines(), start=1):
        line = _strip_comments(raw)
        if not line:
            continue
        if "%" == line:
            continue

        words = _WORD.findall(line)
        residue = _WORD.sub("", line)
        residue = re.sub(r"[\s*/%]", "", residue)
        if residue:
            findings.append(Finding(
                line_number, Severity.WARNING, "UNPARSED_TEXT",
                f"Unparsed or unsupported NC text requires controller-specific review: {residue[:40]}",
            ))

        letters = [letter.upper() for letter, _ in words]
        for letter in sorted(set(letters) - _ALLOWED_LETTERS):
            findings.append(Finding(
                line_number, Severity.WARNING, "UNSUPPORTED_WORD",
                f"Word {letter} is outside the supported preflight subset",
            ))

        values: dict[str, list[float]] = {}
        for letter, raw_value in words:
            values.setdefault(letter.upper(), []).append(float(raw_value))

        for g_code in values.get("G", []):
            if g_code not in _SUPPORTED_G:
                findings.append(Finding(
                    line_number, Severity.WARNING, "UNSUPPORTED_G_CODE",
                    f"G{g_code:g} is outside the supported generic preflight subset",
                ))

        for m_code in values.get("M", []):
            if m_code not in _SUPPORTED_M:
                findings.append(Finding(
                    line_number, Severity.WARNING, "UNSUPPORTED_M_CODE",
                    f"M{m_code:g} is outside the supported generic preflight subset",
                ))

        for spindle in values.get("S", []):
            if spindle < 0 or spindle > max_spindle_rpm:
                findings.append(Finding(
                    line_number, Severity.ERROR, "SPINDLE_LIMIT",
                    f"Spindle command {spindle:g} RPM exceeds declared machine range",
                ))

        for feed in values.get("F", []):
            if feed <= 0 or feed > max_feed_mm_min:
                findings.append(Finding(
                    line_number, Severity.ERROR, "FEED_LIMIT",
                    f"Feed command {feed:g} mm/min exceeds declared machine range",
                ))

        if allowed_tool_numbers is not None:
            for tool_value in values.get("T", []):
                tool_number = int(tool_value)
                if tool_value != tool_number or tool_number not in allowed_tool_numbers:
                    findings.append(Finding(
                        line_number, Severity.ERROR, "UNKNOWN_TOOL",
                        f"Tool T{tool_value:g} is not in the approved tool list",
                    ))

    return findings
