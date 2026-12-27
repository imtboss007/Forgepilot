"""Core manufacturing domain types.

All dimensions are millimetres, spindle speed is RPM, and feed is mm/min.
These are planning data structures, not a substitute for machine verification.
"""
from __future__ import annotations

from dataclasses import dataclass
from enum import StrEnum


class FeatureKind(StrEnum):
    THROUGH_HOLE = "through_hole"
    BLIND_HOLE = "blind_hole"
    THREADED_HOLE = "threaded_hole"
    SLOT = "slot"
    POCKET = "pocket"
    OUTER_PROFILE = "outer_profile"
    CHAMFER = "chamfer"
    COUNTERBORE = "counterbore"
    COUNTERSINK = "countersink"
    FREEFORM_SURFACE = "freeform_surface"
    UNKNOWN = "unknown"


@dataclass(frozen=True)
class AxisLimits:
    minimum_mm: float
    maximum_mm: float

    def __post_init__(self) -> None:
        if self.minimum_mm >= self.maximum_mm:
            raise ValueError("Axis minimum must be less than maximum")


@dataclass(frozen=True)
class MachineProfile:
    name: str
    controller: str
    x: AxisLimits
    y: AxisLimits
    z: AxisLimits
    max_spindle_rpm: int
    max_feed_mm_min: float
    supported_axes: int = 3

    def __post_init__(self) -> None:
        if not self.name.strip() or not self.controller.strip():
            raise ValueError("Machine name and controller are required")
        if self.max_spindle_rpm <= 0 or self.max_feed_mm_min <= 0:
            raise ValueError("Machine speed and feed limits must be positive")
        if self.supported_axes not in (3, 4, 5):
            raise ValueError("supported_axes must be 3, 4 or 5")


@dataclass(frozen=True)
class CuttingTool:
    tool_number: int
    name: str
    tool_type: str
    diameter_mm: float
    flute_length_mm: float
    overall_length_mm: float
    max_rpm: int
    max_feed_mm_min: float
    material_compatibility: tuple[str, ...] = ()

    def __post_init__(self) -> None:
        if self.tool_number < 1:
            raise ValueError("Tool number must be positive")
        if min(self.diameter_mm, self.flute_length_mm, self.overall_length_mm) <= 0:
            raise ValueError("Tool dimensions must be positive")
        if self.flute_length_mm > self.overall_length_mm:
            raise ValueError("Flute length cannot exceed overall length")
        if self.max_rpm <= 0 or self.max_feed_mm_min <= 0:
            raise ValueError("Tool speed and feed limits must be positive")


@dataclass(frozen=True)
class ToolAssembly:
    tool: CuttingTool
    holder_name: str
    gauge_length_mm: float
    holder_max_rpm: int

    def __post_init__(self) -> None:
        if not self.holder_name.strip():
            raise ValueError("Holder name is required")
        if self.gauge_length_mm <= 0 or self.holder_max_rpm <= 0:
            raise ValueError("Holder gauge length and RPM limit must be positive")


@dataclass(frozen=True)
class Stock:
    material: str
    x_mm: float
    y_mm: float
    z_mm: float
    allowance_mm: float = 0.0

    def __post_init__(self) -> None:
        if not self.material.strip():
            raise ValueError("Stock material is required")
        if min(self.x_mm, self.y_mm, self.z_mm) <= 0:
            raise ValueError("Stock dimensions must be positive")
        if self.allowance_mm < 0:
            raise ValueError("Stock allowance cannot be negative")


@dataclass(frozen=True)
class Feature:
    kind: FeatureKind
    identifier: str
    confidence: float | None
    source: str
    diameter_mm: float | None = None
    width_mm: float | None = None
    depth_mm: float | None = None
    tolerance_mm: float | None = None
    requires_review: bool = True

    def __post_init__(self) -> None:
        if not self.identifier.strip() or not self.source.strip():
            raise ValueError("Feature identifier and source provenance are required")
        if self.confidence is not None and not 0.0 <= self.confidence <= 1.0:
            raise ValueError("Feature confidence must be between 0 and 1 when supplied")
        for value in (self.diameter_mm, self.width_mm, self.depth_mm):
            if value is not None and value <= 0:
                raise ValueError("Feature dimensions must be positive when supplied")
        if self.tolerance_mm is not None and self.tolerance_mm <= 0:
            raise ValueError("Tolerance must be positive when supplied")
