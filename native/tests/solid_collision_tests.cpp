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
using forgepilot::native::RigidTransform;
using forgepilot::native::SolidRelation;
using forgepilot::native::compare_solid_models;
using forgepilot::native::transform_solid_model;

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

struct TestCase { const char* name; void (*run)(); };

void test_positive_volume_interference()
{
    const auto result = compare_solid_models(model("stock", 0.0), model("fixture", 9.0), 2.0);
    if (result.relation != SolidRelation::Interference ||
        std::abs(result.intersection_volume_mm3 - 100.0) > 1.0e-5) {
        throw std::runtime_error("Expected 100 mm3 positive overlap");
    }
}

void test_touching_solids_are_not_reported_separated()
{
    const auto result = compare_solid_models(model("stock", 0.0), model("fixture", 10.0), 1.0);
    if (result.relation != SolidRelation::Touching || result.minimum_distance_mm > 1.0e-6) {
        throw std::runtime_error("Expected touching solids");
    }
}

void test_clearance_shortfall_is_detected()
{
    const auto result = compare_solid_models(model("stock", 0.0), model("fixture", 10.5), 1.0);
    if (result.relation != SolidRelation::ClearanceShortfall ||
        std::abs(result.minimum_distance_mm - 0.5) > 1.0e-5) {
        throw std::runtime_error("Expected 0.5 mm clearance shortfall");
    }
}

void test_sufficient_clearance_is_separated()
{
    const auto result = compare_solid_models(model("stock", 0.0), model("fixture", 12.0), 1.0);
    if (result.relation != SolidRelation::Separated ||
        std::abs(result.minimum_distance_mm - 2.0) > 1.0e-5) {
        throw std::runtime_error("Expected 2 mm separation");
    }
}

void test_negative_clearance_is_rejected()
{
    bool rejected = false;
    try {
        (void)compare_solid_models(model("stock", 0.0), model("fixture", 20.0), -0.1);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    if (!rejected) throw std::runtime_error("Negative clearance was not rejected");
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
    if (!rejected) throw std::runtime_error("Empty solid model was not rejected");
}

void test_translation_transform_places_fixture_in_machine_frame()
{
    RigidTransform transform;
    transform.translation_mm = {-10.0, 0.0, 0.0};
    transform.source = "translation-test";
    const auto fixture = transform_solid_model(model("fixture-local", 20.0), transform);
    const auto result = compare_solid_models(model("stock", 0.0), fixture, 1.0);
    if (!fixture.transform_applied ||
        fixture.local_to_machine.source != "translation-test" ||
        result.relation != SolidRelation::Touching) {
        throw std::runtime_error("Translation transform was not applied correctly");
    }
}

void test_rotation_and_translation_transform_are_applied()
{
    RigidTransform transform;
    transform.rotation = {
        0.0, -1.0, 0.0,
        1.0,  0.0, 0.0,
        0.0,  0.0, 1.0,
    };
    transform.translation_mm = {10.0, -20.0, 0.0};
    const auto fixture = transform_solid_model(model("fixture-local", 20.0, 0.0), transform);
    const auto result = compare_solid_models(model("stock", 0.0), fixture, 0.0);
    if (result.relation != SolidRelation::Interference ||
        std::abs(result.intersection_volume_mm3 - 1000.0) > 1.0e-5) {
        throw std::runtime_error("Rotation and translation did not align the solids");
    }
}

void test_non_orthonormal_transform_is_rejected()
{
    RigidTransform transform;
    transform.rotation = {1.0, 0.2, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
    bool rejected = false;
    try {
        (void)transform_solid_model(model("fixture", 20.0), transform);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    if (!rejected) throw std::runtime_error("Non-orthonormal transform was not rejected");
}

void test_left_handed_transform_is_rejected()
{
    RigidTransform transform;
    transform.rotation = {-1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0};
    bool rejected = false;
    try {
        (void)transform_solid_model(model("fixture", 20.0), transform);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    if (!rejected) throw std::runtime_error("Left-handed transform was not rejected");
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
        {"translation transform", test_translation_transform_places_fixture_in_machine_frame},
        {"rotation plus translation", test_rotation_and_translation_transform_are_applied},
        {"non-orthonormal transform rejection", test_non_orthonormal_transform_is_rejected},
        {"left-handed transform rejection", test_left_handed_transform_is_rejected},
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
