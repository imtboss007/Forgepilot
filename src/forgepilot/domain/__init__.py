"""Typed domain models for machines, tools, stock and recognized features."""

from .models import (
    AxisLimits,
    CuttingTool,
    Feature,
    FeatureKind,
    MachineProfile,
    Stock,
    ToolAssembly,
)
from .tool_envelope import AxialCylinderEnvelope, ToolAssemblyEnvelope
from .workholding import AxisAlignedEnvelope, WorkCoordinateSystem, WorkholdingSetup

__all__ = [
    "AxialCylinderEnvelope",
    "AxisAlignedEnvelope",
    "AxisLimits",
    "CuttingTool",
    "Feature",
    "FeatureKind",
    "MachineProfile",
    "Stock",
    "ToolAssembly",
    "ToolAssemblyEnvelope",
    "WorkCoordinateSystem",
    "WorkholdingSetup",
]
