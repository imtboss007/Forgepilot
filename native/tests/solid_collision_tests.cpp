#include "forgepilot/solid_collision.hpp"

#include <BRepPrimAPI_MakeBox.hxx>
#include <gp_Pnt.hxx>

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using forgepilot::native::ImportedSolidModel;
using forgepilot::native::SolidRelation;
using forgepilot::native::compare_solid_models;

ImportedSolidModel model(
    const std::string& name,
    double x,
    double y = 0.0,
    double z = 0.0,
    double sx = 10.0,
    double sy = 10.0,
    double sz = 10.0
)
{
    ImportedSolidModel result;
    result.source_path = name;
    result.shape = BRepPrimAPI_MakeBox(gp_Pnt(x, y, z), sx, sy, sz).Shape();
    result.solid_count = 1;
    return result;
}

struct TestCase {
    const char* name;
    void (*run)();
};

void test_positive_volume_interference()
{
    const auto stock = model("stock", 0.0);
    const auto fixture = model("fixture", 9.0);
    const auto result = compare_solid_models(stock, fixture, 2.0);
    if (result.relation != SolidRelation::Interference ||
        std::abs(result.intersection_volume_mm3 - 100.0) > 1.0e-5) {
        throw std::runtime_error("Expected 100 mm3 positive overlap");
    }
}

void test_touching_solids_are_not_reported_separated()
{
    const auto stock = model("stock", 0.0);
    const auto fixture = model("fixture", 10.0);
    const auto result = compare_solid_models(stock, fixture, 1.0);
    if (result.relation != SolidRelation::Touching ||
        result.minimum_distance_mm > 1.0e-6) {
        throw std::runtime_error("Expected touching solids");
    }
}

void test_clearance_shortfall_is_detected()
{
    const auto stock = model("stock", 0.0);
    const auto fixture = model("fixture", 10.5);
    const auto result = compare_solid_models(stock, fixture, 1.0);
    if (result.relation != SolidRelation::ClearanceShortfall ||
        std::abs(result.minimum_distance_mm - 0.5) > 1.0e-5) {
        throw std::runtime_error("Expected 0.5 mm clearance shortfall");
    }
}

void test_sufficient_clearance_is_separated()
{
    const auto stock = model("stock", 0.0);
    const auto fixture = model("fixture", 12.0);
    const auto result = compare_solid_models(stock, fixture, 1.0);
    if (result.relation != SolidRelation::Separated ||
        std::abs(result.minimum_distance_mm - 2.0) > 1.0e-5) {
        throw std::runtime_error("Expected 2 mm separation");
    }
}

void test_negative_clearance_is_rejected()
{
    const auto stock = model("stock", 0.0);
    const auto fixture = model("fixture", 20.0);
    bool rejected = false;
    try {
        (void)compare_solid_models(stock, fixture, -0.1);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    if (!rejected) {
        throw std::runtime_error("Negative clearance was not rejected");
    }
}

void test_missing_solid_shape_is_rejected()
{
    ImportedSolidModel empty;
    empty.source_path = "empty";
    bool rejected = false;
    try {
        (void)compare_solid_models(empty, model("fixture", 20.0), 0.0);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    if (!rejected) {
        throw std::runtime_error("Empty solid model was not rejected");
    }
}

}  // namespace

int main()
{
    const std::vector<TestCase> tests{
        {"positive-volume interference", test_positive_volume_interference},
        {"touching solids", test_touching_solids_are_not_reported_separated},
        {"clearance shortfall", test_clearance_shortfall_is_detected},
        {"sufficient clearance", test_sufficient_clearance_is_separated},
        {"negative clearance rejection", test_negative_clearance_is_rejected},
        {"empty model rejection", test_missing_solid_shape_is_rejected},
    };

    std::size_t failures = 0;
    for (const auto& test : tests) {
        try {
            test.run();
            std::cout << "PASS: " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "FAIL: " << test.name << ": " << error.what() << '\n';
        }
    }

    std::cout << tests.size() - failures << "/" << tests.size()
              << " solid-collision tests passed\n";
    return failures == 0 ? 0 : 1;
}
