#include "forgepilot/tool_assembly_clearance.hpp"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QString>
#include <Standard_Failure.hxx>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr const char* kGeometryType = "coaxial_cylinder_envelope";
constexpr const char* kAccuracyClass = "declared_envelope_only_not_exact_component_cad";
constexpr const char* kCoordinateFrame = "tool_gauge_plane";
constexpr const char* kCoordinateConvention = "gauge_plane_origin_negative_z_toward_workpiece";

std::string required_string(const QJsonObject& object, const char* key)
{
    const QJsonValue value = object.value(QString::fromLatin1(key));
    if (!value.isString()) {
        throw std::invalid_argument(std::string("Missing or invalid string field: ") + key);
    }
    const std::string result = value.toString().trimmed().toStdString();
    if (result.empty()) {
        throw std::invalid_argument(std::string("Required string field is empty: ") + key);
    }
    return result;
}

double required_number(const QJsonObject& object, const char* key)
{
    const QJsonValue value = object.value(QString::fromLatin1(key));
    if (!value.isDouble()) {
        throw std::invalid_argument(std::string("Missing or invalid numeric field: ") + key);
    }
    const double result = value.toDouble();
    if (!std::isfinite(result)) {
        throw std::invalid_argument(std::string("Non-finite numeric field: ") + key);
    }
    return result;
}

forgepilot::native::ToolComponentRole parse_role(const std::string& role)
{
    using forgepilot::native::ToolComponentRole;
    if (role == "cutter") return ToolComponentRole::Cutter;
    if (role == "shank") return ToolComponentRole::Shank;
    if (role == "holder") return ToolComponentRole::Holder;
    if (role == "spindle") return ToolComponentRole::Spindle;
    throw std::invalid_argument("Unsupported tool component role: " + role);
}

forgepilot::native::ToolAssemblyEnvelopeSpec read_tool_specification(const std::string& path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open tool-envelope JSON: " + path);
    std::ostringstream contents;
    contents << input.rdbuf();

    QJsonParseError parse_error;
    const QJsonDocument document = QJsonDocument::fromJson(
        QByteArray::fromStdString(contents.str()), &parse_error);
    if (parse_error.error != QJsonParseError::NoError || !document.isObject()) {
        throw std::invalid_argument(
            "Invalid tool-envelope JSON: " + parse_error.errorString().toStdString());
    }
    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("schema_version")).toInt(-1) != 1) {
        throw std::invalid_argument("Unsupported tool-envelope JSON schema_version");
    }
    if (required_string(object, "units") != "mm") {
        throw std::invalid_argument("Tool-envelope JSON units must be mm");
    }
    if (required_string(object, "coordinate_frame") != kCoordinateFrame) {
        throw std::invalid_argument("Unsupported tool-envelope coordinate_frame");
    }
    if (required_string(object, "coordinate_convention") != kCoordinateConvention ||
        required_string(object, "geometry_type") != kGeometryType ||
        required_string(object, "accuracy_class") != kAccuracyClass) {
        throw std::invalid_argument("Unsupported tool-envelope coordinate or accuracy contract");
    }

    forgepilot::native::ToolAssemblyEnvelopeSpec specification;
    specification.assembly_name = required_string(object, "assembly_name");
    specification.gauge_length_mm = required_number(object, "gauge_length_mm");
    specification.revision = required_string(object, "revision");
    specification.coordinate_convention = required_string(object, "coordinate_convention");

    const QJsonValue segments_value = object.value(QStringLiteral("segments"));
    if (!segments_value.isArray()) {
        throw std::invalid_argument("Tool-envelope segments must be a JSON array");
    }
    const QJsonArray segments = segments_value.toArray();
    specification.segments.reserve(static_cast<std::size_t>(segments.size()));
    for (const QJsonValue& value : segments) {
        if (!value.isObject()) {
            throw std::invalid_argument("Each tool-envelope segment must be a JSON object");
        }
        const QJsonObject item = value.toObject();
        if (required_string(item, "geometry_type") != kGeometryType ||
            required_string(item, "accuracy_class") != kAccuracyClass) {
            throw std::invalid_argument("Unsupported segment geometry or accuracy class");
        }
        forgepilot::native::AxialCylinderEnvelopeSpec segment;
        segment.component = required_string(item, "component");
        segment.role = parse_role(required_string(item, "role"));
        segment.radius_mm = required_number(item, "radius_mm");
        segment.z_min_mm = required_number(item, "z_min_mm");
        segment.z_max_mm = required_number(item, "z_max_mm");
        segment.geometry_source = required_string(item, "source");
        specification.segments.push_back(std::move(segment));
    }
    return specification;
}

