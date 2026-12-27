"""Conservative static NC preflight checks; not a machine simulator."""

from .nc_preflight import Finding, Severity, preflight_nc

__all__ = ["Finding", "Severity", "preflight_nc"]
