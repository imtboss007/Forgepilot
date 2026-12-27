#include "forgepilot/step_recognition.hpp"

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

std::string json_escape(const std::string& value)
{
    std::string escaped;
    escaped.reserve(value.size());
    for (const unsigned char character : value) {
        switch (character) {
            case '"':
                escaped += "\\\"";
                break;
            case '\\':
                escaped += "\\\\";
                break;
            case '\n':
                escaped += "\\n";
                break;
            case '\r':
                escaped += "\\r";
                break;
            case '\t':
                escaped += "\\t";
                break;
            default:
                if (character < 0x20) {
                    escaped += ' ';
                } else {
                    escaped += static_cast<char>(character);
                }
        }
    }
    return escaped;
}

const char* import_status_name(oap::AnalysisPipelineStatus status) noexcept
{
    switch (status) {
        case oap::AnalysisPipelineStatus::Ok: return "ok";
        case oap::AnalysisPipelineStatus::ReadFailed: return "read_failed";
        case oap::AnalysisPipelineStatus::TransferFailed: return "transfer_failed";
        case oap::AnalysisPipelineStatus::NoFreeShapes: return "no_free_shapes";
        case oap::AnalysisPipelineStatus::NoAnalyzableShapes:
            return "no_analyzable_shapes";
        case oap::AnalysisPipelineStatus::Cancelled: return "cancelled";
    }
    return "unknown";
}

const char* bottom_profile_name(oap::HoleBottomProfile profile) noexcept
{
    switch (profile) {
        case oap::HoleBottomProfile::Open: return "open";
        case oap::HoleBottomProfile::Planar: return "planar";
        case oap::HoleBottomProfile::Conical: return "conical";
        case oap::HoleBottomProfile::Unknown: return "unknown";
    }
    return "unknown";
}

const char* stage_role_name(oap::HoleStageRole role) noexcept
{
    switch (role) {
        case oap::HoleStageRole::Standard: return "standard";
        case oap::HoleStageRole::CountersinkLargeDiameter:
            return "countersink_large_diameter";
        case oap::HoleStageRole::CountersinkSmallDiameter:
            return "countersink_small_diameter";
        case oap::HoleStageRole::CounterboreFloorChild:
            return "counterbore_floor_child";
    }
    return "unknown";
}

void print_string_array(const std::vector<std::string>& values)
{
    std::cout << '[';
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (index != 0) std::cout << ", ";
        std::cout << '"' << json_escape(values[index]) << '"';
    }
    std::cout << ']';
}

void print_point(const gp_Pnt& point)
{
    std::cout << '[' << point.X() << ", " << point.Y() << ", "
              << point.Z() << ']';
}

void print_hole_geometry(const oap::RecognizedHoleGeometry& hole)
{
    std::cout
        << "    {\n"
        << "      \"kind\": \""
        << forgepilot::native::feature_kind_name(hole.kind) << "\",\n"
        << "      \"diameter_mm\": " << hole.radius * 2.0 << ",\n"
        << "      \"depth_mm\": " << hole.depth() << ",\n"
        << "      \"entry_mm\": ";
    print_point(hole.entry);
    std::cout << ",\n      \"bottom_mm\": ";
    print_point(hole.bottom);
    std::cout
        << ",\n      \"bottom_profile\": \""
        << bottom_profile_name(hole.bottomProfile) << "\",\n"
        << "      \"stage_role\": \""
        << stage_role_name(hole.stageRole) << "\",\n"
        << "      \"source_face_ids\": ";
    print_string_array(hole.sourceFaceIds);
    std::cout << ",\n      \"stage_wall_face_ids\": ";
    print_string_array(hole.stageWallFaceIds);
    std::cout << "\n    }";
}

void print_traced_feature(const forgepilot::native::TracedFeature& feature)
{
    std::cout
        << "    {\n"
        << "      \"kind\": \"" << json_escape(feature.kind) << "\",\n"
        << "      \"axis\": \"" << json_escape(feature.axis_label) << "\",\n"
        << "      \"root_face_id\": \""
        << json_escape(feature.root_face_id) << "\",\n"
        << "      \"root_wire_id\": \""
        << json_escape(feature.root_wire_id) << "\",\n"
        << "      \"face_ids\": ";
    print_string_array(feature.face_ids);
    std::cout << ",\n      \"terminal_face_ids\": ";
    print_string_array(feature.terminal_face_ids);
    std::cout << "\n    }";
}

