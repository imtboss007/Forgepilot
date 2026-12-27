#pragma once

#include "forgepilot/tool_assembly_clearance.hpp"

#include <array>
#include <string>
#include <vector>

namespace forgepilot::native {
struct ToolGaugePlanePath {
    std::string path_id;
    std::string source;
    std::string coordinate_frame = "machine_frame";
    std::string pose_reference = "tool_gauge_plane";
    std::string orientation_mode = "fixed";
    std::array<double, 9> rotation_work_to_machine{
        1.0, 0.0, 0.0,
        0.0, 1.0, 0.0,
        0.0, 0.0, 1.0
    };
    std::vector<std::array<double, 3>> waypoints_machine_mm;
};

struct SweptToolClearancePairResult {
    std::string component;
    std::string component_role;
    std::string obstacle;
    std::size_t path_segment_index = 0;
    SolidPairResult comparison;
};

struct SweptToolClearanceReport {
    std::string assembly_name;
    std::string assembly_revision;
    std::string path_id;
    std::size_t checked_component_count = 0;
    std::size_t checked_obstacle_count = 0;
    std::size_t skipped_cutter_component_count = 0;
    std::size_t swept_segment_count = 0;
    std::vector<SweptToolClearancePairResult> pairs;
    bool all_pairs_clear = false;
    bool conservative_over_approximation = true;
};

// For each straight gauge-plane segment, constructs a conservative cylindrical
// superset of the translated component. Tool orientation must remain fixed.
// Positions are the tool gauge-plane origin in the common machine frame.
SweptToolClearanceReport check_tool_assembly_swept_clearance(
    const ToolAssemblyGeometry& assembly,
    const ToolGaugePlanePath& path,
    const std::vector<NamedSolidObstacle>& obstacles,
    double required_clearance_mm
);
}  // namespace forgepilot::native
