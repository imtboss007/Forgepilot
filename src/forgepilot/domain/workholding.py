"""Explicit work-coordinate and workholding geometry for setup review.

All positions and dimensions are millimetres. The WCS transform maps a point
from work coordinates into machine coordinates. Fixture envelopes are
axis-aligned keep-out boxes already expressed in machine coordinates.
"""
from __future__ import annotations

from dataclasses import dataclass
from math import isfinite

from .models import Stock

Vector3 = tuple[float, float, float]
Matrix3 = tuple[
    tuple[float, float, float],
    tuple[float, float, float],
    tuple[float, float, float],
]

IDENTITY_MATRIX: Matrix3 = (
    (1.0, 0.0, 0.0),
    (0.0, 1.0, 0.0),
    (0.0, 0.0, 1.0),
)


def _validate_vector(value: Vector3, label: str) -> None:
    if len(value) != 3 or not all(isfinite(float(item)) for item in value):
        raise ValueError(f"{label} must contain three finite numbers")


@dataclass(frozen=True)
class WorkCoordinateSystem:
    name: str
    origin_machine_mm: Vector3
    rotation_work_to_machine: Matrix3 = IDENTITY_MATRIX

    def __post_init__(self) -> None:
        if not self.name.strip():
            raise ValueError("WCS name is required")
        _validate_vector(self.origin_machine_mm, "WCS origin")
        if len(self.rotation_work_to_machine) != 3:
            raise ValueError("WCS rotation must be a 3x3 matrix")
        for row in self.rotation_work_to_machine:
            _validate_vector(row, "WCS rotation row")

        matrix = self.rotation_work_to_machine
        tolerance = 1e-6
        # Rows of an orthonormal rotation matrix must be unit and mutually orthogonal.
        for i in range(3):
            for j in range(3):
                dot = sum(matrix[i][k] * matrix[j][k] for k in range(3))
                expected = 1.0 if i == j else 0.0
                if abs(dot - expected) > tolerance:
                    raise ValueError("WCS rotation matrix must be orthonormal")
        determinant = (
            matrix[0][0] * (matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1])
            - matrix[0][1] * (matrix[1][0] * matrix[2][2] - matrix[1][2] * matrix[2][0])
            + matrix[0][2] * (matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0])
        )
        if abs(determinant - 1.0) > tolerance:
            raise ValueError("WCS rotation must be right-handed with determinant +1")

    def to_machine(self, point_work_mm: Vector3) -> Vector3:
        _validate_vector(point_work_mm, "Work-coordinate point")
        return tuple(
            self.origin_machine_mm[row]
            + sum(
                self.rotation_work_to_machine[row][column] * point_work_mm[column]
                for column in range(3)
            )
            for row in range(3)
        )  # type: ignore[return-value]


@dataclass(frozen=True)
class AxisAlignedEnvelope:
    """A named axis-aligned keep-out envelope in machine coordinates."""

    name: str
    minimum_machine_mm: Vector3
    maximum_machine_mm: Vector3

    def __post_init__(self) -> None:
        if not self.name.strip():
            raise ValueError("Envelope name is required")
        _validate_vector(self.minimum_machine_mm, "Envelope minimum")
        _validate_vector(self.maximum_machine_mm, "Envelope maximum")
        if any(
            self.minimum_machine_mm[i] >= self.maximum_machine_mm[i]
            for i in range(3)
        ):
            raise ValueError("Envelope minimum must be less than maximum on every axis")


@dataclass(frozen=True)
class WorkholdingSetup:
    setup_id: str
    wcs: WorkCoordinateSystem
    stock: Stock
    stock_origin_wcs_mm: Vector3
    fixture_keepouts: tuple[AxisAlignedEnvelope, ...] = ()
    clearance_mm: float = 0.0

    def __post_init__(self) -> None:
        if not self.setup_id.strip():
            raise ValueError("Setup ID is required")
        _validate_vector(self.stock_origin_wcs_mm, "Stock origin in WCS")
        if not isfinite(self.clearance_mm) or self.clearance_mm < 0:
            raise ValueError("Setup clearance must be finite and non-negative")
        names = [fixture.name.casefold() for fixture in self.fixture_keepouts]
        if len(names) != len(set(names)):
            raise ValueError("Fixture keep-out names must be unique within a setup")

    def stock_machine_aabb(self) -> AxisAlignedEnvelope:
        """Return a conservative machine-coordinate AABB around transformed stock."""
        x0, y0, z0 = self.stock_origin_wcs_mm
        corners = [
            self.wcs.to_machine((x0 + dx, y0 + dy, z0 + dz))
            for dx in (0.0, self.stock.x_mm)
            for dy in (0.0, self.stock.y_mm)
            for dz in (0.0, self.stock.z_mm)
        ]
        minimum = tuple(min(point[axis] for point in corners) for axis in range(3))
        maximum = tuple(max(point[axis] for point in corners) for axis in range(3))
        return AxisAlignedEnvelope(
            "stock_aabb",
            minimum,  # type: ignore[arg-type]
            maximum,  # type: ignore[arg-type]
        )
