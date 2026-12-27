#include "forgepilot/solid_collision.hpp"

#include <Standard_Failure.hxx>
#include <cmath>
#include <exception>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void print_usage(const char* executable)
{
    std::cerr
        << "Usage: " << executable
        << " <stock.step> <fixture.step> [fixture.step ...]"
        << " [--stock-transform <stock-3x4.csv>]"
        << " [--fixture-transform <fixture.step> <fixture-3x4.csv>]"
        << " [--clearance-mm <value>]\n"
        << "Transforms map each STEP-local frame into the common machine frame.\n"
        << "Each transform file has 12 values: 3x3 rotation plus XYZ translation in mm.\n"
        << "Omit a transform only when that STEP file is already machine-frame aligned.\n"
        << "This does not sweep tools/holders or validate machine kinematics.\n";
}

double parse_non_negative(const std::string& value)
{
    std::size_t consumed = 0;
    const double parsed = std::stod(value, &consumed);
    if (consumed != value.size() || !std::isfinite(parsed) || parsed < 0.0) {
        throw std::invalid_argument("Clearance must be a finite, non-negative number of millimetres");
    }
    return parsed;
}

std::string json_escape(const std::string& value)
{
    std::string escaped;
    escaped.reserve(value.size());
    for (const unsigned char character : value) {
        switch (character) {
            case '"': escaped += "\\\""; break;
            case '\\': escaped += "\\\\"; break;
            case '\b': escaped += "\\b"; break;
            case '\f': escaped += "\\f"; break;
            case '\n': escaped += "\\n"; break;
            case '\r': escaped += "\\r"; break;
            case '\t': escaped += "\\t"; break;
            default:
                if (character < 0x20) escaped += ' ';
                else escaped += static_cast<char>(character);
        }
    }
    return escaped;
}

std::string quote(const std::string& value)
{
    return "\"" + json_escape(value) + "\"";
}

std::string transform_json(const forgepilot::native::ImportedSolidModel& model)
{
    std::ostringstream output;
    output << std::setprecision(12)
           << "{\"applied\":" << (model.transform_applied ? "true" : "false")
           << ",\"source\":" << quote(
                model.local_to_machine.source.empty()
                    ? "identity_assumed_input_already_machine_aligned"
                    : model.local_to_machine.source)
           << ",\"rotation_work_to_machine\":[";
    for (std::size_t index = 0; index < 9; ++index) {
        if (index != 0) output << ",";
        output << model.local_to_machine.rotation[index];
    }
    output << "],\"translation_machine_mm\":["
           << model.local_to_machine.translation_mm[0] << ","
           << model.local_to_machine.translation_mm[1] << ","
           << model.local_to_machine.translation_mm[2] << "]}";
    return output.str();
}

std::string model_json(const forgepilot::native::ImportedSolidModel& model)
{
    std::ostringstream output;
    output << "{\"source_step\":" << quote(model.source_path)
           << ",\"solid_count\":" << model.solid_count
           << ",\"local_to_machine_transform\":"
           << transform_json(model) << "}";
    return output.str();
}

std::string check_json(
    const std::string& check_type,
    const std::string& first_name,
    const std::string& second_name,
    const forgepilot::native::SolidPairResult& result
)
{
    std::ostringstream output;
    output << std::setprecision(12)
           << "{\"check_type\":" << quote(check_type)
           << ",\"first\":" << quote(first_name)
           << ",\"second\":" << quote(second_name)
           << ",\"relation\":"
           << quote(forgepilot::native::solid_relation_name(result.relation))
           << ",\"minimum_distance_mm\":" << result.minimum_distance_mm
           << ",\"intersection_volume_mm3\":" << result.intersection_volume_mm3
           << ",\"required_clearance_mm\":" << result.required_clearance_mm
           << "}";
    return output.str();
}

bool is_blocking(forgepilot::native::SolidRelation relation)
{
    return relation != forgepilot::native::SolidRelation::Separated;
}
}  // namespace