void print_outer_profile(const forgepilot::native::TracedProfile& profile)
{
    std::cout
        << "    {\n"
        << "      \"unit_id\": \"" << json_escape(profile.unit_id) << "\",\n"
        << "      \"axis\": \"" << json_escape(profile.axis_label) << "\",\n"
        << "      \"root_face_id\": \""
        << json_escape(profile.root_face_id) << "\",\n"
        << "      \"root_wire_id\": \""
        << json_escape(profile.root_wire_id) << "\",\n"
        << "      \"source_face_ids\": ";
    print_string_array(profile.source_face_ids);
    std::cout << ",\n      \"machining_face_ids\": ";
    print_string_array(profile.machining_face_ids);
    std::cout << ",\n      \"terminal_face_ids\": ";
    print_string_array(profile.terminal_face_ids);
    std::cout << "\n    }";
}

template <typename Range, typename Printer>
void print_object_array(const Range& items, Printer print_item)
{
    std::cout << '[';
    for (std::size_t index = 0; index < items.size(); ++index) {
        if (index != 0) std::cout << ',';
        std::cout << '\n';
        print_item(items[index]);
    }
    if (!items.empty()) std::cout << '\n' << "  ";
    std::cout << ']';
}

void print_usage(const char* executable)
{
    std::cerr
        << "Usage: " << executable << " <part.step|part.stp>\n"
        << "Imports STEP, recognizes hole geometry and scans three-axis "
           "slots, pockets and outer profiles.\n"
        << "This command does not generate toolpaths or NC code.\n";
}

}  // namespace

int main(int argc, char** argv)
{
    if (argc != 2) {
        print_usage(argv[0]);
        return 64;
    }

    try {
        const std::string input_path = argv[1];
        auto imported = forgepilot::native::import_step(input_path);

        if (!imported.ok()) {
            std::cout
                << "{\n"
                << "  \"status\": \""
                << import_status_name(imported.report.status) << "\",\n"
                << "  \"input\": \"" << json_escape(input_path) << "\"\n"
                << "}\n";
            return 2;
        }

        const auto recognition =
            forgepilot::native::recognize_features(imported);
        std::size_t slot_count = 0;
        std::size_t pocket_count = 0;
        for (const auto& feature : recognition.three_axis_features) {
            if (feature.kind == "blind_slot") ++slot_count;
            if (feature.kind == "blind_pocket") ++pocket_count;
        }

        std::cout << std::setprecision(12)
            << "{\n"
            << "  \"status\": \"ok\",\n"
            << "  \"input\": \"" << json_escape(input_path) << "\",\n"
            << "  \"units\": " << imported.report.unitCount << ",\n"
            << "  \"faces\": " << imported.report.faceCount << ",\n"
            << "  \"holes\": " << recognition.hole_recognition.holeCount << ",\n"
            << "  \"slots\": " << slot_count << ",\n"
            << "  \"pockets\": " << pocket_count << ",\n"
            << "  \"outer_profiles\": " << recognition.outer_profiles.size() << ",\n"
            << "  \"three_axis_ok\": "
            << (recognition.three_axis_ok ? "true" : "false") << ",\n";

        if (!recognition.three_axis_error.empty()) {
            std::cout << "  \"three_axis_error\": \""
                      << json_escape(recognition.three_axis_error) << "\",\n";
        }

        std::cout << "  \"hole_geometry\": ";
        print_object_array(
            recognition.hole_recognition.holeGeometries, print_hole_geometry
        );
        std::cout << ",\n  \"three_axis_features\": ";
        print_object_array(recognition.three_axis_features, print_traced_feature);
        std::cout << ",\n  \"outer_profile_features\": ";
        print_object_array(recognition.outer_profiles, print_outer_profile);
        std::cout << "\n}\n";

        return recognition.three_axis_ok ? 0 : 3;
    } catch (const std::exception& error) {
        std::cerr << "ForgePilot STEP recognition error: "
                  << error.what() << '\n';
        return 1;
    }
}
