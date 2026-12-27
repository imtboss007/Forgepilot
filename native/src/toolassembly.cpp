#include "forgepilot/tool_assembly_geometry.hpp"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QString>
#include <Standard_Failure.hxx>

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
constexpr const char* kGeometryType = "coaxial_cylinder_envelope";
constexpr const char* kAccuracyClass =
    "declared_envelope_only_not_exact_component_cad";
constexpr const char* kCoordinateFrame = "tool_gauge_plane";
constexpr const char* kCoordinateConvention =
    "gauge_plane_origin_negative_z_toward_workpiece";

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

forgepilot::native::ToolAssemblyEnvelopeSpec parse_specification(
    const QJsonObject& object
)
{
    if (object.value(QStringLiteral("schema_version")).toInt(-1) != 1) {
        throw std::invalid_argument("Unsupported tool-envelope JSON schema_version");
    }
    if (required_string(object, "units") != "mm") {
        throw std::invalid_argument("Tool-envelope JSON units must be mm");
    }
    if (required_string(object, "coordinate_frame") != kCoordinateFrame) {
        throw std::invalid_argument("Unsupported tool-envelope coordinate_frame");
    }
    if (required_string(object, "coordinate_convention") != kCoordinateConvention) {
        throw std::invalid_argument("Unsupported tool-envelope coordinate_convention");
    }
    if (required_string(object, "geometry_type") != kGeometryType) {
        throw std::invalid_argument("Unsupported tool-envelope geometry_type");
    }
    if (required_string(object, "accuracy_class") != kAccuracyClass) {
        throw std::invalid_argument("Unsupported tool-envelope accuracy_class");
    }

    forgepilot::native::ToolAssemblyEnvelopeSpec specification;
    specification.assembly_name = required_string(object, "assembly_name");
    specification.gauge_length_mm = required_number(object, "gauge_length_mm");
    specification.revision = required_string(object, "revision");
    specification.coordinate_convention =
        required_string(object, "coordinate_convention");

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
        const QJsonObject segment_object = value.toObject();
        if (required_string(segment_object, "geometry_type") != kGeometryType) {
            throw std::invalid_argument("Unsupported segment geometry_type");
        }
        if (required_string(segment_object, "accuracy_class") != kAccuracyClass) {
            throw std::invalid_argument("Unsupported segment accuracy_class");
        }

        forgepilot::native::AxialCylinderEnvelopeSpec segment;
        segment.component = required_string(segment_object, "component");
        segment.role = parse_role(required_string(segment_object, "role"));
        segment.radius_mm = required_number(segment_object, "radius_mm");
        segment.z_min_mm = required_number(segment_object, "z_min_mm");
        segment.z_max_mm = required_number(segment_object, "z_max_mm");
        segment.geometry_source = required_string(segment_object, "source");
        specification.segments.push_back(std::move(segment));
    }
    return specification;
}

