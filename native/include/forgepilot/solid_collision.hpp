#pragma once
#include <array>
#include <cstddef>
#include <string>
#include <TopoDS_Shape.hxx>

namespace forgepilot::native {
struct RigidTransform {
    // Row-major 3x3 rotation; translation is millimetres.
    std::array<double, 9> rotation{
        1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0
    };
    std::array<double, 3> translation_mm{0.0, 0.0, 0.0};
    std::string source;
};

struct ImportedSolidModel {
    std::string source_path;
    TopoDS_Shape shape;
    std::size_t solid_count = 0;
    RigidTransform local_to_machine;
    bool transform_applied = false;
};

enum class SolidRelation { Interference, Touching, ClearanceShortfall, Separated };

struct SolidPairResult {
    SolidRelation relation = SolidRelation::Separated;
    double minimum_distance_mm = 0.0;
    double intersection_volume_mm3 = 0.0;
    double required_clearance_mm = 0.0;
};

// Read exactly 12 finite values from a comma/whitespace-separated 3x4 matrix.
// Rows are [r00 r01 r02 tx], [r10 r11 r12 ty], [r20 r21 r22 tz].
RigidTransform read_rigid_transform_csv(const std::string& path);
ImportedSolidModel transform_solid_model(
    const ImportedSolidModel& model,
    const RigidTransform& local_to_machine
);
ImportedSolidModel import_solid_step(const std::string& step_path);
ImportedSolidModel import_solid_step(
    const std::string& step_path,
    const RigidTransform& local_to_machine
);
SolidPairResult compare_solid_models(
    const ImportedSolidModel& first,
    const ImportedSolidModel& second,
    double required_clearance_mm
);
const char* solid_relation_name(SolidRelation relation) noexcept;
}  // namespace forgepilot::native
