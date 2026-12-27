#include "forgepilot/step_recognition.hpp"

#include "tooling/adapter/pocket/PocketAutomaticToolpath.h"
#include "tooling/library/ToolLibraryStorage.h"
#include "toolpath/pocket/geometry/PocketRegionBuilder.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

const char* moveTypeName(oap::toolpath::ToolpathMoveType type) noexcept
{
    switch (type) {
        case oap::toolpath::ToolpathMoveType::Rapid: return "rapid";
        case oap::toolpath::ToolpathMoveType::Plunge: return "plunge";
        case oap::toolpath::ToolpathMoveType::Cut: return "cut";
        case oap::toolpath::ToolpathMoveType::Retract: return "retract";
    }
    return "unknown";
}

QJsonArray pointJson(const gp_Pnt& point)
{
    return QJsonArray{point.X(), point.Y(), point.Z()};
}

QJsonObject moveJson(const oap::toolpath::ToolpathMove& move)
{
    return {
        {QStringLiteral("type"), QString::fromLatin1(moveTypeName(move.type))},
        {QStringLiteral("from_mm"), pointJson(move.from)},
        {QStringLiteral("to_mm"), pointJson(move.to)},
        {QStringLiteral("feed_mm_min"), move.feed},
        {QStringLiteral("depth_index"), move.depthIndex},
        {QStringLiteral("loop_sequence"), move.loopSequence},
    };
}

QJsonArray stringArray(const std::vector<std::string>& values)
{
    QJsonArray result;
    for (const auto& value : values)
        result.append(QString::fromStdString(value));
    return result;
}

void printUsage(const char* executable)
{
    std::cerr
        << "Usage: " << executable
        << " <part.step|part.stp> <tool-library.oaptl|tool-library.fctl>"
        << " [report.json]\n"
        << "Imports STEP, builds regions from recognized three-axis slots/pockets,"
           " selects registered milling tools and generates neutral pocket-toolpath preview data.\n"
        << "It does NOT generate controller NC code or certify fixture, holder or machine clearance.\n";
}

}  // namespace

