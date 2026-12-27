#include "forgepilot/tool_assembly_sweep_clearance.hpp"

#include <BRepCheck_Analyzer.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <Standard_Failure.hxx>
#include <TopoDS.hxx>
#include <gp_Ax2.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace forgepilot::native {
namespace {
constexpr double kRotationTolerance = 1.0e-6;

void validate_path(const ToolGaugePlanePath& path)
{
    if (path.path_id.empty() || path.path_id.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Swept toolpath id is required");
    }
    if (path.source.empty() || path.source.find_first_not_of(" \t\r\n") == std::string::npos) {
        throw std::invalid_argument("Swept toolpath source is required");
    }
    if (path.coordinate_frame != "machine_frame" ||
        path.pose_reference != "tool_gauge_plane" ||
        path.orientation_mode != "fixed") {
        throw std::invalid_argument(
            "Swept path must use machine_frame gauge-plane positions and fixed orientation");
    }
    if (path.waypoints_machine_mm.empty()) {
        throw std::invalid_argument("Swept toolpath must contain at least one gauge-plane waypoint");
    }
    for (const auto& point : path.waypoints_machine_mm) {
        for (double value : point) {
            if (!std::isfinite(value)) {
                throw std::invalid_argument("Swept toolpath waypoint contains a non-finite coordinate");
            }
        }
    }
    for (double value : path.rotation_work_to_machine) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("Swept toolpath orientation contains a non-finite value");
        }
    }
    for (std::size_t row_a = 0; row_a < 3; ++row_a) {
        for (std::size_t row_b = 0; row_b < 3; ++row_b) {
            double dot = 0.0;
            for (std::size_t column = 0; column < 3; ++column) {
                dot += path.rotation_work_to_machine[row_a * 3 + column] *
                       path.rotation_work_to_machine[row_b * 3 + column];
            }
            const double expected = row_a == row_b ? 1.0 : 0.0;
            if (std::abs(dot - expected) > kRotationTolerance) {
                throw std::invalid_argument("Swept toolpath rotation must be orthonormal");
            }
        }
    }
    const auto& r = path.rotation_work_to_machine;
    const double determinant =
        r[0] * (r[4] * r[8] - r[5] * r[7]) -
        r[1] * (r[3] * r[8] - r[5] * r[6]) +
        r[2] * (r[3] * r[7] - r[4] * r[6]);
    if (std::abs(determinant - 1.0) > kRotationTolerance) {
        throw std::invalid_argument("Swept toolpath rotation must be right-handed with determinant +1");
    }
}

std::array<double, 3> machine_delta_to_tool_local(
    const std::array<double, 9>& rotation,
    const std::array<double, 3>& delta)
{
    // The supplied matrix maps tool-local vectors to machine coordinates.
    // Its inverse is the transpose because validation requires a pure rotation.
    return {
        rotation[0] * delta[0] + rotation[3] * delta[1] + rotation[6] * delta[2],
        rotation[1] * delta[0] + rotation[4] * delta[1] + rotation[7] * delta[2],
        rotation[2] * delta[0] + rotation[5] * delta[1] + rotation[8] * delta[2]
    };
}

