#include "forgepilot/tool_assembly_geometry.hpp"

#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <GProp_GProps.hxx>
#include <Standard_Failure.hxx>
#include <TopoDS.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>

namespace forgepilot::native {
namespace {
constexpr double kGeometryTolerance = 1.0e-9;

void validate_specification(const ToolAssemblyEnvelopeSpec& specification)
{
    if (specification.assembly_name.empty() ||
        specification.assembly_name.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Tool assembly name is required");
    }
    if (specification.revision.empty() ||
        specification.revision.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Tool assembly revision is required");
    }
    if (!std::isfinite(specification.gauge_length_mm) ||
        specification.gauge_length_mm <= 0.0) {
        throw std::invalid_argument("Gauge length must be finite and positive");
    }
    if (specification.coordinate_convention !=
        "gauge_plane_origin_negative_z_toward_workpiece") {
        throw std::invalid_argument("Unsupported tool assembly coordinate convention");
    }
    if (specification.segments.empty()) {
        throw std::invalid_argument("At least one measured tool-envelope segment is required");
    }

    std::unordered_set<std::string> component_names;
    for (const auto& segment : specification.segments) {
        if (segment.component.empty() ||
            segment.component.find_first_not_of(" \t\r\n") == std::string::npos) {
            throw std::invalid_argument("Tool-envelope component identity is required");
        }
        if (segment.geometry_source.empty() ||
            segment.geometry_source.find_first_not_of(" \t\r\n") == std::string::npos) {
            throw std::invalid_argument("Tool-envelope geometry source is required");
        }
        if (!component_names.insert(segment.component).second) {
            throw std::invalid_argument(
                "Tool-envelope component identities must be unique: " + segment.component);
        }
        if (!std::isfinite(segment.radius_mm) ||
            !std::isfinite(segment.z_min_mm) ||
            !std::isfinite(segment.z_max_mm)) {
            throw std::invalid_argument("Tool-envelope dimensions must be finite");
        }
        if (segment.radius_mm <= 0.0) {
            throw std::invalid_argument("Tool-envelope radius must be positive");
        }
        if (segment.z_min_mm >= segment.z_max_mm) {
            throw std::invalid_argument("Tool-envelope z_min must be below z_max");
        }
        if (segment.z_min_mm < -specification.gauge_length_mm - kGeometryTolerance) {
            throw std::invalid_argument(
                "Tool-envelope segment extends beyond the declared gauge length");
        }
        if (segment.z_max_mm > 0.0) {
            throw std::invalid_argument(
                "Tool-envelope segment extends above the gauge plane; "
                "this contract requires a separately defined spindle frame");
        }
    }
}
}  // namespace

const char* tool_component_role_name(ToolComponentRole role) noexcept
{
    switch (role) {
        case ToolComponentRole::Cutter: return "cutter";
        case ToolComponentRole::Shank: return "shank";
        case ToolComponentRole::Holder: return "holder";
        case ToolComponentRole::Spindle: return "spindle";
    }
    return "unknown";
}

ToolAssemblyGeometry build_tool_assembly_geometry(
    const ToolAssemblyEnvelopeSpec& specification
)
{
    validate_specification(specification);

    ToolAssemblyGeometry result;
    result.assembly_name = specification.assembly_name;
    result.gauge_length_mm = specification.gauge_length_mm;
    result.revision = specification.revision;
    result.coordinate_convention = specification.coordinate_convention;
    result.components.reserve(specification.segments.size());

    try {
        for (const auto& segment : specification.segments) {
            const gp_Ax2 axis(
                gp_Pnt(0.0, 0.0, segment.z_min_mm),
                gp_Dir(0.0, 0.0, 1.0)
            );
            BRepPrimAPI_MakeCylinder operation(
                axis,
                segment.radius_mm,
                segment.z_max_mm - segment.z_min_mm
            );
            operation.Build();
            if (!operation.IsDone() || operation.Shape().IsNull()) {
                throw std::runtime_error(
                    "OpenCASCADE could not build tool-envelope component: " +
                    segment.component);
            }

            const TopoDS_Shape shape = operation.Shape();
            if (shape.ShapeType() != TopAbs_SOLID) {
                throw std::runtime_error(
                    "OpenCASCADE did not return a solid for component: " +
                    segment.component);
            }
            const TopoDS_Solid solid = TopoDS::Solid(shape);
            if (!BRepCheck_Analyzer(solid).IsValid()) {
                throw std::runtime_error(
                    "Generated tool-envelope solid is invalid: " + segment.component);
            }

            GProp_GProps properties;
            BRepGProp::VolumeProperties(solid, properties);
            const double expected_volume =
                std::acos(-1.0) * segment.radius_mm * segment.radius_mm *
                (segment.z_max_mm - segment.z_min_mm);
            const double actual_volume = std::abs(properties.Mass());
            const double allowed_error = std::max(1.0e-8, expected_volume * 1.0e-8);
            if (!std::isfinite(actual_volume) ||
                std::abs(actual_volume - expected_volume) > allowed_error) {
                throw std::runtime_error(
                    "Generated tool-envelope volume failed validation: " +
                    segment.component);
            }

            ToolAssemblyComponentGeometry component;
            component.component = segment.component;
            component.role = segment.role;
            component.radius_mm = segment.radius_mm;
            component.z_min_mm = segment.z_min_mm;
            component.z_max_mm = segment.z_max_mm;
            component.geometry_source = segment.geometry_source;
            component.assembly_revision = specification.revision;
            component.solid = solid;
            result.components.push_back(std::move(component));
        }
    } catch (const Standard_Failure& failure) {
        const char* message = failure.GetMessageString();
        throw std::runtime_error(
            std::string("OpenCASCADE tool-envelope construction failed: ") +
            (message != nullptr ? message : "unknown OpenCASCADE failure"));
    }

    return result;
}
}  // namespace forgepilot::native
