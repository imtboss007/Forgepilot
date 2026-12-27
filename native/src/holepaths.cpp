#include "forgepilot/step_recognition.hpp"

#include "analysis/MoldCoordinateFrame.h"
#include "tooling/adapter/hole/HoleAutomaticToolpath.h"
#include "tooling/adapter/hole/HoleMachiningInputMapper.h"
#include "tooling/library/ToolLibraryStorage.h"
#include "toolpath/core/ToolpathMoves.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <string>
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

const char* strategyName(
    oap::toolpath::HoleMachiningStrategy strategy) noexcept
{
    switch (strategy) {
        case oap::toolpath::HoleMachiningStrategy::Auto: return "auto";
        case oap::toolpath::HoleMachiningStrategy::SmallDrill: return "small_drill";
        case oap::toolpath::HoleMachiningStrategy::MediumHelical: return "medium_helical";
        case oap::toolpath::HoleMachiningStrategy::LargeLayeredSpiral: return "large_layered_spiral";
    }
    return "unknown";
}

const char* drillCycleTypeName(
    oap::toolpath::ToolpathDrillCycleType type) noexcept
{
    switch (type) {
        case oap::toolpath::ToolpathDrillCycleType::Drilling: return "drilling";
        case oap::toolpath::ToolpathDrillCycleType::Dwell: return "dwell";
        case oap::toolpath::ToolpathDrillCycleType::Peck: return "peck";
        case oap::toolpath::ToolpathDrillCycleType::ChipBreak: return "chip_break";
        case oap::toolpath::ToolpathDrillCycleType::Tapping: return "tapping";
    }
    return "unknown";
}