ImportedSolidModel make_swept_component(
    const ToolAssemblyGeometry& assembly,
    const ToolAssemblyComponentGeometry& component,
    const ToolGaugePlanePath& path,
    const std::array<double, 3>& start,
    const std::array<double, 3>& delta_local,
    std::size_t segment_index)
{
    const double radial_travel = std::hypot(delta_local[0], delta_local[1]);
    const double radial_bound = component.radius_mm + radial_travel;
    const double z_min = component.z_min_mm + std::min(0.0, delta_local[2]);
    const double z_max = component.z_max_mm + std::max(0.0, delta_local[2]);
    const double height = z_max - z_min;
    if (!std::isfinite(radial_bound) || !std::isfinite(height) ||
        radial_bound <= 0.0 || height <= 0.0) {
        throw std::invalid_argument("Invalid conservative swept tool component envelope");
    }

    const gp_Ax2 axis(gp_Pnt(0.0, 0.0, z_min), gp_Dir(0.0, 0.0, 1.0));
    BRepPrimAPI_MakeCylinder cylinder(axis, radial_bound, height);
    cylinder.Build();
    if (!cylinder.IsDone() || cylinder.Shape().IsNull() ||
        !BRepCheck_Analyzer(cylinder.Shape()).IsValid()) {
        throw std::runtime_error(
            "Could not build conservative swept envelope for component: " +
            component.component);
    }

    ImportedSolidModel local_model;
    local_model.source_path =
        "swept-tool-assembly:" + assembly.assembly_name + "/" + component.component +
        "/segment-" + std::to_string(segment_index);
    local_model.shape = cylinder.Shape();
    local_model.solid_count = 1;

    RigidTransform transform;
    transform.rotation = path.rotation_work_to_machine;
    transform.translation_mm = start;
    transform.source = path.source + ":gauge-plane-waypoint-" + std::to_string(segment_index);
    return transform_solid_model(local_model, transform);
}
}  // namespace

SweptToolClearanceReport check_tool_assembly_swept_clearance(
    const ToolAssemblyGeometry& assembly,
    const ToolGaugePlanePath& path,
    const std::vector<NamedSolidObstacle>& obstacles,
    double required_clearance_mm)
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
    if (!std::isfinite(required_clearance_mm) || required_clearance_mm < 0.0) {
        throw std::invalid_argument("Required clearance must be finite and non-negative");
    }
    validate_path(path);

    SweptToolClearanceReport report;
    report.assembly_name = assembly.assembly_name;
    report.assembly_revision = assembly.revision;
    report.path_id = path.path_id;
    report.checked_obstacle_count = obstacles.size();
    report.swept_segment_count =
        std::max<std::size_t>(1, path.waypoints_machine_mm.size() - 1);

    std::vector<std::array<double, 3>> deltas;
    if (path.waypoints_machine_mm.size() == 1) {
        deltas.push_back({0.0, 0.0, 0.0});
    } else {
        deltas.reserve(path.waypoints_machine_mm.size() - 1);
        for (std::size_t index = 0; index + 1 < path.waypoints_machine_mm.size(); ++index) {
            const auto& first = path.waypoints_machine_mm[index];
            const auto& second = path.waypoints_machine_mm[index + 1];
            const std::array<double, 3> machine_delta{
                second[0] - first[0], second[1] - first[1], second[2] - first[2]
            };
            deltas.push_back(
                machine_delta_to_tool_local(path.rotation_work_to_machine, machine_delta));
        }
    }

    for (const auto& component : assembly.components) {
        if (component.role == ToolComponentRole::Cutter) {
            ++report.skipped_cutter_component_count;
            continue;
        }
        if (component.solid.IsNull() || !BRepCheck_Analyzer(component.solid).IsValid()) {
            throw std::invalid_argument(
                "Non-cutting component has null or invalid geometry: " + component.component);
        }
        ++report.checked_component_count;

        for (std::size_t segment = 0; segment < deltas.size(); ++segment) {
            const auto& start = path.waypoints_machine_mm[
                path.waypoints_machine_mm.size() == 1 ? 0 : segment];
            const auto swept = make_swept_component(
                assembly, component, path, start, deltas[segment], segment);
            for (const auto& obstacle : obstacles) {
                if (obstacle.name.empty()) {
                    throw std::invalid_argument("Static obstacle name is required");
                }
                const auto comparison = compare_solid_models(
                    swept, obstacle.model, required_clearance_mm);
                report.pairs.push_back({
                    component.component,
                    tool_component_role_name(component.role),
                    obstacle.name,
                    segment,
                    comparison
                });
            }
        }
    }

    if (report.checked_component_count == 0) {
        throw std::invalid_argument(
            "Tool assembly contains no non-cutting components to sweep-check");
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
