#include "forgepilot/step_recognition.hpp"

#include <exception>
#include <iostream>
#include <string>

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
        case oap::AnalysisPipelineStatus::Ok:
            return "ok";
        case oap::AnalysisPipelineStatus::ReadFailed:
            return "read_failed";
        case oap::AnalysisPipelineStatus::TransferFailed:
            return "transfer_failed";
        case oap::AnalysisPipelineStatus::NoFreeShapes:
            return "no_free_shapes";
        case oap::AnalysisPipelineStatus::NoAnalyzableShapes:
            return "no_analyzable_shapes";
        case oap::AnalysisPipelineStatus::Cancelled:
            return "cancelled";
    }
    return "unknown";
}

void print_usage(const char* executable)
{
    std::cerr
        << "Usage: " << executable << " <part.step|part.stp>\n"
        << "Imports STEP and reports OpenAutoPath-recognized VMC features.\n"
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

        std::cout
            << "{\n"
            << "  \"status\": \"ok\",\n"
            << "  \"input\": \"" << json_escape(input_path) << "\",\n"
            << "  \"units\": " << imported.report.unitCount << ",\n"
            << "  \"faces\": " << imported.report.faceCount << ",\n"
            << "  \"holes\": " << recognition.holeCount << ",\n"
            << "  \"slots\": " << recognition.slotCount << ",\n"
            << "  \"pockets\": " << recognition.pocketCount << ",\n"
            << "  \"features\": [";

        for (std::size_t index = 0; index < recognition.instances.size(); ++index) {
            const auto& feature = recognition.instances[index];
            if (index != 0) {
                std::cout << ',';
            }
            std::cout
                << "\n    {\n"
                << "      \"kind\": \""
                << forgepilot::native::feature_kind_name(feature.kind) << "\",\n"
                << "      \"manual\": " << (feature.manual ? "true" : "false") << ",\n"
                << "      \"face_ids\": [";

            for (std::size_t face_index = 0;
                 face_index < feature.faceIds.size(); ++face_index) {
                if (face_index != 0) {
                    std::cout << ", ";
                }
                std::cout << "\""
                          << json_escape(feature.faceIds[face_index]) << "\"";
            }
            std::cout << "]\n    }";
        }

        if (!recognition.instances.empty()) {
            std::cout << '\n' << "  ";
        }
        std::cout
            << "]\n"
            << "}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ForgePilot STEP recognition error: "
                  << error.what() << '\n';
        return 1;
    }
}