double parse_clearance(const std::string& text)
{
    std::size_t consumed = 0;
    double value = 0.0;
    try {
        value = std::stod(text, &consumed);
    } catch (const std::exception&) {
        throw std::invalid_argument("Required clearance must be a numeric millimetre value");
    }
    if (consumed != text.size() || !std::isfinite(value) || value < 0.0) {
        throw std::invalid_argument("Required clearance must be finite and non-negative millimetres");
    }
    return value;
}

QJsonObject transform_json(const forgepilot::native::RigidTransform& transform, bool applied)
{
    QJsonArray rotation;
    for (const double value : transform.rotation) rotation.append(value);
    QJsonArray translation;
    for (const double value : transform.translation_mm) translation.append(value);
    QJsonObject result;
    result.insert(QStringLiteral("applied"), applied);
    result.insert(QStringLiteral("source"), QString::fromStdString(
        transform.source.empty()
            ? "identity_assumed_input_already_machine_aligned"
            : transform.source));
    result.insert(QStringLiteral("rotation_work_to_machine"), rotation);
    result.insert(QStringLiteral("translation_machine_mm"), translation);
    return result;
}

QJsonObject make_report(
    const forgepilot::native::ToolAssemblyClearanceReport& clearance,
    const forgepilot::native::RigidTransform& gauge_transform,
    double required_clearance_mm,
    const std::vector<forgepilot::native::NamedSolidObstacle>& obstacles)
{
    QJsonArray checks;
    for (const auto& pair : clearance.pairs) {
        QJsonObject item;
        item.insert(QStringLiteral("component"), QString::fromStdString(pair.component));
        item.insert(QStringLiteral("component_role"), QString::fromStdString(pair.component_role));
        item.insert(QStringLiteral("obstacle"), QString::fromStdString(pair.obstacle));
        item.insert(QStringLiteral("relation"), QString::fromLatin1(
            forgepilot::native::solid_relation_name(pair.comparison.relation)));
        item.insert(QStringLiteral("minimum_distance_mm"), pair.comparison.minimum_distance_mm);
        item.insert(QStringLiteral("intersection_volume_mm3"), pair.comparison.intersection_volume_mm3);
        item.insert(QStringLiteral("required_clearance_mm"), pair.comparison.required_clearance_mm);
        checks.append(item);
    }

    QJsonArray obstacle_items;
    for (const auto& obstacle : obstacles) {
        QJsonObject item;
        item.insert(QStringLiteral("name"), QString::fromStdString(obstacle.name));
        item.insert(QStringLiteral("source_step"), QString::fromStdString(obstacle.model.source_path));
        item.insert(QStringLiteral("solid_count"), static_cast<qint64>(obstacle.model.solid_count));
        item.insert(QStringLiteral("local_to_machine_transform"),
                    transform_json(obstacle.model.local_to_machine, obstacle.model.transform_applied));
        obstacle_items.append(item);
    }

    QJsonObject report;
    report.insert(QStringLiteral("product"), QStringLiteral("ForgePilot"));
    report.insert(QStringLiteral("report_type"), QStringLiteral("static_tool_assembly_clearance"));
    report.insert(QStringLiteral("status"), clearance.all_pairs_clear
        ? QStringLiteral("static_clearance_passed") : QStringLiteral("static_clearance_blocked"));
    report.insert(QStringLiteral("schema_version"), 1);
    report.insert(QStringLiteral("units"), QStringLiteral("mm"));
    report.insert(QStringLiteral("assembly_name"), QString::fromStdString(clearance.assembly_name));
    report.insert(QStringLiteral("assembly_revision"), QString::fromStdString(clearance.assembly_revision));
    report.insert(QStringLiteral("tool_coordinate_frame"), QString::fromLatin1(kCoordinateFrame));
    report.insert(QStringLiteral("gauge_to_machine_transform"), transform_json(gauge_transform, true));
    report.insert(QStringLiteral("required_clearance_mm"), required_clearance_mm);
    report.insert(QStringLiteral("checked_component_count"), static_cast<qint64>(clearance.checked_component_count));
    report.insert(QStringLiteral("checked_obstacle_count"), static_cast<qint64>(clearance.checked_obstacle_count));
    report.insert(QStringLiteral("skipped_cutter_component_count"), static_cast<qint64>(clearance.skipped_cutter_component_count));
    report.insert(QStringLiteral("obstacles"), obstacle_items);
    report.insert(QStringLiteral("checks"), checks);
    report.insert(QStringLiteral("all_non_cutting_components_clear"), clearance.all_pairs_clear);
    report.insert(QStringLiteral("collision_certificate"), false);
    report.insert(QStringLiteral("nc_generated"), false);
    report.insert(QStringLiteral("safety_note"), QStringLiteral(
        "Static review only. Tool geometry consists of declared coaxial cylindrical envelopes, "
        "not exact component CAD. Obstacle STEP files must be dimensioned in millimetres and "
        "aligned to the common machine frame unless an explicit obstacle transform is provided. "
        "This report does not sweep toolpaths, model moving machine axes, certify safety or "
        "authorize machining."));
    return report;
}

