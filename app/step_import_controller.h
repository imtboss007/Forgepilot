#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

struct StepImportOutcome {
    bool loaded = false;
    QString fileName;
    QString status;
    QString errorMessage;
    int faceCount = 0;
    int holeCount = 0;
    int slotCount = 0;
    int pocketCount = 0;
    int outerProfileCount = 0;
    QStringList findings;
};

class StepImportController final : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY stateChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY stateChanged)
    Q_PROPERTY(QString status READ status NOTIFY stateChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY stateChanged)
    Q_PROPERTY(int faceCount READ faceCount NOTIFY stateChanged)
    Q_PROPERTY(int holeCount READ holeCount NOTIFY stateChanged)
    Q_PROPERTY(int slotCount READ slotCount NOTIFY stateChanged)
    Q_PROPERTY(int pocketCount READ pocketCount NOTIFY stateChanged)
    Q_PROPERTY(int outerProfileCount READ outerProfileCount NOTIFY stateChanged)
    Q_PROPERTY(QStringList findings READ findings NOTIFY stateChanged)

public:
    explicit StepImportController(QObject* parent = nullptr);
    ~StepImportController() override;

    bool busy() const noexcept;
    bool loaded() const noexcept;
    QString fileName() const;
    QString status() const;
    QString errorMessage() const;
    int faceCount() const noexcept;
    int holeCount() const noexcept;
    int slotCount() const noexcept;
    int pocketCount() const noexcept;
    int outerProfileCount() const noexcept;
    QStringList findings() const;

    Q_INVOKABLE void importStep(const QUrl& fileUrl);

signals:
    void stateChanged();

private:
    void finishImport();

    QFutureWatcher<StepImportOutcome> m_watcher;
    bool m_busy = false;
    bool m_loaded = false;
    QString m_fileName;
    QString m_status = QStringLiteral("No CAD model loaded");
    QString m_errorMessage;
    int m_faceCount = 0;
    int m_holeCount = 0;
    int m_slotCount = 0;
    int m_pocketCount = 0;
    int m_outerProfileCount = 0;
    QStringList m_findings;
};