int main(int argc, char** argv)
{
    if (argc < 3) {
        print_usage(argv[0]);
        return 64;
    }

    try {
        const std::string stock_path = argv[1];
        std::vector<std::string> fixture_paths;
        std::map<std::string, std::string> fixture_transform_paths;
        std::string stock_transform_path;
        double required_clearance_mm = 0.0;

        for (int index = 2; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--clearance-mm") {
                if (index + 1 >= argc) {
                    throw std::invalid_argument("--clearance-mm requires a numeric value");
                }
                required_clearance_mm = parse_non_negative(argv[++index]);
            } else if (argument == "--stock-transform") {
                if (index + 1 >= argc) {
                    throw std::invalid_argument("--stock-transform requires a transform CSV path");
                }
                if (!stock_transform_path.empty()) {
                    throw std::invalid_argument("--stock-transform may only be specified once");
                }
                stock_transform_path = argv[++index];
            } else if (argument == "--fixture-transform") {
                if (index + 2 >= argc) {
                    throw std::invalid_argument(
                        "--fixture-transform requires a fixture STEP path and a transform CSV path");
                }
                const std::string fixture_path = argv[++index];
                const std::string transform_path = argv[++index];
                if (!fixture_transform_paths.emplace(fixture_path, transform_path).second) {
                    throw std::invalid_argument(
                        "A fixture transform was supplied more than once: " + fixture_path);
                }
            } else if (!argument.empty() && argument[0] == '-') {
                throw std::invalid_argument("Unknown option: " + argument);
            } else {
                fixture_paths.push_back(argument);
            }
        }
        if (fixture_paths.empty()) {
            throw std::invalid_argument("At least one fixture STEP file must be supplied");
        }

        const std::set<std::string> fixture_path_set(fixture_paths.begin(), fixture_paths.end());
        for (const auto& entry : fixture_transform_paths) {
            if (fixture_path_set.find(entry.first) == fixture_path_set.end()) {
                throw std::invalid_argument(
                    "A fixture transform refers to a STEP file not listed as a fixture: " +
                    entry.first);
            }
        }

        const auto stock = stock_transform_path.empty()
            ? forgepilot::native::import_solid_step(stock_path)
            : forgepilot::native::import_solid_step(
                stock_path,
                forgepilot::native::read_rigid_transform_csv(stock_transform_path));

        std::vector<forgepilot::native::ImportedSolidModel> fixtures;
        fixtures.reserve(fixture_paths.size());
        for (const auto& path : fixture_paths) {
            const auto transform = fixture_transform_paths.find(path);
            if (transform == fixture_transform_paths.end()) {
                fixtures.push_back(forgepilot::native::import_solid_step(path));
            } else {
                fixtures.push_back(forgepilot::native::import_solid_step(
                    path,
                    forgepilot::native::read_rigid_transform_csv(transform->second)));
            }
        }

        std::vector<std::string> checks;
        bool blocking_finding = false;
        for (const auto& fixture : fixtures) {
            const auto result = forgepilot::native::compare_solid_models(
                stock, fixture, required_clearance_mm);
            blocking_finding = blocking_finding || is_blocking(result.relation);
            checks.push_back(check_json("stock_vs_fixture", stock.source_path, fixture.source_path, result));
        }

        for (std::size_t first = 0; first < fixtures.size(); ++first) {
            for (std::size_t second = first + 1; second < fixtures.size(); ++second) {
                const auto result = forgepilot::native::compare_solid_models(
                    fixtures[first], fixtures[second], required_clearance_mm);
                blocking_finding = blocking_finding || is_blocking(result.relation);
                checks.push_back(check_json(
                    "fixture_vs_fixture",
                    fixtures[first].source_path,
                    fixtures[second].source_path,
                    result));
            }
        }

        std::ostringstream output;
        output << "{\n"
               << "  \"product\": \"ForgePilot\",\n"
               << "  \"report_type\": \"static_step_solid_workholding_check\",\n"
               << "  \"status\": "
               << quote(blocking_finding ? "blocked_for_review" : "review_required") << ",\n"
               << "  \"units\": \"mm\",\n"
               << "  \"coordinate_frame\": \"machine_frame_after_explicit_transform_or_identity_assumption\",\n"
               << "  \"input_contract\": "
               << quote("Each supplied transform maps its STEP-local coordinates to the machine frame. STEP coordinates and translations must be in millimetres; omitted transforms mean the file is already machine-frame aligned.")
               << ",\n"
               << "  \"stock\": " << model_json(stock) << ",\n"
               << "  \"fixtures\": [";
        for (std::size_t index = 0; index < fixtures.size(); ++index) {
            if (index != 0) output << ", ";
            output << model_json(fixtures[index]);
        }
        output << "],\n"
               << "  \"required_clearance_mm\": " << std::setprecision(12)
               << required_clearance_mm << ",\n"
               << "  \"checks\": [";
        for (std::size_t index = 0; index < checks.size(); ++index) {
            if (index != 0) output << ", ";
            output << checks[index];
        }
        output << "],\n"
               << "  \"exact_static_brep_checks_performed\": true,\n"
               << "  \"requires_engineer_review\": true,\n"
               << "  \"collision_certificate\": false,\n"
               << "  \"toolpath_sweep_performed\": false,\n"
               << "  \"cutter_shank_holder_validation\": \"not_performed\",\n"
               << "  \"machine_kinematics_validation\": \"not_performed\",\n"
               << "  \"stock_removal_simulation\": \"not_performed\",\n"
               << "  \"nc_generated\": false,\n"
               << "  \"safety_note\": "
               << quote("Static stock/fixture and fixture/fixture solid checks only. A separated result is not proof that a moving cutter, shank, holder, spindle or machine body clears the setup.")
               << "\n}\n";
        std::cout << output.str();
        return 0;
    } catch (const Standard_Failure& failure) {
        const char* message = failure.GetMessageString();
        std::cerr << "forgepilot-solid-check: "
                  << (message != nullptr ? message : "OCCT failure") << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "forgepilot-solid-check: " << error.what() << '\n';
        return 2;
    }
}