const oap::toolpath::ToolpathDrillCycle* drillCycleOf(
    const oap::toolpath::HoleMachiningOperation& operation) noexcept
{
    for (const auto& primitive : operation.primitives) {
        if (primitive.type == oap::toolpath::ToolpathPrimitiveType::DrillCycle)
            return &primitive.drillCycle;
    }
    return nullptr;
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

QJsonObject diagnosticJson(const oap::toolpath::ToolpathDiagnostic& diagnostic)
{
    const char* severity = "info";
    switch (diagnostic.severity) {
        case oap::toolpath::ToolpathDiagnosticSeverity::Info:
            severity = "info";
            break;
        case oap::toolpath::ToolpathDiagnosticSeverity::Warning:
            severity = "warning";
            break;
        case oap::toolpath::ToolpathDiagnosticSeverity::Error:
            severity = "error";
            break;
    }
    return {
        {QStringLiteral("code"),
         QString::fromLatin1(
             oap::toolpath::toolpathDiagnosticCodeName(diagnostic.code))},
        {QStringLiteral("severity"), QString::fromLatin1(severity)},
        {QStringLiteral("message"), QString::fromStdString(diagnostic.message)},
        {QStringLiteral("source_index"), diagnostic.sourceIndex},
        {QStringLiteral("operation_id"),
         QString::fromStdString(diagnostic.operationId)},
    };
}

QJsonObject operationJson(
    const oap::toolpath::HoleMachiningOperation& operation)
{
    QJsonArray moves;
    for (const auto& move : operation.moves) {
        moves.append(moveJson(move));
    }

    const auto& tool = operation.tool;
    gp_Vec inwardAxis(operation.entry, operation.bottom);
    const double inwardLength = inwardAxis.Magnitude();
    if (!std::isfinite(inwardLength) || inwardLength <= 1.0e-7) {
        throw std::runtime_error("Cannot export tool axis for operation with invalid entry/bottom points");
    }
    inwardAxis.Normalize();
    QJsonObject result{
        {QStringLiteral("operation_id"),
         QString::fromStdString(operation.operationId)},
        {QStringLiteral("source_hole_index"), operation.sourceHoleIndex},
        {QStringLiteral("setup_index"), operation.setupIndex},
        {QStringLiteral("setup_face"),
         QString::fromLatin1(oap::moldSetupFaceName(operation.setupFace))},
        {QStringLiteral("phase"),
         QString::fromLatin1(
             oap::toolpath::holeMachiningPhaseName(operation.phase))},
        {QStringLiteral("strategy"),
         QString::fromLatin1(strategyName(operation.strategy))},
        {QStringLiteral("tool_number"), tool.toolNumber},
        {QStringLiteral("tool_id"), QString::fromStdString(tool.toolId)},
        {QStringLiteral("tool_name"), QString::fromStdString(tool.toolName)},
        {QStringLiteral("tool_diameter_mm"), tool.diameter},
        {QStringLiteral("coordinate_frame"), QStringLiteral("step_model_world")},
        {QStringLiteral("path_point_reference"), QStringLiteral("cutter_end_reference_point")},
        {QStringLiteral("tool_axis_inward_step_world"), QJsonArray{
            inwardAxis.X(), inwardAxis.Y(), inwardAxis.Z()}},
        {QStringLiteral("entry_mm"), pointJson(operation.entry)},
        {QStringLiteral("bottom_mm"), pointJson(operation.bottom)},
        {QStringLiteral("move_count"), static_cast<int>(moves.size())},
        {QStringLiteral("moves"), moves},
    };

    if (const auto* cycle = drillCycleOf(operation)) {
        result.insert(QStringLiteral("drill_cycle"), QJsonObject{
            {QStringLiteral("type"),
             QString::fromLatin1(drillCycleTypeName(cycle->type))},
            {QStringLiteral("nominal_depth_mm"), cycle->nominalDepth},
            {QStringLiteral("depth_diameter_ratio"), cycle->depthDiameterRatio},
            {QStringLiteral("peck_depth_mm"), cycle->peckDepth},
            {QStringLiteral("chip_break_retract_mm"), cycle->chipBreakRetract},
            {QStringLiteral("reentry_clearance_mm"), cycle->reentryClearance},
            {QStringLiteral("retract_mm"), pointJson(cycle->retract)},
            {QStringLiteral("entry_mm"), pointJson(cycle->entry)},
            {QStringLiteral("bottom_mm"), pointJson(cycle->bottom)},
            {QStringLiteral("axis"), QJsonArray{
                cycle->axis.X(), cycle->axis.Y(), cycle->axis.Z()}},
        });
    }
    return result;
}

bool hasVerifiedChipBreakEntry(
    const oap::toolpath::HoleMachiningOperation& operation)
{
    if (operation.strategy !=
        oap::toolpath::HoleMachiningStrategy::SmallDrill) {
        return false;
    }
    const auto* cycle = drillCycleOf(operation);
    if (!cycle ||
        cycle->type != oap::toolpath::ToolpathDrillCycleType::ChipBreak) {
        return false;
    }

    const oap::toolpath::ToolpathMove* firstCut = nullptr;
    for (const auto& move : operation.moves) {
        if (move.type == oap::toolpath::ToolpathMoveType::Cut) {
            firstCut = &move;
            break;
        }
    }
    if (!firstCut || !std::isfinite(firstCut->feed) || firstCut->feed <= 0.0)
        return false;

    gp_Vec axis = cycle->axis;
    const double axisLength = axis.Magnitude();
    if (!std::isfinite(axisLength) || axisLength <= 1.0e-7)
        return false;
    axis.Normalize();

    const gp_Vec fromOffset(cycle->retract, firstCut->from);
    const gp_Vec toOffset(cycle->retract, firstCut->to);
    const double fromDepth = fromOffset.Dot(axis);
    const double toDepth = toOffset.Dot(axis);
    const gp_Vec fromRadial = fromOffset - axis.Multiplied(fromDepth);
    const gp_Vec toRadial = toOffset - axis.Multiplied(toDepth);

    // The pinned upstream G73 generator starts axial feed from the R/retract
    // plane as a Cut move. Explain only that exact, evidenced movement shape.
    constexpr double tolerance = 1.0e-6;
    return std::abs(fromDepth) <= tolerance &&
           toDepth > tolerance &&
           fromRadial.Magnitude() <= tolerance &&
           toRadial.Magnitude() <= tolerance;
}

QJsonArray diagnosticsJson(
    const std::vector<oap::toolpath::ToolpathDiagnostic>& diagnostics)
{
    QJsonArray result;
    for (const auto& diagnostic : diagnostics) {
        result.append(diagnosticJson(diagnostic));
    }
    return result;
}

void printUsage(const char* executable)
{
    std::cerr
        << "Usage: " << executable
        << " <part.step|part.stp> <tool-library.oaptl|tool-library.fctl>"
        << " [report.json]\n"
        << "Imports STEP, resolves recognized holes, selects registered tools"
           " and generates neutral hole-toolpath preview data.\n"
        << "It does NOT generate controller NC code or certify machine,"
           " stock, fixture or holder collision safety.\n";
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
         QStringLiteral("neutral_hole_toolpath_preview")},
        {QStringLiteral("nc_generated"), false},
        {QStringLiteral("collision_validation"),
         QStringLiteral("not_performed")},
        {QStringLiteral("requires_engineer_review"), true},
        {QStringLiteral("coordinate_frame"), QStringLiteral("step_model_world")},
        {QStringLiteral("path_point_reference"), QStringLiteral("cutter_end_reference_point")},
        {QStringLiteral("step_to_machine_transform_applied"), false},
        {QStringLiteral("upstream_engine"), QStringLiteral("OpenAutoPath")},
        {QStringLiteral("upstream_revision"), QStringLiteral("778ef2b19cf268fffcd8121e57930c05a3b28331")},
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

        auto imported = forgepilot::native::import_step(stepPath.toUtf8().toStdString());
        if (!imported.ok()) {
            report.insert(QStringLiteral("status"), QStringLiteral("step_import_failed"));
            report.insert(
                QStringLiteral("step_import_status"),
                static_cast<int>(imported.report.status));
            const QByteArray json =
                QJsonDocument(report).toJson(QJsonDocument::Indented);
            std::cout.write(json.constData(), json.size());
            std::cout << '\n';
            return 2;
        }

        const auto recognition =
            forgepilot::native::recognize_features(imported);
        const auto frame =
            oap::MoldCoordinateFrame::fromModel(*imported.model);

        oap::Bbox bounds;
        for (const auto& unit : imported.model->units) {
            bounds.merge(unit.bbox);
        }
        if (!bounds.valid() || !frame.isValid) {
            throw std::runtime_error(
                "Could not derive a valid workpiece bounding box and coordinate frame");
        }

        const auto inputs =
            oap::tooling::HoleMachiningInputMapper().resolve(
                recognition.hole_recognition.holeGeometries, bounds, frame);

        std::size_t readyInputs = 0;
        for (const auto& input : inputs) {
            if (input.ready()) {
                ++readyInputs;
            }
        }

        oap::toolpath::ToolpathParams params;
        // A centre-drill stage is only planned when a matching registered tool
        // is supplied. The default preview avoids silently inventing one.
        params.hole.useCenterSpot = false;

        const auto generated =
            oap::tooling::HoleAutomaticToolpath().generate(
                library, inputs, params, nullptr, nullptr);
        const auto& batch = generated.batch;
        const auto& machining = batch.machining;

        QJsonArray operations;
        int moveCount = 0;
        int cuttingMoveCount = 0;
        for (const auto& operation : machining.operations) {
            operations.append(operationJson(operation));
            moveCount += static_cast<int>(operation.moves.size());
            for (const auto& move : operation.moves) {
                if (move.type == oap::toolpath::ToolpathMoveType::Cut ||
                    move.type == oap::toolpath::ToolpathMoveType::Plunge) {
                    ++cuttingMoveCount;
                }
            }
        }

        QJsonArray selectionBatches;
        for (const auto& selected : generated.selection.batches) {
            selectionBatches.append(QJsonObject{
                {QStringLiteral("setup_index"), selected.setupIndex},
                {QStringLiteral("setup_face"),
                 QString::fromLatin1(oap::moldSetupFaceName(selected.setupFace))},
                {QStringLiteral("tool_number"), selected.tool.toolNumber},
                {QStringLiteral("tool_id"), QString::fromStdString(selected.tool.toolId)},
                {QStringLiteral("tool_name"), QString::fromStdString(selected.tool.toolName)},
                {QStringLiteral("task_count"), static_cast<int>(selected.tasks.size())},
            });
        }

        QJsonArray validationIssues;
        for (const auto& issue : batch.validation.issues) {
            const char* severity =
                issue.severity == oap::toolpath::ToolpathIssueSeverity::Error
                    ? "error" : "warning";
            validationIssues.append(QJsonObject{
                {QStringLiteral("severity"), QString::fromLatin1(severity)},
                {QStringLiteral("code"), QString::fromStdString(issue.code)},
                {QStringLiteral("message"), QString::fromStdString(issue.message)},
                {QStringLiteral("operation_id"),
                 QString::fromStdString(issue.operationId)},
                {QStringLiteral("move_index"), issue.moveIndex},
            });
        }

        QJsonArray warningAssessmentIssues;
        int explainedChipBreakEntryWarnings = 0;
        int unclassifiedWarnings = 0;
        for (const auto& issue : batch.validation.issues) {
            if (issue.severity !=
                oap::toolpath::ToolpathIssueSeverity::Warning) {
                continue;
            }
            const auto operation = std::find_if(
                machining.operations.begin(), machining.operations.end(),
                [&issue](const auto& candidate) {
                    return candidate.operationId == issue.operationId;
                });
            const bool explained =
                issue.code == "missing_plunge" &&
                operation != machining.operations.end() &&
                hasVerifiedChipBreakEntry(*operation);
            const char* classification = explained
                ? "explained_chip_break_cycle_entry"
                : "unclassified_warning";
            if (explained)
                ++explainedChipBreakEntryWarnings;
            else
                ++unclassifiedWarnings;
            warningAssessmentIssues.append(QJsonObject{
                {QStringLiteral("code"), QString::fromStdString(issue.code)},
                {QStringLiteral("operation_id"),
                 QString::fromStdString(issue.operationId)},
                {QStringLiteral("classification"),
                 QString::fromLatin1(classification)},
                {QStringLiteral("explanation"),
                 explained
                    ? QStringLiteral(
                          "The pinned upstream G73 chip-break generator represents "
                          "the first axial feed from the retract plane as a Cut move. "
                          "The hole-specific validator separately validates drill-cycle "
                          "structure; the original generic missing_plunge warning is "
                          "preserved.")
                    : QStringLiteral(
                          "No narrowly scoped explanation matched this warning; "
                          "qualified engineer review is required.")},
            });
        }

        const bool hasOperations = !machining.operations.empty();
        const bool coverageComplete = batch.coverage.complete();
        report.insert(
            QStringLiteral("status"),
            hasOperations ? QStringLiteral("preview_generated")
                          : QStringLiteral("needs_review"));
        report.insert(QStringLiteral("source_step"), stepPath);
        report.insert(QStringLiteral("source_tool_library"), libraryPath);
        report.insert(QStringLiteral("unit_count"),
                      static_cast<int>(imported.report.unitCount));
        report.insert(QStringLiteral("face_count"),
                      static_cast<int>(imported.report.faceCount));
        report.insert(QStringLiteral("recognized_hole_segments"),
                      static_cast<int>(recognition.hole_recognition.holeGeometries.size()));
        report.insert(QStringLiteral("mapped_hole_inputs"),
                      static_cast<int>(inputs.size()));
        report.insert(QStringLiteral("ready_hole_inputs"),
                      static_cast<int>(readyInputs));
        report.insert(QStringLiteral("unresolved_hole_inputs"),
                      static_cast<int>(inputs.size() - readyInputs));
        report.insert(QStringLiteral("operation_count"),
                      static_cast<int>(machining.operations.size()));
        report.insert(QStringLiteral("move_count"), moveCount);
        report.insert(QStringLiteral("cutting_or_plunge_move_count"), cuttingMoveCount);
        report.insert(QStringLiteral("selected_tool_batches"), selectionBatches);
        report.insert(QStringLiteral("operations"), operations);
        report.insert(QStringLiteral("planning_diagnostics"),
                      diagnosticsJson(batch.diagnostics));
        report.insert(QStringLiteral("machining_diagnostics"),
                      diagnosticsJson(machining.diagnostics));
        QJsonArray coverageBlockingIssues;
        for (const auto& issue : batch.coverage.blockingIssues) {
            coverageBlockingIssues.append(QJsonObject{
                {QStringLiteral("source_hole_index"), issue.sourceHoleIndex},
                {QStringLiteral("code"), static_cast<int>(issue.code)},
                {QStringLiteral("message"), QString::fromStdString(issue.message)},
            });
        }
        QJsonArray coverageWarningIssues;
        for (const auto& issue : batch.coverage.warningIssues) {
            coverageWarningIssues.append(QJsonObject{
                {QStringLiteral("source_hole_index"), issue.sourceHoleIndex},
                {QStringLiteral("code"), static_cast<int>(issue.code)},
                {QStringLiteral("message"), QString::fromStdString(issue.message)},
            });
        }
        report.insert(QStringLiteral("coverage"), QJsonObject{
            {QStringLiteral("blocking_issues"), coverageBlockingIssues},
            {QStringLiteral("warning_issues"), coverageWarningIssues},
            {QStringLiteral("audited"), batch.coverage.audited},
            {QStringLiteral("complete"), coverageComplete},
            {QStringLiteral("input_hole_segments"),
             batch.coverage.inputHoleSegmentCount},
            {QStringLiteral("six_face_hole_segments"),
             batch.coverage.sixFaceHoleSegmentCount},
            {QStringLiteral("covered_hole_segments"),
             batch.coverage.coveredHoleSegmentCount},
            {QStringLiteral("skipped_operations"),
             batch.coverage.skippedOperationCount},
            {QStringLiteral("uncovered_count"),
             static_cast<int>(batch.coverage.uncoveredSourceHoleIndices.size())},
            {QStringLiteral("unresolved_count"),
             static_cast<int>(batch.coverage.unresolvedSourceHoleIndices.size())},
            {QStringLiteral("blocking_issue_count"),
             static_cast<int>(batch.coverage.blockingIssues.size())},
            {QStringLiteral("warning_issue_count"),
             static_cast<int>(batch.coverage.warningIssues.size())},
        });
        report.insert(QStringLiteral("validation"), QJsonObject{
            // "ok" means no blocking errors; "clean" additionally requires
            // zero warnings. Keep the two states explicit for downstream gates.
            {QStringLiteral("ok"), batch.validation.ok()},
            {QStringLiteral("clean"),
             batch.validation.ok() && batch.validation.warningCount == 0},
            {QStringLiteral("requires_review"),
             batch.validation.warningCount > 0 || batch.validation.errorCount > 0},
            {QStringLiteral("warning_count"), batch.validation.warningCount},
            {QStringLiteral("error_count"), batch.validation.errorCount},
            {QStringLiteral("issues"), validationIssues},
            {QStringLiteral("warning_assessment"), QJsonObject{
                {QStringLiteral("raw_warning_count"),
                 batch.validation.warningCount},
                {QStringLiteral("explained_chip_break_entry_count"),
                 explainedChipBreakEntryWarnings},
                {QStringLiteral("unclassified_warning_count"),
                 unclassifiedWarnings},
                {QStringLiteral("all_warnings_explained"),
                 unclassifiedWarnings == 0},
                {QStringLiteral("issues"), warningAssessmentIssues},
            }},
        });
        report.insert(QStringLiteral("production_safety_evidence"), QJsonObject{
            {QStringLiteral("complete"), batch.productionSafety.complete()},
            {QStringLiteral("solid_sweep_mode"),
             batch.productionSafety.solidSweepMode},
            {QStringLiteral("workpiece_body_count"),
             batch.productionSafety.workpieceBodyCount},
            {QStringLiteral("solid_sweep_check_count"),
             batch.productionSafety.solidSweepCheckCount},
            {QStringLiteral("detected_collision_count"),
             batch.productionSafety.detectedCollisionCount},
        });
        report.insert(
            QStringLiteral("safety_notice"),
            QStringLiteral(
                "Neutral preview only. No stock/fixture/machine collision scene "
                "was supplied to this command. It does not certify holder, shank, "
                "spindle, clamp or machine-envelope clearance. It does not output "
                "controller-specific NC. Verify datums, setup face, tool geometry, "
                "cutting data and every move in a target-machine simulation before "
                "any prove-out.")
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
                    "Incomplete write while saving toolpath report");
            }
        }
        return hasOperations ? 0 : 3;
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
