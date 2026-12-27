#include "forgepilot/tool_assembly_geometry.hpp"

#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using forgepilot::native::ToolAssemblyEnvelopeSpec;
using forgepilot::native::ToolAssemblyGeometry;
using forgepilot::native::ToolComponentRole;
using forgepilot::native::build_tool_assembly_geometry;

ToolAssemblyEnvelopeSpec specification()
{
    ToolAssemblyEnvelopeSpec result;
    result.assembly_name = "CI measured tool assembly";
    result.gauge_length_mm = 100.0;
    result.revision = "ci-synthetic-rev-1";
    result.segments = {
        {"holder_body", ToolComponentRole::Holder, 25.0, -60.0, -10.0,
         "synthetic CI envelope fixture"},
        {"shank", ToolComponentRole::Shank, 5.0, -75.0, -60.0,
         "synthetic CI envelope fixture"},
        {"cutter", ToolComponentRole::Cutter, 5.0, -100.0, -75.0,
         "synthetic CI envelope fixture"},
    };
    return result;
}

void expect_rejected(const ToolAssemblyEnvelopeSpec& value, const std::string& label)
{
    bool rejected = false;
    try {
        (void)build_tool_assembly_geometry(value);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    if (!rejected) throw std::runtime_error(label + " was not rejected");
}

void test_builds_separate_valid_component_solids()
{
    const ToolAssemblyGeometry geometry = build_tool_assembly_geometry(specification());
    if (geometry.components.size() != 3) {
        throw std::runtime_error("Expected one solid for each of three declared components");
    }
    if (geometry.coordinate_frame != "tool_gauge_plane" ||
        geometry.revision != "ci-synthetic-rev-1") {
        throw std::runtime_error("Assembly frame or revision provenance was not preserved");
    }

    const auto& holder = geometry.components[0];
    const auto& shank = geometry.components[1];
    const auto& cutter = geometry.components[2];
    if (holder.component != "holder_body" ||
        holder.role != ToolComponentRole::Holder ||
        holder.geometry_source != "synthetic CI envelope fixture" ||
        holder.assembly_revision != "ci-synthetic-rev-1") {
        throw std::runtime_error("Holder identity or provenance was not preserved");
    }
    if (std::abs(holder.radius_mm - 25.0) > 1.0e-12 ||
        std::abs(holder.z_min_mm + 60.0) > 1.0e-12 ||
        std::abs(holder.z_max_mm + 10.0) > 1.0e-12) {
        throw std::runtime_error("Holder dimensions were not preserved");
    }
    if (shank.role != ToolComponentRole::Shank ||
        cutter.role != ToolComponentRole::Cutter) {
        throw std::runtime_error("Tool component roles were not preserved");
    }
    for (const auto& component : geometry.components) {
        if (component.solid.IsNull() ||
            component.geometry_type != "coaxial_cylinder_envelope" ||
            component.accuracy_class != "declared_envelope_only_not_exact_component_cad") {
            throw std::runtime_error("Native shape or accuracy classification is missing");
        }
    }

    GProp_GProps properties;
    BRepGProp::VolumeProperties(holder.solid, properties);
    const double expected = std::acos(-1.0) * 25.0 * 25.0 * 50.0;
    if (std::abs(properties.Mass() - expected) > 1.0e-6) {
        throw std::runtime_error("Holder B-rep volume does not match declared dimensions");
    }
}

void test_rejects_missing_component_source()
{
    auto value = specification();
    value.segments[0].geometry_source.clear();
    expect_rejected(value, "missing geometry source");
}

void test_rejects_duplicate_component_names()
{
    auto value = specification();
    value.segments[1].component = value.segments[0].component;
    expect_rejected(value, "duplicate component names");
}

void test_rejects_non_finite_dimensions()
{
    auto value = specification();
    value.segments[0].radius_mm = std::numeric_limits<double>::infinity();
    expect_rejected(value, "infinite radius");
}

void test_rejects_non_positive_radius()
{
    auto value = specification();
    value.segments[0].radius_mm = 0.0;
    expect_rejected(value, "zero radius");
}

void test_rejects_invalid_axial_limits()
{
    auto value = specification();
    value.segments[0].z_min_mm = -10.0;
    value.segments[0].z_max_mm = -10.0;
    expect_rejected(value, "zero segment height");
}

void test_rejects_segment_beyond_gauge_length()
{
    auto value = specification();
    value.segments[2].z_min_mm = -101.0;
    expect_rejected(value, "segment beyond gauge length");
}

void test_rejects_segment_above_gauge_plane()
{
    auto value = specification();
    value.segments[0].z_max_mm = 0.1;
    expect_rejected(value, "segment above gauge plane");
}

void test_rejects_empty_segments_and_unsupported_frame()
{
    auto empty = specification();
    empty.segments.clear();
    expect_rejected(empty, "empty assembly");

    auto frame = specification();
    frame.coordinate_convention = "unknown_frame";
    expect_rejected(frame, "unsupported coordinate frame");
}

struct TestCase {
    const char* name;
    void (*run)();
};
}  // namespace

int main()
{
    const std::vector<TestCase> tests{
        {"separate valid component solids and provenance", test_builds_separate_valid_component_solids},
        {"missing geometry source", test_rejects_missing_component_source},
        {"duplicate component names", test_rejects_duplicate_component_names},
        {"non-finite dimensions", test_rejects_non_finite_dimensions},
        {"non-positive radius", test_rejects_non_positive_radius},
        {"invalid axial limits", test_rejects_invalid_axial_limits},
        {"gauge length limit", test_rejects_segment_beyond_gauge_length},
        {"gauge plane limit", test_rejects_segment_above_gauge_plane},
        {"empty segments and unsupported frame", test_rejects_empty_segments_and_unsupported_frame},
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
              << " tool-assembly geometry tests passed\n";
    return failures == 0 ? 0 : 1;
}
