#pragma once

#include <cstddef>
#include <string>

#include <TopoDS_Shape.hxx>

namespace forgepilot::native {

struct ImportedSolidModel {
    std::string source_path;
    TopoDS_Shape shape;
    std::size_t solid_count = 0;
};

enum class SolidRelation {
    Interference,
    Touching,
    ClearanceShortfall,
    Separated,
};

struct SolidPairResult {
    SolidRelation relation = SolidRelation::Separated;
    double minimum_distance_mm = 0.0;
    double intersection_volume_mm3 = 0.0;
    double required_clearance_mm = 0.0;
};

// Imports closed solids through the same XCAF/STEP pipeline used by recognition.
// STEP files must carry explicit millimetre units and already share one machine frame.
ImportedSolidModel import_solid_step(const std::string& step_path);

// Performs exact OCCT B-rep common-volume and minimum-distance checks for two
// static solid models. It does not sweep moving tools or simulate machine axes.
SolidPairResult compare_solid_models(
    const ImportedSolidModel& first,
    const ImportedSolidModel& second,
    double required_clearance_mm
);

const char* solid_relation_name(SolidRelation relation) noexcept;

}  // namespace forgepilot::native
