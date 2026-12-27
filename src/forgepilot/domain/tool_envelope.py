"""Explicit operator-supplied axial tool assembly envelopes.

These cylinders are declared envelope descriptors, not CAD solids and not
collision certificates. Z is measured from the gauge plane; negative Z points
toward the workpiece. Geometry is never inferred from a holder name.
"""
from __future__ import annotations

from dataclasses import dataclass
from math import isfinite
from typing import Literal

EnvelopeRole = Literal["cutter", "shank", "holder", "spindle"]


@dataclass(frozen=True)
class AxialCylinderEnvelope:
    """A coaxial cylindrical envelope segment relative to the gauge plane."""

    component: str
    role: EnvelopeRole
    radius_mm: float
    z_min_mm: float
    z_max_mm: float
    source: str

    def __post_init__(self) -> None:
        if not self.component.strip() or not self.source.strip():
            raise ValueError("Envelope component and geometry source are required")
        if self.role not in ("cutter", "shank", "holder", "spindle"):
            raise ValueError("Unsupported tool-envelope role")
        values = (self.radius_mm, self.z_min_mm, self.z_max_mm)
        if not all(isfinite(value) for value in values):
            raise ValueError("Tool-envelope dimensions must be finite")
        if self.radius_mm <= 0:
            raise ValueError("Tool-envelope radius must be positive")
        if self.z_min_mm >= self.z_max_mm:
            raise ValueError("Tool-envelope z_min must be below z_max")
        if self.z_max_mm > 0:
            raise ValueError(
                "Envelope must not extend above the gauge plane; model spindle geometry separately"
            )


@dataclass(frozen=True)
class ToolAssemblyEnvelope:
    """Operator-supplied coaxial envelope, with no guessed holder dimensions."""

    assembly_name: str
    gauge_length_mm: float
    segments: tuple[AxialCylinderEnvelope, ...]
    revision: str
    coordinate_convention: str = "gauge_plane_origin_negative_z_toward_workpiece"
    tool_number: int | None = None
    tool_id: str | None = None

    def __post_init__(self) -> None:
        if not self.assembly_name.strip() or not self.revision.strip():
            raise ValueError("Assembly name and geometry revision are required")
        if not isfinite(self.gauge_length_mm) or self.gauge_length_mm <= 0:
            raise ValueError("Gauge length must be a finite positive millimetre value")
        if not self.segments:
            raise ValueError("At least one measured envelope segment is required")
        if self.coordinate_convention != "gauge_plane_origin_negative_z_toward_workpiece":
            raise ValueError("Unsupported tool-envelope coordinate convention")
        if any(segment.z_min_mm < -self.gauge_length_mm for segment in self.segments):
            raise ValueError("Envelope extends beyond the declared gauge length")
        names = [segment.component for segment in self.segments]
        if len(names) != len(set(names)):
            raise ValueError("Envelope component names must be unique")
        if (self.tool_number is None) != (self.tool_id is None):
            raise ValueError("Tool number and tool id must be supplied together")
        if self.tool_number is not None and self.tool_number < 1:
            raise ValueError("Tool number must be positive")
        if self.tool_id is not None and not self.tool_id.strip():
            raise ValueError("Tool id must not be empty")

    @property
    def maximum_radius_mm(self) -> float:
        return max(segment.radius_mm for segment in self.segments)

    @property
    def minimum_z_mm(self) -> float:
        return min(segment.z_min_mm for segment in self.segments)

    @property
    def cutter_tip_z_mm(self) -> float:
        cutters = [segment.z_min_mm for segment in self.segments if segment.role == "cutter"]
        if not cutters:
            raise ValueError("A cutter envelope is required to derive the cutting-end reference")
        return min(cutters)

    def to_native_payload(self) -> dict[str, object]:
        """Return the versioned JSON contract consumed by the native OCCT bridge."""
        geometry_type = "coaxial_cylinder_envelope"
        accuracy_class = "declared_envelope_only_not_exact_component_cad"
        payload: dict[str, object] = {
            "schema_version": 1,
            "assembly_name": self.assembly_name,
            "gauge_length_mm": self.gauge_length_mm,
            "revision": self.revision,
            "units": "mm",
            "coordinate_frame": "tool_gauge_plane",
            "coordinate_convention": self.coordinate_convention,
            "geometry_type": geometry_type,
            "accuracy_class": accuracy_class,
            "segments": [
                {
                    "component": segment.component,
                    "role": segment.role,
                    "radius_mm": segment.radius_mm,
                    "z_min_mm": segment.z_min_mm,
                    "z_max_mm": segment.z_max_mm,
                    "source": segment.source,
                    "geometry_type": geometry_type,
                    "accuracy_class": accuracy_class,
                }
                for segment in self.segments
            ],
        }
        if self.tool_number is not None and self.tool_id is not None:
            payload["tool_number"] = self.tool_number
            payload["tool_id"] = self.tool_id
        return payload
