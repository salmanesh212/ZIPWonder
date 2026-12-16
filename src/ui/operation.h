// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Une opération longue (extraire, compresser, tester) vue par l'interface : progression, pause,
// annulation, question de conflit, puis résultat en phrases simples.

#include "zw/services/job_runner.h"
#include "zw/services/operations.h"

#include <QElapsedTimer>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <memory>

namespace zw::ui {

class Operation : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString kind READ kind NOTIFY stateChanged FINAL)    // extract, create, test
    Q_PROPERTY(QString state READ state NOTIFY stateChanged FINAL)  // idle, running, paused, conflict, finished
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString subject READ subject NOTIFY stateChanged FINAL)
    Q_PROPERTY(double fraction READ fraction NOTIFY progressChanged FINAL)
    Q_PROPERTY(int entriesDone READ entriesDone NOTIFY progressChanged FINAL)
    Q_PROPERTY(int entriesTotal READ entriesTotal NOTIFY progressChanged FINAL)
    Q_PROPERTY(QString currentName READ currentName NOTIFY progressChanged FINAL)
    Q_PROPERTY(QString speedText READ speedText NOTIFY progressChanged FINAL)
    Q_PROPERTY(QString etaText READ etaText NOTIFY progressChanged FINAL)
    Q_PROPERTY(QVariantMap conflict READ conflict NOTIFY conflictChanged FINAL)
    Q_PROPERTY(QString outcome READ outcome NOTIFY stateChanged FINAL)  // success, partial, cancelled, failed
    Q_PROPERTY(QString resultTitle READ resultTitle NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString resultSubtitle READ resultSubtitle NOTIFY stateChanged FINAL)
    Q_PROPERTY(QVariantList notes READ notes NOTIFY stateChanged FINAL)
    Q_PROPERTY(QVariantList details READ details NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString resultPath READ resultPath NOTIFY stateChanged FINAL)

public:
    explicit Operation(QObject *parent = nullptr);
    ~Operation() override;

    // policy : "cancel", "safeOnly" ou "keepInside" (SPEC D2). La destination doit exister.
    // createdFolder : la destination a été créée pour cette extraction ; elle est retirée si elle
    // reste vide après une annulation ou un échec.
    Q_INVOKABLE bool startExtract(const QString &archive, const QString &destination, const QString &policy,
                                  int expectedConflicts = 0, bool createdFolder = false);
    Q_INVOKABLE bool startCreate(const QStringList &inputs, const QString &outputPath, const QString &formatKey,
                                 int level);
    Q_INVOKABLE bool startTest(const QString &archive, qint64 totalBytes = -1);
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE void cancel();
    // choice : "keepBoth", "replace", "skip" ou "cancel".
    Q_INVOKABLE void answerConflict(const QString &choice, bool applyToAll);
    Q_INVOKABLE void reset();
    Q_INVOKABLE bool waitUntilFinished(int timeoutMs = 60000);  // pour les tests

    QString kind() const { return m_kind; }
    QString state() const { return m_state; }
    bool busy() const { return m_state == QLatin1String("running") || m_state == QLatin1String("paused")
                               || m_state == QLatin1String("conflict"); }
    QString subject() const { return m_subject; }
    double fraction() const;
    int entriesDone() const { return m_progress.entriesDone; }
    int entriesTotal() const { return m_progress.entriesTotal; }
    QString currentName() const { return m_progress.currentName; }
    QString speedText() const;
    QString etaText() const;
    QVariantMap conflict() const { return m_conflict; }
    QString outcome() const { return m_outcome; }
    QString resultTitle() const { return m_resultTitle; }
    QString resultSubtitle() const { return m_resultSubtitle; }
    QVariantList notes() const { return m_notes; }
    QVariantList details() const { return m_details; }
    QString resultPath() const { return m_resultPath; }

signals:
    void stateChanged();
    void progressChanged();
    void conflictChanged();
    void finished();

private:
    struct Shared;
    bool begin(const QString &kind, const QString &subject);
    void setState(const QString &s);
    void onProgress(const zw::Progress &p);
    void onFinished();
    void showConflict(const zw::services::ConflictQuestion &q);
    void summarizeExtract(const zw::services::ExtractReport &r);
    void summarizeCreate(const zw::services::CreateReport &r);
    void summarizeTest(const zw::services::TestReport &r);

    QString m_kind;
    QString m_state = QStringLiteral("idle");
    QString m_subject;
    QString m_destination;
    bool m_createdFolder = false;
    qint64 m_knownTotal = -1;
    zw::Progress m_progress;
    QElapsedTimer m_clock;
    qint64 m_pausedMs = 0;
    QElapsedTimer m_pauseClock;
    QVariantMap m_conflict;
    int m_conflictNumber = 0;
    int m_expectedConflicts = 0;
    QString m_outcome;
    QString m_resultTitle;
    QString m_resultSubtitle;
    QVariantList m_notes;
    QVariantList m_details;
    QString m_resultPath;
    std::shared_ptr<Shared> m_shared;
    zw::services::JobRunner m_runner;
};

} // namespace zw::ui
