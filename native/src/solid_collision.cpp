#include "forgepilot/solid_collision.hpp"

#include "forgepilot/step_recognition.hpp"

#include <BRepAlgoAPI_Common.hxx>
#include <BRepCheck_Analyzer.hxx>
#include <BRep_Builder.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <Standard_Failure.hxx>
#include <TopoDS_Compound.hxx>

#include <cmath>
#include <stdexcept>
#include <utility>

namespace forgepilot::native {
namespace {

constexpr double kGeometryToleranceMm = 1.0e-6;
constexpr double kIntersectionVolumeToleranceMm3 = 1.0e-6;

void validate_model(const ImportedSolidModel& model, const char* label)
{
    if (model.shape.IsNull() || model.solid_count == 0) {
        throw std::invalid_argument(
            std::string(label) + " model contains no closed solids");
    }
    if (!BRepCheck_Analyzer(model.shape).IsValid()) {
        throw std::invalid_argument(
            std::string(label) + " model contains invalid B-rep geometry");
    }
}

}  // namespace

ImportedSolidModel import_solid_step(const std::string& step_path)
{
    if (step_path.empty()) {
        throw std::invalid_argument("STEP file path must not be empty");
    }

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
        if (solid == nullptr) {
            continue;
        }
        if (!BRepCheck_Analyzer(*solid).IsValid()) {
            throw std::runtime_error(
                "STEP file contains an invalid solid: " + step_path +
                " (" + unit.unit_id + ")");
        }
        builder.Add(compound, *solid);
        ++solid_count;
    }

    if (solid_count == 0) {
        throw std::runtime_error(
            "STEP file contains no closed solids: " + step_path);
    }

    ImportedSolidModel result;
    result.source_path = step_path;
    result.shape = compound;
    result.solid_count = solid_count;
    validate_model(result, "Imported STEP");
    return result;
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
        const double intersection_volume =
            std::abs(common_properties.Mass());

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
