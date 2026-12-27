#include "forgepilot/solid_collision.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <Standard_Failure.hxx>

#include <cmath>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void print_usage(const char* executable)
{
    std::cerr
        << "Usage: " << executable
        << " <stock-machine-frame.step> <fixture-machine-frame.step> [fixture.step ...]"
        << " [--clearance-mm <value>]\n"
        << "Compares static STEP solids in one shared machine coordinate frame.\n"
        << "All STEP files must use explicit millimetre units; no transforms are applied.\n"
        << "This does not sweep tools/holders or validate machine kinematics.\n";
}

double parse_non_negative(const std::string& value)
{
    std::size_t consumed = 0;
    const double parsed = std::stod(value, &consumed);
    if (consumed != value.size() || !std::isfinite(parsed) || parsed < 0.0) {
        throw std::invalid_argument(
            "Clearance must be a finite, non-negative number of millimetres");
    }
    return parsed;
}

QJsonObject model_json(const forgepilot::native::ImportedSolidModel& model)
{
    return {
        {QStringLiteral("source_step"), QString::fromStdString(model.source_path)},
        {QStringLiteral("solid_count"), static_cast<qint64>(model.solid_count)},
    };
}

QJsonObject check_json(
    const std::string& check_type,
    const std::string& first_name,
    const std::string& second_name,
    const forgepilot::native::SolidPairResult& result
)
{
    return {
        {QStringLiteral("check_type"), QString::fromStdString(check_type)},
        {QStringLiteral("first"), QString::fromStdString(first_name)},
        {QStringLiteral("second"), QString::fromStdString(second_name)},
        {QStringLiteral("relation"),
         QString::fromLatin1(forgepilot::native::solid_relation_name(result.relation))},
        {QStringLiteral("minimum_distance_mm"), result.minimum_distance_mm},
        {QStringLiteral("intersection_volume_mm3"), result.intersection_volume_mm3},
        {QStringLiteral("required_clearance_mm"), result.required_clearance_mm},
    };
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
        std::vector<std::string> fixture_paths;
        double required_clearance_mm = 0.0;

        for (int index = 2; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--clearance-mm") {
                if (index + 1 >= argc) {
                    throw std::invalid_argument(
                        "--clearance-mm requires a numeric value");
                }
                required_clearance_mm = parse_non_negative(argv[++index]);
            } else {
                fixture_paths.push_back(argument);
            }
        }
        if (fixture_paths.empty()) {
            throw std::invalid_argument(
                "At least one fixture STEP file must be supplied");
        }

        const auto stock = forgepilot::native::import_solid_step(argv[1]);

        std::vector<forgepilot::native::ImportedSolidModel> fixtures;
        fixtures.reserve(fixture_paths.size());
        for (const auto& path : fixture_paths) {
            fixtures.push_back(forgepilot::native::import_solid_step(path));
        }

        QJsonArray fixture_json;
        for (const auto& fixture : fixtures) {
            fixture_json.append(model_json(fixture));
        }

        QJsonArray checks;
        bool blocking_finding = false;

        for (const auto& fixture : fixtures) {
            const auto result = forgepilot::native::compare_solid_models(
                stock, fixture, required_clearance_mm);
            blocking_finding = blocking_finding || is_blocking(result.relation);
            checks.append(check_json(
                "stock_vs_fixture",
                stock.source_path,
                fixture.source_path,
                result));
        }

        for (std::size_t first = 0; first < fixtures.size(); ++first) {
            for (std::size_t second = first + 1; second < fixtures.size(); ++second) {
                const auto result = forgepilot::native::compare_solid_models(
                    fixtures[first], fixtures[second], required_clearance_mm);
                blocking_finding = blocking_finding || is_blocking(result.relation);
                checks.append(check_json(
                    "fixture_vs_fixture",
                    fixtures[first].source_path,
                    fixtures[second].source_path,
                    result));
            }
        }

        const QJsonObject report{
            {QStringLiteral("product"), QStringLiteral("ForgePilot")},
            {QStringLiteral("report_type"),
             QStringLiteral("static_step_solid_workholding_check")},
            {QStringLiteral("status"),
             blocking_finding
                ? QStringLiteral("blocked_for_review")
                : QStringLiteral("review_required")},
            {QStringLiteral("units"), QStringLiteral("mm")},
            {QStringLiteral("coordinate_frame"),
             QStringLiteral("shared_machine_frame_no_transform_applied")},
            {QStringLiteral("input_contract"),
             QStringLiteral("All source STEP files must be exported in millimetres and the same machine coordinate frame.")},
            {QStringLiteral("stock"), model_json(stock)},
            {QStringLiteral("fixtures"), fixture_json},
            {QStringLiteral("required_clearance_mm"), required_clearance_mm},
            {QStringLiteral("checks"), checks},
            {QStringLiteral("exact_static_brep_checks_performed"), true},
            {QStringLiteral("requires_engineer_review"), true},
            {QStringLiteral("collision_certificate"), false},
            {QStringLiteral("toolpath_sweep_performed"), false},
            {QStringLiteral("cutter_shank_holder_validation"), QStringLiteral("not_performed")},
            {QStringLiteral("machine_kinematics_validation"), QStringLiteral("not_performed")},
            {QStringLiteral("stock_removal_simulation"), QStringLiteral("not_performed")},
            {QStringLiteral("nc_generated"), false},
            {QStringLiteral("safety_note"),
             QStringLiteral("Static stock/fixture and fixture/fixture solid checks only. A separated result is not proof that a moving cutter, shank, holder, spindle or machine body clears the setup.")},
        };

        const QByteArray output =
            QJsonDocument(report).toJson(QJsonDocument::Indented);
        std::cout.write(output.constData(), output.size());
        std::cout << '\n';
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
