#include "forgepilot/solid_collision.hpp"
#include "forgepilot/step_recognition.hpp"

#include <BRepAlgoAPI_Common.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRep_Builder.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <Standard_Failure.hxx>
#include <TopoDS_Compound.hxx>
#include <gp_Trsf.hxx>

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace forgepilot::native {
namespace {
constexpr double kGeometryToleranceMm = 1.0e-6;
constexpr double kIntersectionVolumeToleranceMm3 = 1.0e-6;
constexpr double kRotationTolerance = 1.0e-6;

void validate_model(const ImportedSolidModel& model, const char* label)
{
    if (model.shape.IsNull() || model.solid_count == 0) {
        throw std::invalid_argument(std::string(label) + " model contains no closed solids");
    }
    if (!BRepCheck_Analyzer(model.shape).IsValid()) {
        throw std::invalid_argument(std::string(label) + " model contains invalid B-rep geometry");
    }
}

double determinant(const std::array<double, 9>& r)
{
    return r[0] * (r[4] * r[8] - r[5] * r[7])
         - r[1] * (r[3] * r[8] - r[5] * r[6])
         + r[2] * (r[3] * r[7] - r[4] * r[6]);
}

void validate_transform(const RigidTransform& transform)
{
    for (double value : transform.rotation) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("Transform rotation contains a non-finite value");
        }
    }
    for (double value : transform.translation_mm) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("Transform translation contains a non-finite value");
        }
    }

    for (std::size_t row_a = 0; row_a < 3; ++row_a) {
        for (std::size_t row_b = 0; row_b < 3; ++row_b) {
            double dot = 0.0;
            for (std::size_t column = 0; column < 3; ++column) {
                dot += transform.rotation[row_a * 3 + column] *
                       transform.rotation[row_b * 3 + column];
            }
            const double expected = row_a == row_b ? 1.0 : 0.0;
            if (std::abs(dot - expected) > kRotationTolerance) {
                throw std::invalid_argument(
                    "Transform rotation must be orthonormal (no scale or shear)");
            }
        }
    }
    if (std::abs(determinant(transform.rotation) - 1.0) > kRotationTolerance) {
        throw std::invalid_argument(
            "Transform rotation must be right-handed with determinant +1");
    }
}

gp_Trsf to_occt_transform(const RigidTransform& transform)
{
    validate_transform(transform);
    gp_Trsf result;
    result.SetValues(
        transform.rotation[0], transform.rotation[1], transform.rotation[2],
        transform.translation_mm[0],
        transform.rotation[3], transform.rotation[4], transform.rotation[5],
        transform.translation_mm[1],
        transform.rotation[6], transform.rotation[7], transform.rotation[8],
        transform.translation_mm[2]
    );
    return result;
}
}  // namespace

RigidTransform read_rigid_transform_csv(const std::string& path)
{
    if (path.empty()) {
        throw std::invalid_argument("Transform file path must not be empty");
    }
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open transform file: " + path);
    }
    std::ostringstream contents;
    contents << input.rdbuf();
    std::string text = contents.str();
    for (char& character : text) {
        if (character == ',' || character == ';') character = ' ';
    }

    std::istringstream tokens(text);
    std::array<double, 12> values{};
    std::size_t count = 0;
    std::string token;
    while (tokens >> token) {
        std::size_t consumed = 0;
        double value = 0.0;
        try {
            value = std::stod(token, &consumed);
        } catch (const std::exception&) {
            throw std::invalid_argument("Transform file must contain only 12 numeric values: " + path);
        }
        if (consumed != token.size() || !std::isfinite(value)) {
            throw std::invalid_argument("Transform file contains an invalid or non-finite value: " + path);
        }
        if (count >= values.size()) {
            throw std::invalid_argument("Transform file must contain exactly 12 values: " + path);
        }
        values[count++] = value;
    }
    if (count != values.size()) {
        throw std::invalid_argument("Transform file must contain exactly 12 values: " + path);
    }

    RigidTransform transform;
    transform.rotation = {
        values[0], values[1], values[2],
        values[4], values[5], values[6],
        values[8], values[9], values[10]
    };
    transform.translation_mm = {values[3], values[7], values[11]};
    transform.source = path;
    validate_transform(transform);
    return transform;
}

