#pragma once

#include <TopoDS_Solid.hxx>
#include <string>
#include <vector>

namespace forgepilot::native {
enum class ToolComponentRole { Cutter, Shank, Holder, Spindle };
const char* tool_component_role_name(ToolComponentRole role) noexcept;

struct AxialCylinderEnvelopeSpec {
    std::string component;
    ToolComponentRole role = ToolComponentRole::Cutter;
    double radius_mm = 0.0;
    double z_min_mm = 0.0;
    double z_max_mm = 0.0;
    std::string geometry_source;
};

struct ToolAssemblyEnvelopeSpec {
    std::string assembly_name;
    double gauge_length_mm = 0.0;
    std::vector<AxialCylinderEnvelopeSpec> segments;
    std::string revision;
    std::string coordinate_convention =
        "gauge_plane_origin_negative_z_toward_workpiece";
};

struct ToolAssemblyComponentGeometry {
    std::string component;
    ToolComponentRole role = ToolComponentRole::Cutter;
    double radius_mm = 0.0;
    double z_min_mm = 0.0;
    double z_max_mm = 0.0;
    std::string geometry_source;
    std::string assembly_revision;
    std::string geometry_type = "coaxial_cylinder_envelope";
    std::string accuracy_class =
        "declared_envelope_only_not_exact_component_cad";
    TopoDS_Solid solid;
};

struct ToolAssemblyGeometry {
    std::string assembly_name;
    double gauge_length_mm = 0.0;
    std::string revision;
    std::string coordinate_frame = "tool_gauge_plane";
    std::string coordinate_convention =
        "gauge_plane_origin_negative_z_toward_workpiece";
    std::vector<ToolAssemblyComponentGeometry> components;
};

// Build one independent OCCT solid per measured envelope section. Components
// are not fused, so identity and role remain addressable for later checks.
ToolAssemblyGeometry build_tool_assembly_geometry(
    const ToolAssemblyEnvelopeSpec& specification
);
}  // namespace forgepilot::native
