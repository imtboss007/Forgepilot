#include "forgepilot/tool_assembly_clearance.hpp"

#include <BRepPrimAPI_MakeBox.hxx>
#include <gp_Pnt.hxx>

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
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
    spec.assembly_name = "clearance-test-assembly";
    spec.gauge_length_mm = 100.0;
    spec.revision = "test-r1";
    spec.segments = {
        {"holder", ToolComponentRole::Holder, 10.0, -20.0, -10.0, "test dimensions"},
        {"shank", ToolComponentRole::Shank, 3.0, -30.0, -20.0, "test dimensions"},
        {"cutter", ToolComponentRole::Cutter, 3.0, -40.0, -30.0, "test dimensions"}
    };
    return build_tool_assembly_geometry(spec);
}

void test_holder_interference_is_reported()
{
    const auto result = check_tool_assembly_clearance(
        assembly(), RigidTransform{},
        {{"clamp", box("clamp", 8.0, -1.0, -20.0, 4.0, 2.0, 10.0)}}, 1.0);
    if (result.checked_component_count != 2 ||
        result.skipped_cutter_component_count != 1 ||
        result.pairs.size() != 2 || result.all_pairs_clear ||
        result.pairs.front().component != "holder" ||
        result.pairs.front().comparison.relation != SolidRelation::Interference) {
        throw std::runtime_error("Holder interference was not reported or cutter was not excluded");
    }
}

void test_transform_and_clearance_shortfall_are_reported()
{
    RigidTransform gauge_to_machine;
    gauge_to_machine.translation_mm = {100.0, 0.0, 0.0};
    const auto result = check_tool_assembly_clearance(
        assembly(), gauge_to_machine,
        {{"guard", box("guard", 110.5, -1.0, -20.0, 2.0, 2.0, 10.0)}}, 1.0);
    if (result.all_pairs_clear ||
        result.pairs.front().comparison.relation != SolidRelation::ClearanceShortfall ||
        std::abs(result.pairs.front().comparison.minimum_distance_mm - 0.5) > 1.0e-5) {
        throw std::runtime_error("Gauge-to-machine transform or 0.5 mm clearance shortfall failed");
    }
}

void test_clear_components_are_reported_clear()
{
    const auto result = check_tool_assembly_clearance(
        assembly(), RigidTransform{},
        {{"fixture", box("fixture", 20.0, 20.0, -20.0, 5.0, 5.0, 10.0)}}, 1.0);
    if (!result.all_pairs_clear || result.pairs.size() != 2) {
        throw std::runtime_error("Separated non-cutting components were not reported clear");
    }
}

}  // namespace

int main()
{
    const std::vector<std::pair<const char*, void(*)()>> tests{
        {"holder interference", test_holder_interference_is_reported},
        {"gauge transform and clearance shortfall", test_transform_and_clearance_shortfall_are_reported},
        {"clear non-cutting components", test_clear_components_are_reported_clear}
    };
    std::size_t failures = 0;
    for (const auto& test : tests) {
        try {
            test.second();
            std::cout << "PASS: " << test.first << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL: " << test.first << ": " << error.what() << '\n';
        }
    }
    std::cout << tests.size() - failures << "/" << tests.size()
              << " tool-assembly clearance tests passed\n";
    return failures == 0 ? 0 : 1;
}
