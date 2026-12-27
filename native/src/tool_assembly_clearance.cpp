#include "forgepilot/tool_assembly_clearance.hpp"

#include <BRepCheck_Analyzer.hxx>

#include <stdexcept>
#include <utility>

namespace forgepilot::native {
ToolAssemblyClearanceReport check_tool_assembly_clearance(
    const ToolAssemblyGeometry& assembly,
    const RigidTransform& gauge_to_machine,
    const std::vector<NamedSolidObstacle>& obstacles,
    double required_clearance_mm
)
{
    if (assembly.assembly_name.empty() || assembly.revision.empty()) {
        throw std::invalid_argument("Tool assembly identity and revision are required");
    }
    if (assembly.coordinate_frame != "tool_gauge_plane" ||
        assembly.coordinate_convention !=
            "gauge_plane_origin_negative_z_toward_workpiece") {
        throw std::invalid_argument("Unsupported tool assembly coordinate frame");
    }
    if (obstacles.empty()) {
        throw std::invalid_argument("At least one static obstacle is required");
    }
    if (required_clearance_mm < 0.0 || !std::isfinite(required_clearance_mm)) {
        throw std::invalid_argument("Required clearance must be finite and non-negative");
    }

    ToolAssemblyClearanceReport report;
    report.assembly_name = assembly.assembly_name;
    report.assembly_revision = assembly.revision;
    report.checked_obstacle_count = obstacles.size();

    for (const auto& component : assembly.components) {
        if (component.role == ToolComponentRole::Cutter) {
            ++report.skipped_cutter_component_count;
            continue;
        }
        if (component.solid.IsNull() || !BRepCheck_Analyzer(component.solid).IsValid()) {
            throw std::invalid_argument(
                "Non-cutting tool component has null or invalid geometry: " +
                component.component);
        }

        ImportedSolidModel local_component;
        local_component.source_path =
            "tool-assembly:" + assembly.assembly_name + "/" + component.component;
        local_component.shape = component.solid;
        local_component.solid_count = 1;
        const auto machine_component =
            transform_solid_model(local_component, gauge_to_machine);
        ++report.checked_component_count;

        for (const auto& obstacle : obstacles) {
            if (obstacle.name.empty()) {
                throw std::invalid_argument("Static obstacle name is required");
            }
            const auto comparison = compare_solid_models(
                machine_component, obstacle.model, required_clearance_mm);
            report.pairs.push_back({
                component.component,
                tool_component_role_name(component.role),
                obstacle.name,
                comparison
            });
        }
    }

    if (report.checked_component_count == 0) {
        throw std::invalid_argument(
            "Tool assembly contains no non-cutting components to clearance-check");
    }
    report.all_pairs_clear = true;
    for (const auto& pair : report.pairs) {
        if (pair.comparison.relation != SolidRelation::Separated) {
            report.all_pairs_clear = false;
            break;
        }
    }
    return report;
}
}  // namespace forgepilot::native
