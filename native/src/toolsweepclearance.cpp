#include "forgepilot/tool_assembly_sweep_clearance.hpp"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QString>
#include <Standard_Failure.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <set>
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
    if (required_string(object, "units") != "mm" ||
        required_string(object, "coordinate_frame") != kCoordinateFrame ||
        required_string(object, "coordinate_convention") != kCoordinateConvention ||
        required_string(object, "geometry_type") != kGeometryType ||
        required_string(object, "accuracy_class") != kAccuracyClass) {
        throw std::invalid_argument("Unsupported tool-envelope units, coordinate or accuracy contract");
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

forgepilot::native::ToolGaugePlanePath read_pose_path_object(
    const QJsonObject& object
)
{
    forgepilot::native::ToolGaugePlanePath path_data;
    path_data.path_id = required_string(object, "path_id");
    path_data.source = required_string(object, "source");
    path_data.coordinate_frame = required_string(object, "coordinate_frame");
    path_data.pose_reference = required_string(object, "pose_reference");
    path_data.orientation_mode = required_string(object, "orientation_mode");

    const QJsonValue rotation_value = object.value(QStringLiteral("rotation_work_to_machine"));
    if (!rotation_value.isArray() || rotation_value.toArray().size() != 9) {
        throw std::invalid_argument("rotation_work_to_machine must contain exactly 9 values");
    }
    const QJsonArray rotation = rotation_value.toArray();
    for (qsizetype index = 0; index < rotation.size(); ++index) {
        if (!rotation[index].isDouble() || !std::isfinite(rotation[index].toDouble())) {
            throw std::invalid_argument("Toolpath rotation contains a non-numeric or non-finite value");
        }
        path_data.rotation_work_to_machine[static_cast<std::size_t>(index)] =
            rotation[index].toDouble();
    }

    const QJsonValue waypoints_value = object.value(QStringLiteral("waypoints_machine_mm"));
    if (!waypoints_value.isArray()) {
        throw std::invalid_argument("waypoints_machine_mm must be a JSON array");
    }
    const QJsonArray waypoints = waypoints_value.toArray();
    path_data.waypoints_machine_mm.reserve(static_cast<std::size_t>(waypoints.size()));
    for (const QJsonValue& waypoint_value : waypoints) {
        if (!waypoint_value.isArray() || waypoint_value.toArray().size() != 3) {
            throw std::invalid_argument("Each gauge-plane waypoint must contain exactly 3 values");
        }
        const QJsonArray point = waypoint_value.toArray();
        std::array<double, 3> coordinates{};
        for (qsizetype index = 0; index < point.size(); ++index) {
            if (!point[index].isDouble() || !std::isfinite(point[index].toDouble())) {
                throw std::invalid_argument("Gauge-plane waypoint contains a non-finite coordinate");
            }
            coordinates[static_cast<std::size_t>(index)] = point[index].toDouble();
        }
        path_data.waypoints_machine_mm.push_back(coordinates);
    }
    return path_data;
}

std::vector<forgepilot::native::ToolGaugePlanePath> read_pose_paths(
    const std::string& path,
    bool& bundle_input
)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open toolpath pose JSON: " + path);
    std::ostringstream contents;
    contents << input.rdbuf();

    QJsonParseError parse_error;
    const QJsonDocument document = QJsonDocument::fromJson(
        QByteArray::fromStdString(contents.str()), &parse_error);
    if (parse_error.error != QJsonParseError::NoError || !document.isObject()) {
        throw std::invalid_argument(
            "Invalid toolpath pose JSON: " + parse_error.errorString().toStdString());
    }
    const QJsonObject object = document.object();
    if (object.value(QStringLiteral("schema_version")).toInt(-1) != 1 ||
        required_string(object, "units") != "mm") {
        throw std::invalid_argument("Unsupported toolpath pose schema or units");
    }

    std::vector<forgepilot::native::ToolGaugePlanePath> result;
    const QJsonValue paths_value = object.value(QStringLiteral("paths"));
    bundle_input = !paths_value.isUndefined();
    if (!bundle_input) {
        result.push_back(read_pose_path_object(object));
    } else {
        if (!paths_value.isArray() || paths_value.toArray().isEmpty()) {
            throw std::invalid_argument("Pose bundle paths must be a non-empty JSON array");
        }
        const QJsonArray paths = paths_value.toArray();
        result.reserve(static_cast<std::size_t>(paths.size()));
        for (const QJsonValue& value : paths) {
            if (!value.isObject()) {
                throw std::invalid_argument("Each pose bundle path must be a JSON object");
            }
            result.push_back(read_pose_path_object(value.toObject()));
        }
    }

    std::set<std::string> path_ids;
    for (const auto& item : result) {
        if (!path_ids.insert(item.path_id).second) {
            throw std::invalid_argument("Pose bundle path_id values must be unique");
        }
    }
    if (result.empty()) {
        throw std::invalid_argument("At least one toolpath pose is required");
    }
    return result;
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

QJsonObject make_report(
    const forgepilot::native::SweptToolClearanceReport& clearance,
    const forgepilot::native::ToolGaugePlanePath& path,
    const std::string& pose_file,
    double required_clearance_mm,
    const std::vector<forgepilot::native::NamedSolidObstacle>& obstacles)
{
    QJsonArray checks;
    for (const auto& pair : clearance.pairs) {
        QJsonObject item;
        item.insert(QStringLiteral("component"), QString::fromStdString(pair.component));
        item.insert(QStringLiteral("component_role"), QString::fromStdString(pair.component_role));
        item.insert(QStringLiteral("obstacle"), QString::fromStdString(pair.obstacle));
        item.insert(QStringLiteral("path_segment_index"),
                    static_cast<qint64>(pair.path_segment_index));
        item.insert(QStringLiteral("relation"), QString::fromLatin1(
            forgepilot::native::solid_relation_name(pair.comparison.relation)));
        item.insert(QStringLiteral("minimum_distance_lower_bound_mm"),
                    pair.comparison.minimum_distance_mm);
        item.insert(QStringLiteral("intersection_volume_mm3"),
                    pair.comparison.intersection_volume_mm3);
        item.insert(QStringLiteral("required_clearance_mm"),
                    pair.comparison.required_clearance_mm);
        checks.append(item);
    }

    QJsonArray obstacle_items;
    for (const auto& obstacle : obstacles) {
        QJsonObject item;
        item.insert(QStringLiteral("name"), QString::fromStdString(obstacle.name));
        item.insert(QStringLiteral("source_step"), QString::fromStdString(obstacle.model.source_path));
        item.insert(QStringLiteral("solid_count"), static_cast<qint64>(obstacle.model.solid_count));
        item.insert(QStringLiteral("local_to_machine_transform_applied"),
                    obstacle.model.transform_applied);
        obstacle_items.append(item);
    }

    QJsonArray waypoints;
    for (const auto& point : path.waypoints_machine_mm) {
        waypoints.append(QJsonArray{point[0], point[1], point[2]});
    }
    QJsonArray rotation;
    for (double value : path.rotation_work_to_machine) rotation.append(value);

    QJsonObject report;
    report.insert(QStringLiteral("product"), QStringLiteral("ForgePilot"));
    report.insert(QStringLiteral("report_type"), QStringLiteral("swept_tool_assembly_clearance"));
    report.insert(QStringLiteral("status"), clearance.all_pairs_clear
        ? QStringLiteral("swept_clearance_passed") : QStringLiteral("swept_clearance_blocked"));
    report.insert(QStringLiteral("schema_version"), 1);
    report.insert(QStringLiteral("units"), QStringLiteral("mm"));
    report.insert(QStringLiteral("assembly_name"), QString::fromStdString(clearance.assembly_name));
    report.insert(QStringLiteral("assembly_revision"), QString::fromStdString(clearance.assembly_revision));
    report.insert(QStringLiteral("path_id"), QString::fromStdString(path.path_id));
    report.insert(QStringLiteral("pose_source"), QString::fromStdString(path.source));
    report.insert(QStringLiteral("pose_file"), QString::fromStdString(pose_file));
    report.insert(QStringLiteral("coordinate_frame"), QString::fromStdString(path.coordinate_frame));
    report.insert(QStringLiteral("pose_reference"), QString::fromStdString(path.pose_reference));
    report.insert(QStringLiteral("orientation_mode"), QString::fromStdString(path.orientation_mode));
    report.insert(QStringLiteral("rotation_work_to_machine"), rotation);
    report.insert(QStringLiteral("waypoints_machine_mm"), waypoints);
    report.insert(QStringLiteral("sweep_method"),
                  QStringLiteral("conservative_cylindrical_superset_per_linear_segment"));
    report.insert(QStringLiteral("conservative_over_approximation"), true);
    report.insert(QStringLiteral("required_clearance_mm"), required_clearance_mm);
    report.insert(QStringLiteral("swept_segment_count"),
                  static_cast<qint64>(clearance.swept_segment_count));
    report.insert(QStringLiteral("checked_component_count"),
                  static_cast<qint64>(clearance.checked_component_count));
    report.insert(QStringLiteral("checked_obstacle_count"),
                  static_cast<qint64>(clearance.checked_obstacle_count));
    report.insert(QStringLiteral("skipped_cutter_component_count"),
                  static_cast<qint64>(clearance.skipped_cutter_component_count));
    report.insert(QStringLiteral("obstacles"), obstacle_items);
    report.insert(QStringLiteral("checks"), checks);
    report.insert(QStringLiteral("all_non_cutting_components_clear"), clearance.all_pairs_clear);
    report.insert(QStringLiteral("collision_certificate"), false);
    report.insert(QStringLiteral("nc_generated"), false);
    report.insert(QStringLiteral("safety_note"), QStringLiteral(
        "Conservative swept-envelope review only. Each segment is enclosed by a cylinder "
        "large enough to contain the translated cylindrical component for fixed tool "
        "orientation. This can report false-positive proximity/interference. Coordinates "
        "must be verified machine-frame gauge-plane poses; CAM preview points are not "
        "automatically converted. Changing tool orientation, rotary axes, machine kinematics, "
        "controller behaviour and stock removal are not modeled. This is not a collision "
        "certificate or authorization to machine."));
    return report;
}

void print_usage(const char* executable)
{
    std::cerr << "Usage: " << executable
              << " <tool-envelope.json> <toolpath-gauge-poses.json|pose-bundle.json> <clearance-mm>"
              << " <obstacle.step> [obstacle.step ...]"
              << " [--obstacle-transform <obstacle.step> <local-to-machine-3x4.csv>]"
              << " [--report <report.json>]\n"
              << "Pose JSON may contain one machine-frame gauge-plane path or a paths[] bundle.\n"
              << "The sweep is a conservative cylindrical superset; it is not exact swept CAD.\n";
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
        const std::string pose_path = argv[2];
        const double required_clearance_mm = parse_clearance(argv[3]);
        std::vector<std::string> obstacle_paths;
        std::map<std::string, std::string> obstacle_transform_paths;
        std::string report_path;

        for (int index = 4; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--obstacle-transform") {
                if (index + 2 >= argc) {
                    throw std::invalid_argument(
                        "--obstacle-transform requires a STEP path and transform CSV");
                }
                const std::string obstacle = argv[++index];
                const std::string transform = argv[++index];
                if (!obstacle_transform_paths.emplace(obstacle, transform).second) {
                    throw std::invalid_argument("Obstacle transform supplied more than once: " + obstacle);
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
            if (std::find(obstacle_paths.begin(), obstacle_paths.end(), item.first) ==
                obstacle_paths.end()) {
                throw std::invalid_argument("Obstacle transform refers to an unlisted STEP file: " + item.first);
            }
        }

        const auto specification = read_tool_specification(envelope_path);
        const auto geometry = forgepilot::native::build_tool_assembly_geometry(specification);
        bool bundle_input = false;
        const auto paths = read_pose_paths(pose_path, bundle_input);

        std::vector<forgepilot::native::NamedSolidObstacle> obstacles;
        obstacles.reserve(obstacle_paths.size());
        for (const auto& obstacle : obstacle_paths) {
            if (obstacle_transform_paths.count(obstacle) != 0) {
                const auto transform = forgepilot::native::read_rigid_transform_csv(
                    obstacle_transform_paths.at(obstacle));
                obstacles.push_back({
                    obstacle,
                    forgepilot::native::import_solid_step(obstacle, transform)
                });
            } else {
                obstacles.push_back({obstacle, forgepilot::native::import_solid_step(obstacle)});
            }
        }

        QJsonArray path_reports;
        bool all_paths_clear = true;
        for (const auto& path_data : paths) {
            const auto clearance = forgepilot::native::check_tool_assembly_swept_clearance(
                geometry, path_data, obstacles, required_clearance_mm);
            all_paths_clear = all_paths_clear && clearance.all_pairs_clear;
            path_reports.append(make_report(
                clearance, path_data, pose_path, required_clearance_mm, obstacles));
        }

        QJsonObject rendered_report;
        if (!bundle_input) {
            rendered_report = path_reports[0].toObject();
        } else {
            rendered_report.insert(QStringLiteral("product"), QStringLiteral("ForgePilot"));
            rendered_report.insert(QStringLiteral("report_type"),
                                   QStringLiteral("swept_tool_assembly_clearance_bundle"));
            rendered_report.insert(QStringLiteral("status"), all_paths_clear
                ? QStringLiteral("swept_clearance_passed")
                : QStringLiteral("swept_clearance_blocked"));
            rendered_report.insert(QStringLiteral("schema_version"), 1);
            rendered_report.insert(QStringLiteral("units"), QStringLiteral("mm"));
            rendered_report.insert(QStringLiteral("path_count"), path_reports.size());
            rendered_report.insert(QStringLiteral("paths"), path_reports);
            rendered_report.insert(QStringLiteral("all_paths_clear"), all_paths_clear);
            rendered_report.insert(QStringLiteral("collision_certificate"), false);
            rendered_report.insert(QStringLiteral("nc_generated"), false);
            rendered_report.insert(QStringLiteral("safety_note"), QStringLiteral(
                "Each operation is checked independently using a conservative fixed-orientation "
                "cylindrical sweep. A bundle pass is not a collision certificate, machine safety "
                "approval or authorization to generate/run NC."));
        }
        const QByteArray output = QJsonDocument(rendered_report)
                                      .toJson(QJsonDocument::Indented);
        if (!report_path.empty()) {
            std::ofstream report(report_path, std::ios::binary);
            if (!report) throw std::runtime_error("Cannot write report: " + report_path);
            report.write(output.constData(), output.size());
            report << '\n';
            if (!report) throw std::runtime_error("Failed writing report: " + report_path);
        } else {
            std::cout.write(output.constData(), output.size());
            std::cout << '\n';
        }
        // Exit zero denotes report generation, not a clearance approval.
        return 0;
    } catch (const Standard_Failure& failure) {
        const char* message = failure.GetMessageString();
        std::cerr << "forgepilot-tool-sweep-clearance: "
                  << (message != nullptr ? message : "OpenCASCADE failure") << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "forgepilot-tool-sweep-clearance: " << error.what() << '\n';
        return 2;
    }
}