void print_usage(const char* executable)
{
    std::cerr << "Usage: " << executable
              << " <tool-envelope.json> <gauge-to-machine-3x4.csv> <clearance-mm>"
              << " <obstacle.step> [obstacle.step ...]"
              << " [--obstacle-transform <obstacle.step> <local-to-machine-3x4.csv>]"
              << " [--report <report.json>]\\n"
              << "Obstacle STEP files must use millimetres and the common machine frame unless transformed.\\n"
              << "Only static non-cutting tool component clearance is checked; cutter engagement is excluded.\\n";
}
}  // namespace

int main(int argc, char** argv)
{
    if (argc < 5) {
        print_usage(argv[0]);
        return 64;
    }
    try {
        const std::string envelope_path = argv[1];
        const std::string gauge_transform_path = argv[2];
        const double required_clearance_mm = parse_clearance(argv[3]);
        std::vector<std::string> obstacle_paths;
        std::map<std::string, std::string> obstacle_transform_paths;
        std::string report_path;

        for (int index = 4; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--obstacle-transform") {
                if (index + 2 >= argc) {
                    throw std::invalid_argument("--obstacle-transform requires a STEP path and transform CSV");
                }
                const std::string obstacle_path = argv[++index];
                const std::string transform_path = argv[++index];
                if (!obstacle_transform_paths.emplace(obstacle_path, transform_path).second) {
                    throw std::invalid_argument("Obstacle transform supplied more than once: " + obstacle_path);
                }
            } else if (argument == "--report") {
                if (index + 1 >= argc || !report_path.empty()) {
                    throw std::invalid_argument("--report requires one output path and may appear once");
                }
                report_path = argv[++index];
            } else if (!argument.empty() && argument[0] == '-') {
                throw std::invalid_argument("Unknown option: " + argument);
            } else {
                obstacle_paths.push_back(argument);
            }
        }

        if (obstacle_paths.empty()) {
            throw std::invalid_argument("At least one obstacle STEP file is required");
        }
        for (const auto& item : obstacle_transform_paths) {
            if (std::find(obstacle_paths.begin(), obstacle_paths.end(), item.first) == obstacle_paths.end()) {
                throw std::invalid_argument("Obstacle transform refers to an unlisted STEP file: " + item.first);
            }
        }

        const auto specification = read_tool_specification(envelope_path);
        const auto geometry = forgepilot::native::build_tool_assembly_geometry(specification);
        const auto gauge_transform =
            forgepilot::native::read_rigid_transform_csv(gauge_transform_path);

        std::vector<forgepilot::native::NamedSolidObstacle> obstacles;
        obstacles.reserve(obstacle_paths.size());
        for (const auto& path : obstacle_paths) {
            if (obstacle_transform_paths.count(path) != 0) {
                const auto transform = forgepilot::native::read_rigid_transform_csv(
                    obstacle_transform_paths.at(path));
                obstacles.push_back({path, forgepilot::native::import_solid_step(path, transform)});
            } else {
                obstacles.push_back({path, forgepilot::native::import_solid_step(path)});
            }
        }

        const auto clearance = forgepilot::native::check_tool_assembly_clearance(
            geometry, gauge_transform, obstacles, required_clearance_mm);
        const QByteArray output = QJsonDocument(make_report(
            clearance, gauge_transform, required_clearance_mm, obstacles))
                                      .toJson(QJsonDocument::Indented);
        if (!report_path.empty()) {
            std::ofstream report(report_path, std::ios::binary);
            if (!report) throw std::runtime_error("Cannot write report: " + report_path);
            report.write(output.constData(), output.size());
            report << '\\n';
            if (!report) throw std::runtime_error("Failed writing report: " + report_path);
        } else {
            std::cout.write(output.constData(), output.size());
            std::cout << '\\n';
        }
        // Exit zero denotes report generation, not a clearance approval.
        // Consumers must inspect JSON status: passed versus blocked.
        return 0;
    } catch (const Standard_Failure& failure) {
        const char* message = failure.GetMessageString();
        std::cerr << "forgepilot-tool-clearance: "
                  << (message != nullptr ? message : "OpenCASCADE failure") << '\\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "forgepilot-tool-clearance: " << error.what() << '\\n';
        return 2;
    }
}