ImportedSolidModel transform_solid_model(
    const ImportedSolidModel& model,
    const RigidTransform& local_to_machine
)
{
    validate_model(model, "Source");
    const gp_Trsf transform = to_occt_transform(local_to_machine);
    try {
        BRepBuilderAPI_Transform operation(model.shape, transform, Standard_True);
        operation.Build();
        if (!operation.IsDone() || operation.Shape().IsNull()) {
            throw std::runtime_error("OCCT could not apply the STEP local-to-machine transform");
        }
        ImportedSolidModel result = model;
        result.shape = operation.Shape();
        result.local_to_machine = local_to_machine;
        result.transform_applied = true;
        validate_model(result, "Transformed");
        return result;
    } catch (const Standard_Failure& failure) {
        const char* message = failure.GetMessageString();
        throw std::runtime_error(
            std::string("OCCT transform failed: ") +
            (message != nullptr ? message : "unknown OCCT failure"));
    }
}

ImportedSolidModel import_solid_step(const std::string& step_path)
{
    if (step_path.empty()) throw std::invalid_argument("STEP file path must not be empty");
    auto imported = import_step(step_path);
    if (!imported.ok()) {
        throw std::runtime_error("OpenAutoPath could not import STEP file: " + step_path);
    }

    BRep_Builder builder;
    TopoDS_Compound compound;
    builder.MakeCompound(compound);
    std::size_t solid_count = 0;
    for (const auto& unit : imported.model->units) {
        const TopoDS_Solid* solid = imported.indexer->solidForUnit(unit.unit_id);
        if (solid == nullptr) continue;
        if (!BRepCheck_Analyzer(*solid).IsValid()) {
            throw std::runtime_error(
                "STEP file contains an invalid solid: " + step_path + " (" + unit.unit_id + ")");
        }
        builder.Add(compound, *solid);
        ++solid_count;
    }
    if (solid_count == 0) {
        throw std::runtime_error("STEP file contains no closed solids: " + step_path);
    }

    ImportedSolidModel result;
    result.source_path = step_path;
    result.shape = compound;
    result.solid_count = solid_count;
    validate_model(result, "Imported STEP");
    return result;
}

ImportedSolidModel import_solid_step(
    const std::string& step_path,
    const RigidTransform& local_to_machine
)
{
    return transform_solid_model(import_solid_step(step_path), local_to_machine);
}

SolidPairResult compare_solid_models(
    const ImportedSolidModel& first,
    const ImportedSolidModel& second,
    double required_clearance_mm
)
{
    if (!std::isfinite(required_clearance_mm) || required_clearance_mm < 0.0) {
        throw std::invalid_argument(
            "Required clearance must be a finite, non-negative millimetre value");
    }
    validate_model(first, "First");
    validate_model(second, "Second");

    try {
        BRepAlgoAPI_Common common(first.shape, second.shape);
        common.Build();
        if (!common.IsDone()) {
            throw std::runtime_error("OCCT could not complete the solid common operation");
        }
        GProp_GProps common_properties;
        BRepGProp::VolumeProperties(common.Shape(), common_properties);
        const double intersection_volume = std::abs(common_properties.Mass());

        BRepExtrema_DistShapeShape distance(first.shape, second.shape);
        distance.Perform();
        if (!distance.IsDone()) {
            throw std::runtime_error("OCCT could not calculate the minimum solid distance");
        }
        const double minimum_distance = distance.Value();

        SolidPairResult result;
        result.minimum_distance_mm = minimum_distance;
        result.intersection_volume_mm3 = intersection_volume;
        result.required_clearance_mm = required_clearance_mm;
        if (intersection_volume > kIntersectionVolumeToleranceMm3) {
            result.relation = SolidRelation::Interference;
        } else if (minimum_distance <= kGeometryToleranceMm) {
            result.relation = SolidRelation::Touching;
        } else if (
            required_clearance_mm > 0.0 &&
            minimum_distance + kGeometryToleranceMm < required_clearance_mm
        ) {
            result.relation = SolidRelation::ClearanceShortfall;
        } else {
            result.relation = SolidRelation::Separated;
        }
        return result;
    } catch (const Standard_Failure& failure) {
        const char* message = failure.GetMessageString();
        throw std::runtime_error(
            std::string("OCCT solid comparison failed: ") +
            (message != nullptr ? message : "unknown OCCT failure"));
    }
}

const char* solid_relation_name(SolidRelation relation) noexcept
{
    switch (relation) {
        case SolidRelation::Interference: return "interference";
        case SolidRelation::Touching: return "touching";
        case SolidRelation::ClearanceShortfall: return "clearance_shortfall";
        case SolidRelation::Separated: return "separated";
    }
    return "unknown";
}
}  // namespace forgepilot::native
