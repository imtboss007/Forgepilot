#include "forgepilot/tool_assembly_sweep_clearance.hpp"

#include <BRepPrimAPI_MakeBox.hxx>
#include <gp_Pnt.hxx>

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace forgepilot::native;

ImportedSolidModel box(const std::string& name, double x, double y, double z,
                       double dx, double dy, double dz)
{
    ImportedSolidModel model;
    model.source_path = name;
    model.shape = BRepPrimAPI_MakeBox(gp_Pnt(x, y, z), dx, dy, dz).Shape();
    model.solid_count = 1;
    return model;
}

ToolAssemblyGeometry assembly()
{
    ToolAssemblyEnvelopeSpec spec;
    spec.assembly_name = "sweep-test-assembly";
    spec.gauge_length_mm = 100.0;
    spec.revision = "sweep-test-r1";
    spec.segments = {
        {"holder", ToolComponentRole::Holder, 10.0, -20.0, -10.0, "test dimensions"},
        {"shank", ToolComponentRole::Shank, 3.0, -30.0, -20.0, "test dimensions"},
        {"cutter", ToolComponentRole::Cutter, 3.0, -40.0, -30.0, "test dimensions"}
    };
    return build_tool_assembly_geometry(spec);
}

ToolGaugePlanePath path(std::vector<std::array<double, 3>> points)
{
    ToolGaugePlanePath result;
    result.path_id = "test-linear-path";
    result.source = "unit-test-pose-fixture";
    result.waypoints_machine_mm = std::move(points);
    return result;
}

void test_intermediate_collision_between_clear_endpoints_is_found()
{
    const auto result = check_tool_assembly_swept_clearance(
        assembly(), path({{0.0, 0.0, 0.0}, {20.0, 0.0, 0.0}}),
        {{"mid-path-clamp", box("clamp", 9.5, 9.5, -16.0, 1.0, 1.0, 2.0)}}, 0.5);
    if (result.swept_segment_count != 1 || result.checked_component_count != 2 ||
        result.skipped_cutter_component_count != 1 || result.pairs.size() != 2 ||
        result.all_pairs_clear ||
        result.pairs.front().comparison.relation != SolidRelation::Interference)
        throw std::runtime_error("Intermediate swept-envelope interference was not detected");
}

void test_axial_translation_expands_swept_interval()
{
    const auto result = check_tool_assembly_swept_clearance(
        assembly(), path({{0.0, 0.0, 0.0}, {0.0, 0.0, 10.0}}),
        {{"axial-guard", box("guard", -1.0, -1.0, -6.0, 2.0, 2.0, 1.0)}}, 0.1);
    if (result.all_pairs_clear ||
        result.pairs.front().comparison.relation != SolidRelation::Interference)
        throw std::runtime_error("Axial movement was not included in swept interval");
}

void test_far_obstacle_remains_clear()
{
    const auto result = check_tool_assembly_swept_clearance(
        assembly(), path({{0.0, 0.0, 0.0}, {20.0, 0.0, 0.0}, {40.0, 0.0, 0.0}}),
        {{"remote-fixture", box("fixture", 100.0, 100.0, -20.0, 5.0, 5.0, 5.0)}}, 1.0);
    if (!result.all_pairs_clear || result.swept_segment_count != 2 || result.pairs.size() != 4)
        throw std::runtime_error("Remote obstacle was not reported clear across path segments");
}

void test_single_waypoint_checks_static_pose()
{
    const auto result = check_tool_assembly_swept_clearance(
        assembly(), path({{0.0, 0.0, 0.0}}),
        {{"clamp", box("clamp", 8.0, -1.0, -20.0, 4.0, 2.0, 10.0)}}, 0.0);
    if (result.swept_segment_count != 1 || result.all_pairs_clear ||
        result.pairs.front().comparison.relation != SolidRelation::Interference)
        throw std::runtime_error("Single-pose path did not perform a static check");
}

