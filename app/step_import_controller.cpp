#include "step_import_controller.h"

#include <exception>

#include <QFileInfo>
#include <QtConcurrent/QtConcurrentRun>

#include "forgepilot/step_recognition.hpp"

namespace {

StepImportOutcome analyzeStepFile(const QString& path)
{
    StepImportOutcome outcome;
    outcome.fileName = QFileInfo(path).fileName();

    try {
        const auto imported = forgepilot::native::import_step(path.toStdString());
        if (!imported.ok()) {
            outcome.status = QStringLiteral("STEP import blocked");
            outcome.errorMessage = QStringLiteral(
                "The STEP reader could not create an analyzable model. "
                "Check the file, units and transferred solids."
            );
            return outcome;
        }

        const auto recognition = forgepilot::native::recognize_features(imported);
        outcome.loaded = true;
        outcome.faceCount = static_cast<int>(imported.report.faceCount);
        outcome.holeCount = static_cast<int>(recognition.hole_recognition.holeCount);
        outcome.outerProfileCount = static_cast<int>(recognition.outer_profiles.size());

        for (const auto& feature : recognition.three_axis_features) {
            if (feature.kind == "blind_slot") {
                ++outcome.slotCount;
            } else if (feature.kind == "blind_pocket") {
                ++outcome.pocketCount;
            }

            const QString kind = QString::fromStdString(feature.kind)
                                     .replace(QLatin1Char('_'), QLatin1Char(' '));
            outcome.findings.append(
                QStringLiteral("%1  ·  axis %2  ·  source face %3")
                    .arg(kind, QString::fromStdString(feature.axis_label),
                         QString::fromStdString(feature.root_face_id))
            );
        }

        for (const auto& hole : recognition.hole_recognition.holeGeometries) {
            outcome.findings.append(
                QStringLiteral("Hole Ø%1 mm  ·  depth %2 mm  ·  %3")
                    .arg(hole.radius * 2.0, 0, 'f', 2)
                    .arg(hole.depth(), 0, 'f', 2)
                    .arg(QString::fromLatin1(forgepilot::native::feature_kind_name(hole.kind)))
            );
        }

        if (!recognition.three_axis_ok) {
            outcome.status = QStringLiteral("STEP loaded · feature scan needs review");
            outcome.errorMessage = QString::fromStdString(recognition.three_axis_error);
        } else {
            outcome.status = QStringLiteral("STEP imported · recognition complete");
        }

        if (outcome.findings.isEmpty()) {
            outcome.findings.append(
                QStringLiteral("No supported holes, slots or pockets were recognized.")
            );
        }
    } catch (const std::exception& error) {
        outcome.status = QStringLiteral("STEP analysis failed");
        outcome.errorMessage = QString::fromUtf8(error.what());
    } catch (...) {
        outcome.status = QStringLiteral("STEP analysis failed");
        outcome.errorMessage = QStringLiteral("An unknown native geometry error occurred.");
    }

    return outcome;
}

}  // namespace

StepImportController::StepImportController(QObject* parent)
    : QObject(parent)
{
    connect(&m_watcher, &QFutureWatcher<StepImportOutcome>::finished,
            this, &StepImportController::finishImport);
}

StepImportController::~StepImportController()
{
    m_watcher.waitForFinished();
}

bool StepImportController::busy() const noexcept { return m_busy; }
bool StepImportController::loaded() const noexcept { return m_loaded; }
QString StepImportController::fileName() const { return m_fileName; }
QString StepImportController::status() const { return m_status; }
QString StepImportController::errorMessage() const { return m_errorMessage; }
int StepImportController::faceCount() const noexcept { return m_faceCount; }
int StepImportController::holeCount() const noexcept { return m_holeCount; }
int StepImportController::slotCount() const noexcept { return m_slotCount; }
int StepImportController::pocketCount() const noexcept { return m_pocketCount; }
int StepImportController::outerProfileCount() const noexcept { return m_outerProfileCount; }
QStringList StepImportController::findings() const { return m_findings; }

void StepImportController::importStep(const QUrl& fileUrl)
{
    if (m_busy) {
        return;
    }

    const QString path = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : QString();
    const QFileInfo fileInfo(path);
    const QString suffix = fileInfo.suffix().toLower();

    if (path.isEmpty() || !fileInfo.isFile()) {
        m_errorMessage = QStringLiteral(
            "This build requires a local file URL. Android document-provider "
            "access is a separate integration step."
        );
        m_status = QStringLiteral("File could not be opened");
        emit stateChanged();
        return;
    }

    if (suffix != QStringLiteral("step") && suffix != QStringLiteral("stp")) {
        m_errorMessage = QStringLiteral("Choose a STEP model with a .step or .stp extension.");
        m_status = QStringLiteral("Unsupported CAD format");
        emit stateChanged();
        return;
    }

    m_busy = true;
    m_loaded = false;
    m_fileName = fileInfo.fileName();
    m_status = QStringLiteral("Importing STEP geometry and scanning features…");
    m_errorMessage.clear();
    m_faceCount = 0;
    m_holeCount = 0;
    m_slotCount = 0;
    m_pocketCount = 0;
    m_outerProfileCount = 0;
    m_findings.clear();
    emit stateChanged();

    m_watcher.setFuture(QtConcurrent::run(analyzeStepFile, path));
}

void StepImportController::finishImport()
{
    const StepImportOutcome outcome = m_watcher.result();
    m_busy = false;
    m_loaded = outcome.loaded;
    m_fileName = outcome.fileName;
    m_status = outcome.status;
    m_errorMessage = outcome.errorMessage;
    m_faceCount = outcome.faceCount;
    m_holeCount = outcome.holeCount;
    m_slotCount = outcome.slotCount;
    m_pocketCount = outcome.pocketCount;
    m_outerProfileCount = outcome.outerProfileCount;
    m_findings = outcome.findings;
    emit stateChanged();
}
