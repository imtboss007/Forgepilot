#pragma once

#include "forgepilot/solid_collision.hpp"
#include "forgepilot/tool_assembly_geometry.hpp"

#include <string>
#include <vector>

namespace forgepilot::native {
struct NamedSolidObstacle {
    std::string name;
    ImportedSolidModel model;
};

struct ToolClearancePairResult {
    std::string component;
    std::string component_role;
    std::string obstacle;
    SolidPairResult comparison;
};

struct ToolAssemblyClearanceReport {
    std::string assembly_name;
    std::string assembly_revision;
    std::size_t checked_component_count = 0;
    std::size_t checked_obstacle_count = 0;
    std::size_t skipped_cutter_component_count = 0;
    std::vector<ToolClearancePairResult> pairs;
    bool all_pairs_clear = false;
};

// Checks declared non-cutting component envelopes against static obstacles.
// The supplied transform maps the tool gauge-plane frame into the same machine
// frame used by every obstacle. Cutter engagement is deliberately excluded.
ToolAssemblyClearanceReport check_tool_assembly_clearance(
    const ToolAssemblyGeometry& assembly,
    const RigidTransform& gauge_to_machine,
    const std::vector<NamedSolidObstacle>& obstacles,
    double required_clearance_mm
);
}  // namespace forgepilot::native