QJsonObject make_report(const forgepilot::native::ToolAssemblyGeometry& geometry)
{
    QJsonArray components;
    for (const auto& component : geometry.components) {
        QJsonObject item;
        item.insert(QStringLiteral("component"), QString::fromStdString(component.component));
        item.insert(QStringLiteral("role"), QString::fromLatin1(
            forgepilot::native::tool_component_role_name(component.role)));
        item.insert(QStringLiteral("geometry_type"), QString::fromStdString(component.geometry_type));
        item.insert(QStringLiteral("accuracy_class"), QString::fromStdString(component.accuracy_class));
        item.insert(QStringLiteral("geometry_source"), QString::fromStdString(component.geometry_source));
        item.insert(QStringLiteral("assembly_revision"), QString::fromStdString(component.assembly_revision));
        item.insert(QStringLiteral("radius_mm"), component.radius_mm);
        item.insert(QStringLiteral("z_min_mm"), component.z_min_mm);
        item.insert(QStringLiteral("z_max_mm"), component.z_max_mm);
        item.insert(QStringLiteral("height_mm"), component.z_max_mm - component.z_min_mm);
        item.insert(QStringLiteral("brep_valid"), true);
        item.insert(QStringLiteral("solid_count"), 1);
        components.append(item);
    }

    QJsonObject report;
    report.insert(QStringLiteral("product"), QStringLiteral("ForgePilot"));
    report.insert(QStringLiteral("report_type"), QStringLiteral("native_tool_assembly_geometry"));
    report.insert(QStringLiteral("status"), QStringLiteral("geometry_built_for_review"));
    report.insert(QStringLiteral("schema_version"), 1);
    report.insert(QStringLiteral("units"), QStringLiteral("mm"));
    report.insert(QStringLiteral("coordinate_frame"), QString::fromLatin1(kCoordinateFrame));
    report.insert(QStringLiteral("coordinate_convention"), QString::fromStdString(
        geometry.coordinate_convention));
    report.insert(QStringLiteral("axis_direction"), QStringLiteral("positive_z_away_from_workpiece"));
    report.insert(QStringLiteral("assembly_name"), QString::fromStdString(geometry.assembly_name));
    report.insert(QStringLiteral("assembly_revision"), QString::fromStdString(geometry.revision));
    report.insert(QStringLiteral("gauge_length_mm"), geometry.gauge_length_mm);
    report.insert(QStringLiteral("geometry_type"), QString::fromLatin1(kGeometryType));
    report.insert(QStringLiteral("accuracy_class"), QString::fromLatin1(kAccuracyClass));
    report.insert(QStringLiteral("components"), components);
    report.insert(QStringLiteral("brep_validation_performed"), true);
    report.insert(QStringLiteral("all_component_solids_valid"), true);
    report.insert(QStringLiteral("collision_check_performed"), false);
    report.insert(QStringLiteral("collision_certificate"), false);
    report.insert(QStringLiteral("nc_generated"), false);
    report.insert(
        QStringLiteral("safety_note"),
        QStringLiteral(
            "Each component is a declared coaxial cylindrical envelope, not exact CAD "
            "for a complex cutter, holder or spindle. No collision or machining approval "
            "is implied."));
    return report;
}

void print_usage(const char* executable)
{
    std::cerr << "Usage: " << executable
              << " <tool-envelope.json> [report.json]\n"
              << "Builds one native OpenCASCADE B-rep solid per declared envelope segment.\n"
              << "Input is the version-1 JSON payload exported by ToolAssemblyEnvelope.\n";
}
}  // namespace

int main(int argc, char** argv)
{
    if (argc < 2 || argc > 3) {
        print_usage(argv[0]);
        return 64;
    }

    try {
        std::ifstream input(argv[1], std::ios::binary);
        if (!input) {
            throw std::runtime_error(std::string("Cannot open tool-envelope JSON: ") + argv[1]);
        }
        std::ostringstream contents;
        contents << input.rdbuf();

        QJsonParseError parse_error;
        const QJsonDocument document = QJsonDocument::fromJson(
            QByteArray::fromStdString(contents.str()), &parse_error);
        if (parse_error.error != QJsonParseError::NoError || !document.isObject()) {
            throw std::invalid_argument(
                "Invalid tool-envelope JSON: " + parse_error.errorString().toStdString());
        }

        const auto specification = parse_specification(document.object());
        const auto geometry =
            forgepilot::native::build_tool_assembly_geometry(specification);
        const QByteArray report = QJsonDocument(make_report(geometry))
                                      .toJson(QJsonDocument::Indented);
        if (argc == 3) {
            std::ofstream output(argv[2], std::ios::binary);
            if (!output) {
                throw std::runtime_error(std::string("Cannot write report: ") + argv[2]);
            }
            output.write(report.constData(), report.size());
            output << '\n';
            if (!output) {
                throw std::runtime_error(std::string("Failed writing report: ") + argv[2]);
            }
        } else {
            std::cout.write(report.constData(), report.size());
            std::cout << '\n';
        }
        return 0;
    } catch (const Standard_Failure& failure) {
        const char* message = failure.GetMessageString();
        std::cerr << "forgepilot-tool-assembly: "
                  << (message != nullptr ? message : "OpenCASCADE failure") << '\n';
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "forgepilot-tool-assembly: " << error.what() << '\n';
        return 2;
    }
}