void test_non_machine_frame_is_rejected()
{
    auto invalid = path({{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}});
    invalid.coordinate_frame = "step_model_frame";
    bool rejected = false;
    try {
        (void)check_tool_assembly_swept_clearance(
            assembly(), invalid, {{"fixture", box("fixture", 100, 100, 100, 1, 1, 1)}}, 0.0);
    } catch (const std::invalid_argument&) { rejected = true; }
    if (!rejected) throw std::runtime_error("Unmapped coordinate frame was accepted");
}

void test_non_orthonormal_orientation_is_rejected()
{
    auto invalid = path({{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}});
    invalid.rotation_work_to_machine = {1.0, 0.2, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
    bool rejected = false;
    try {
        (void)check_tool_assembly_swept_clearance(
            assembly(), invalid, {{"fixture", box("fixture", 100, 100, 100, 1, 1, 1)}}, 0.0);
    } catch (const std::invalid_argument&) { rejected = true; }
    if (!rejected) throw std::runtime_error("Non-orthonormal tool orientation was accepted");
}

void test_left_handed_orientation_is_rejected()
{
    auto invalid = path({{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}});
    invalid.rotation_work_to_machine = {-1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
    bool rejected = false;
    try {
        (void)check_tool_assembly_swept_clearance(
            assembly(), invalid, {{"fixture", box("fixture", 100, 100, 100, 1, 1, 1)}}, 0.0);
    } catch (const std::invalid_argument&) { rejected = true; }
    if (!rejected) throw std::runtime_error("Left-handed tool orientation was accepted");
}

void test_empty_obstacle_set_is_rejected()
{
    bool rejected = false;
    try {
        (void)check_tool_assembly_swept_clearance(
            assembly(), path({{0.0, 0.0, 0.0}}), {}, 0.0);
    } catch (const std::invalid_argument&) { rejected = true; }
    if (!rejected) throw std::runtime_error("Empty obstacle set was treated as a clearance pass");
}

void test_negative_and_non_finite_clearance_are_rejected()
{
    const auto obstacles = std::vector<NamedSolidObstacle>{
        {"fixture", box("fixture", 100.0, 100.0, 100.0, 1.0, 1.0, 1.0)}};
    for (const double clearance : {-0.01, std::numeric_limits<double>::quiet_NaN(),
                                   std::numeric_limits<double>::infinity()}) {
        bool rejected = false;
        try {
            (void)check_tool_assembly_swept_clearance(
                assembly(), path({{0.0, 0.0, 0.0}}), obstacles, clearance);
        } catch (const std::invalid_argument&) { rejected = true; }
        if (!rejected)
            throw std::runtime_error("Invalid clearance tolerance was accepted");
    }
}

}  // namespace

int main()
{
    const std::vector<std::pair<const char*, void(*)()>> tests{
        {"intermediate swept collision", test_intermediate_collision_between_clear_endpoints_is_found},
        {"axial swept interval", test_axial_translation_expands_swept_interval},
        {"remote obstacle clearance", test_far_obstacle_remains_clear},
        {"single-pose static check", test_single_waypoint_checks_static_pose},
        {"coordinate-frame rejection", test_non_machine_frame_is_rejected},
        {"orientation validation", test_non_orthonormal_orientation_is_rejected},
        {"left-handed orientation rejection", test_left_handed_orientation_is_rejected},
        {"empty obstacle rejection", test_empty_obstacle_set_is_rejected},
        {"invalid clearance rejection", test_negative_and_non_finite_clearance_are_rejected}
    };
    std::size_t failures = 0;
    for (const auto& test : tests) {
        try {
            test.second();
            std::cout << "PASS: " << test.first << '\\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL: " << test.first << ": " << error.what() << '\\n';
        }
    }
    std::cout << tests.size() - failures << "/" << tests.size()
              << " tool-assembly swept-clearance tests passed\\n";
    return failures == 0 ? 0 : 1;
}