int main(int argc, char** argv)
{
    QCoreApplication application(argc, argv);
    if (argc < 3 || argc > 4) {
        printUsage(argv[0]);
        return 64;
    }

    const QString stepPath = QString::fromUtf8(argv[1]);
    const QString libraryPath = QString::fromUtf8(argv[2]);
    const QString reportPath =
        argc == 4 ? QString::fromUtf8(argv[3]) : QString();

    QJsonObject report{
        {QStringLiteral("product"), QStringLiteral("ForgePilot")},
        {QStringLiteral("report_type"),
         QStringLiteral("neutral_slot_pocket_toolpath_preview")},
        {QStringLiteral("nc_generated"), false},
        {QStringLiteral("machine_fixture_collision_validation"),
         QStringLiteral("not_performed")},
        {QStringLiteral("requires_engineer_review"), true},
    };

    try {
        oap::tooling::ToolLibrary library;
        QString libraryError;
        if (!oap::tooling::ToolLibraryStorage::loadLibrary(
                libraryPath, library, &libraryError)) {
            throw std::runtime_error(
                "Cannot load tool library: " + libraryError.toStdString());
        }

        QString validationError;
        if (!library.isValid(&validationError)) {
            throw std::runtime_error(
                "Tool library is invalid: " + validationError.toStdString());
        }

        auto imported =
            forgepilot::native::import_step(stepPath.toUtf8().toStdString());
        if (!imported.ok()) {
            report.insert(QStringLiteral("status"),
                          QStringLiteral("step_import_failed"));
            const QByteArray json =
                QJsonDocument(report).toJson(QJsonDocument::Indented);
            std::cout.write(json.constData(), json.size());
            std::cout << '\n';
            return 2;
        }

        const auto recognition =
            forgepilot::native::recognize_features(imported);

        std::vector<oap::toolpath::RootInnerWirePocketSource> sources;
        sources.reserve(recognition.pocket_sources.size());
        for (const auto& source : recognition.pocket_sources) {
            oap::toolpath::RootInnerWirePocketSource mapped;
            mapped.kind = source.kind == "slot"
                ? oap::FeatureKind::Slot
                : oap::FeatureKind::Pocket;
            mapped.sourceFaceIds = source.source_face_ids;
            mapped.rootFaceId = source.root_face_id;
            mapped.rootWireId = source.root_wire_id;
            mapped.allowOpenSectionContours =
                source.allow_open_section_contours;
            mapped.openBoundaryFaceCount =
                source.open_boundary_face_count;
            sources.push_back(std::move(mapped));
        }

        std::vector<oap::toolpath::SkippedRegion> skipped;
        oap::toolpath::PocketRegionBuildOptions buildOptions;
        buildOptions.discretizationDeflection = 0.01;
        buildOptions.tolerance = 1.0e-5;
        const auto regions =
            oap::toolpath::PocketRegionBuilder().buildRootInnerWireRegions(
                sources, *imported.indexer, buildOptions, &skipped);

        oap::toolpath::ToolpathParams params;
        params.depth.useFeatureDepth = true;
        params.depth.stepDown = 2.0;
        params.depth.finishDepth = 0.0;
        params.clearing.stepOverPercent = 40.0;
        params.clearing.precision = 3;

        oap::tooling::PocketAutomaticToolpathResult generated;
        if (!regions.empty()) {
            generated = oap::tooling::PocketAutomaticToolpath().generate(
                library, regions, params, "FORGEPILOT_SLOT_POCKET", nullptr);
        } else {
            generated.error = "No valid pocket/slot machining regions were built from native recognition.";
        }

        QJsonArray regionJson;
        for (std::size_t index = 0; index < regions.size(); ++index) {
            const auto& region = regions[index];
            regionJson.append(QJsonObject{
                {QStringLiteral("region_index"), static_cast<int>(index)},
                {QStringLiteral("kind"),
                 region.kind == oap::FeatureKind::Slot
                    ? QStringLiteral("slot") : QStringLiteral("pocket")},
                {QStringLiteral("source_face_ids"),
                 stringArray(region.sourceFaceIds)},
                {QStringLiteral("floor_face_id"),
                 QString::fromStdString(region.floorFaceId)},
                {QStringLiteral("depth_mm"), region.depth},
                {QStringLiteral("floor_area_mm2"), region.floorArea},
                {QStringLiteral("boundary_point_count"),
                 static_cast<int>(region.boundary.points.size())},
                {QStringLiteral("island_count"),
                 static_cast<int>(region.islands.size())},
                {QStringLiteral("section_face_count"), region.sectionFaceCount},
            });
        }

        QJsonArray skippedJson;
        for (const auto& item : skipped) {
            skippedJson.append(QJsonObject{
                {QStringLiteral("kind"),
                 item.kind == oap::FeatureKind::Slot
                    ? QStringLiteral("slot") : QStringLiteral("pocket")},
                {QStringLiteral("source_face_ids"),
                 stringArray(item.sourceFaceIds)},
                {QStringLiteral("reason"), QString::fromStdString(item.reason)},
                {QStringLiteral("diagnostic_code"),
                 static_cast<int>(item.diagnostic.code)},
            });
        }

        QJsonArray operations;
        int moveCount = 0;
        int cuttingMoveCount = 0;
        for (const auto& operation : generated.batch.operations) {
            QJsonArray moves;
            for (const auto& move : operation.clearing.moves) {
                moves.append(moveJson(move));
                ++moveCount;
                if (move.type == oap::toolpath::ToolpathMoveType::Cut ||
                    move.type == oap::toolpath::ToolpathMoveType::Plunge) {
                    ++cuttingMoveCount;
                }
            }
            operations.append(QJsonObject{
                {QStringLiteral("operation_id"),
                 QString::fromStdString(operation.operationId)},
                {QStringLiteral("kind"),
                 operation.kind == oap::FeatureKind::Slot
                    ? QStringLiteral("slot") : QStringLiteral("pocket")},
                {QStringLiteral("source_region_index"),
                 operation.sourceRegionIndex},
                {QStringLiteral("floor_face_id"),
                 QString::fromStdString(operation.floorFaceId)},
                {QStringLiteral("tool_number"), operation.tool.toolNumber},
                {QStringLiteral("tool_id"),
                 QString::fromStdString(operation.tool.toolId)},
                {QStringLiteral("tool_name"),
                 QString::fromStdString(operation.tool.toolName)},
                {QStringLiteral("tool_diameter_mm"), operation.tool.diameter},
                {QStringLiteral("move_count"), static_cast<int>(moves.size())},
                {QStringLiteral("moves"), moves},
            });
        }

        QJsonArray stages;
        for (const auto& stage : generated.stages) {
            stages.append(QJsonObject{
                {QStringLiteral("tool_number"), stage.tool.toolNumber},
                {QStringLiteral("tool_id"), QString::fromStdString(stage.tool.toolId)},
                {QStringLiteral("tool_name"), QString::fromStdString(stage.tool.toolName)},
                {QStringLiteral("tool_diameter_mm"), stage.tool.diameter},
                {QStringLiteral("previous_tool_diameter_mm"),
                 stage.previousToolDiameter},
                {QStringLiteral("operation_count"), stage.operationCount},
                {QStringLiteral("movement_distance_mm"), stage.movementDistance},
                {QStringLiteral("cutting_distance_mm"), stage.cuttingDistance},
            });
        }

        QJsonArray stageAudits;
        for (const auto& audit : generated.stageAudits) {
            QJsonArray failures;
            for (const auto& failure : audit.failureDetails)
                failures.append(QString::fromStdString(failure));
            stageAudits.append(QJsonObject{
                {QStringLiteral("tool_number"), audit.tool.toolNumber},
                {QStringLiteral("tool_name"), QString::fromStdString(audit.tool.toolName)},
                {QStringLiteral("usable"), audit.usable},
                {QStringLiteral("safety_validated"), audit.safetyValidated},
                {QStringLiteral("operation_count"), audit.operationCount},
                {QStringLiteral("failed_region_count"), audit.failedRegionCount},
                {QStringLiteral("validation_error_count"), audit.validationErrorCount},
                {QStringLiteral("validation_warning_count"), audit.validationWarningCount},
                {QStringLiteral("failure_details"), failures},
            });
        }

        QJsonArray validationIssues;
        for (const auto& issue : generated.batch.validation.issues) {
            validationIssues.append(QJsonObject{
                {QStringLiteral("severity"),
                 issue.severity == oap::toolpath::ToolpathIssueSeverity::Error
                    ? QStringLiteral("error") : QStringLiteral("warning")},
                {QStringLiteral("code"), QString::fromStdString(issue.code)},
                {QStringLiteral("message"), QString::fromStdString(issue.message)},
                {QStringLiteral("operation_id"),
                 QString::fromStdString(issue.operationId)},
                {QStringLiteral("move_index"), issue.moveIndex},
            });
        }

        QJsonArray safetyIssues;
        for (const auto& issue : generated.batch.safetyValidation.issues) {
            safetyIssues.append(QJsonObject{
                {QStringLiteral("severity"),
                 issue.severity == oap::toolpath::ToolpathIssueSeverity::Error
                    ? QStringLiteral("error") : QStringLiteral("warning")},
                {QStringLiteral("code"), QString::fromStdString(issue.code)},
                {QStringLiteral("message"), QString::fromStdString(issue.message)},
                {QStringLiteral("operation_id"),
                 QString::fromStdString(issue.operationId)},
                {QStringLiteral("move_index"), issue.moveIndex},
            });
        }

        const bool generatedPaths =
            !generated.batch.operations.empty() && moveCount > 0;
        const bool validationOk =
            generated.batch.validation.ok() &&
            generated.batch.safetyValidation.ok();
        report.insert(
            QStringLiteral("status"),
            generatedPaths ? QStringLiteral("preview_generated")
                           : QStringLiteral("needs_review"));
        report.insert(QStringLiteral("source_step"), stepPath);
        report.insert(QStringLiteral("source_tool_library"), libraryPath);
        report.insert(QStringLiteral("recognized_pocket_source_count"),
                      static_cast<int>(recognition.pocket_sources.size()));
        report.insert(QStringLiteral("built_region_count"),
                      static_cast<int>(regions.size()));
        report.insert(QStringLiteral("skipped_region_count"),
                      static_cast<int>(skipped.size()));
        report.insert(QStringLiteral("operation_count"),
                      static_cast<int>(generated.batch.operations.size()));
        report.insert(QStringLiteral("move_count"), moveCount);
        report.insert(QStringLiteral("cutting_or_plunge_move_count"),
                      cuttingMoveCount);
        report.insert(QStringLiteral("candidate_tool_count"),
                      generated.candidateToolCount);
        report.insert(QStringLiteral("generated_stage_count"),
                      generated.generatedStageCount);
        report.insert(QStringLiteral("selected_stage_materialization_count"),
                      generated.selectedStageMaterializationCount);
        report.insert(QStringLiteral("pocket_regions"), regionJson);
        report.insert(QStringLiteral("skipped_regions"), skippedJson);
        report.insert(QStringLiteral("operations"), operations);
        report.insert(QStringLiteral("selected_tool_stages"), stages);
        report.insert(QStringLiteral("stage_audits"), stageAudits);
        report.insert(QStringLiteral("validation"), QJsonObject{
            {QStringLiteral("ok"), generated.batch.validation.ok()},
            {QStringLiteral("warning_count"), generated.batch.validation.warningCount},
            {QStringLiteral("error_count"), generated.batch.validation.errorCount},
            {QStringLiteral("issues"), validationIssues},
        });
        report.insert(QStringLiteral("geometry_safety_validation"), QJsonObject{
            {QStringLiteral("performed"),
             generated.batch.safetyValidationPerformed},
            {QStringLiteral("ok"), generated.batch.safetyValidation.ok()},
            {QStringLiteral("warning_count"),
             generated.batch.safetyValidation.warningCount},
            {QStringLiteral("error_count"),
             generated.batch.safetyValidation.errorCount},
            {QStringLiteral("issues"), safetyIssues},
        });
        report.insert(QStringLiteral("automatic_planner"), QJsonObject{
            {QStringLiteral("ok"), generated.ok()},
            {QStringLiteral("error"), QString::fromStdString(generated.error)},
            {QStringLiteral("baseline_small_tool_cutting_distance"),
             generated.baselineSmallToolCuttingDistance},
            {QStringLiteral("selected_cutting_distance"),
             generated.selectedCuttingDistance},
        });
        report.insert(
            QStringLiteral("safety_notice"),
            QStringLiteral(
                "Neutral slot/pocket path preview only. The upstream geometric "
                "safety validation is not a machine collision certificate. This "
                "command does not validate vise/clamps, fixture hardware, holder "
                "and shank assemblies, spindle head, full machine travel, controller "
                "specifics or actual stock allowance. It does not output NC code. "
                "Confirm the setup, material, stock, datums, tools, feeds/speeds and "
                "all moves in a target-machine simulation before prove-out.")
        );

        const QByteArray json =
            QJsonDocument(report).toJson(QJsonDocument::Indented);
        if (reportPath.isEmpty()) {
            std::cout.write(json.constData(), json.size());
            std::cout << '\n';
        } else {
            QFile file(reportPath);
            if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                throw std::runtime_error(
                    "Cannot write report file: " + file.errorString().toStdString());
            }
            if (file.write(json) != json.size()) {
                throw std::runtime_error(
                    "Incomplete write while saving pocket toolpath report");
            }
        }
        return generatedPaths && validationOk ? 0 : 3;
    } catch (const std::exception& error) {
        report.insert(QStringLiteral("status"), QStringLiteral("error"));
        report.insert(QStringLiteral("error"), QString::fromUtf8(error.what()));
        const QByteArray json =
            QJsonDocument(report).toJson(QJsonDocument::Indented);
        std::cout.write(json.constData(), json.size());
        std::cout << '\n';
        return 1;
    }
}
