// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "operation.h"

#include "ui_support.h"
#include "zw/core/logging.h"
#include "zw/formats/registry.h"
#include "zw/security/safe_writer.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QThread>

#include <condition_variable>
#include <mutex>
#include <variant>

namespace zw::ui {

using namespace zw::services;
using zw::security::Finding;

struct Operation::Shared
{
    std::mutex mutex;
    std::condition_variable cv;
    bool waiting = false;
    bool answered = false;
    bool cancelled = false;
    ConflictChoice choice = ConflictChoice::KeepBoth;
    bool applyToAll = false;
    std::variant<std::monostate, ExtractReport, CreateReport, TestReport> report;
};

Operation::Operation(QObject *parent)
    : QObject(parent)
{
    connect(&m_runner, &JobRunner::progressChanged, this, &Operation::onProgress);
    connect(&m_runner, &JobRunner::finished, this, &Operation::onFinished);
}

Operation::~Operation()
{
    cancel();
    m_runner.wait();
}

void Operation::setState(const QString &s)
{
    m_state = s;
    emit stateChanged();
}

bool Operation::begin(const QString &kind, const QString &subject)
{
    if (busy() || m_runner.isRunning())
        return false;
    m_kind = kind;
    m_subject = subject;
    m_progress = {};
    m_pausedMs = 0;
    m_conflict.clear();
    m_conflictNumber = 0;
    m_outcome.clear();
    m_resultTitle.clear();
    m_resultSubtitle.clear();
    m_notes.clear();
    m_details.clear();
    m_resultPath.clear();
    m_shared = std::make_shared<Shared>();
    m_clock.start();
    setState(QStringLiteral("running"));
    emit progressChanged();
    emit conflictChanged();
    return true;
}

bool Operation::startExtract(const QString &archive, const QString &destination, const QString &policy,
                             int expectedConflicts, bool createdFolder)
{
    if (!begin(QStringLiteral("extract"), QFileInfo(archive).fileName()))
        return false;
    m_destination = destination;
    m_createdFolder = createdFolder;
    m_expectedConflicts = expectedConflicts;
    m_knownTotal = -1;
    ExtractOptions o;
    o.archivePath = archive;
    o.destination = destination;
    o.unsafePolicy = policy == QLatin1String("safeOnly")     ? UnsafePolicy::SafeOnly
                     : policy == QLatin1String("keepInside") ? UnsafePolicy::KeepInside
                                                             : UnsafePolicy::Cancel;
    auto shared = m_shared;
    QPointer<Operation> self(this);
    o.onConflict = [shared, self](const ConflictQuestion &q, bool *all) {
        std::unique_lock lock(shared->mutex);
        shared->answered = false;
        shared->waiting = true;
        QMetaObject::invokeMethod(
            qApp, [self, q] { if (self) self->showConflict(q); }, Qt::QueuedConnection);
        while (!shared->answered && !shared->cancelled)
            shared->cv.wait_for(lock, std::chrono::milliseconds(100));
        shared->waiting = false;
        if (shared->cancelled)
            return ConflictChoice::Cancel;
        *all = shared->applyToAll;
        return shared->choice;
    };
    qCInfo(zw::log::lcUi) << "Extraction lancée, politique" << policy;
    return m_runner.start([shared, o](const zw::CancellationToken &token, zw::ProgressReporter &progress) {
        shared->report = extractArchive(o, token, &progress);
    });
}

bool Operation::startCreate(const QStringList &inputs, const QString &outputPath, const QString &formatKey, int level)
{
    const zw::formats::FormatInfo *info = zw::formats::FormatRegistry::findByKey(formatKey);
    if (!info || !info->can(zw::formats::Capability::Create))
        return false;
    if (!begin(QStringLiteral("create"), QFileInfo(outputPath).fileName()))
        return false;
    m_destination = outputPath;
    CreateOptions o;
    o.inputs = inputs;
    o.outputPath = outputPath;
    o.format = info->id;
    o.level = level;
    auto shared = m_shared;
    qCInfo(zw::log::lcUi) << "Compression lancée, format" << formatKey << "niveau" << level;
    return m_runner.start([shared, o](const zw::CancellationToken &token, zw::ProgressReporter &progress) {
        CreateReport r = createArchive(o, token, &progress);
        if (r.status) {
            // Relecture complète de l'archive créée : on ne présente jamais comme valide une
            // archive qui ne se relit pas (test d'acceptation 6).
            const TestReport t = testArchive(o.outputPath, token);
            if (!t.status) {
                QFile::remove(o.outputPath);
                r.status = t.status.code() == zw::ErrorCode::Cancelled
                               ? t.status
                               : zw::Status::error(zw::ErrorCode::CorruptArchive,
                                                   QStringLiteral("La relecture de l'archive a échoué."));
            }
        }
        shared->report = r;
    });
}

bool Operation::startTest(const QString &archive, qint64 totalBytes)
{
    if (!begin(QStringLiteral("test"), QFileInfo(archive).fileName()))
        return false;
    m_knownTotal = totalBytes;
    auto shared = m_shared;
    return m_runner.start([shared, archive](const zw::CancellationToken &token, zw::ProgressReporter &progress) {
        shared->report = testArchive(archive, token, &progress);
    });
}

void Operation::pause()
{
    if (m_state != QLatin1String("running"))
        return;
    m_runner.setPaused(true);
    m_pauseClock.start();
    setState(QStringLiteral("paused"));
}

void Operation::resume()
{
    if (m_state != QLatin1String("paused"))
        return;
    m_pausedMs += m_pauseClock.elapsed();
    m_runner.setPaused(false);
    setState(QStringLiteral("running"));
}

void Operation::cancel()
{
    if (m_shared) {
        std::lock_guard lock(m_shared->mutex);
        m_shared->cancelled = true;
        m_shared->cv.notify_all();
    }
    m_runner.cancel();
}

void Operation::answerConflict(const QString &choice, bool applyToAll)
{
    if (!m_shared || m_state != QLatin1String("conflict"))
        return;
    {
        std::lock_guard lock(m_shared->mutex);
        m_shared->choice = choice == QLatin1String("replace") ? ConflictChoice::Replace
                           : choice == QLatin1String("skip")  ? ConflictChoice::Skip
                           : choice == QLatin1String("cancel") ? ConflictChoice::Cancel
                                                               : ConflictChoice::KeepBoth;
        m_shared->applyToAll = applyToAll;
        m_shared->answered = true;
        m_shared->cv.notify_all();
    }
    m_pausedMs += m_pauseClock.elapsed();
    m_conflict.clear();
    emit conflictChanged();
    setState(QStringLiteral("running"));
}

void Operation::reset()
{
    if (busy())
        return;
    m_kind.clear();
    m_outcome.clear();
    setState(QStringLiteral("idle"));
}

bool Operation::waitUntilFinished(int timeoutMs)
{
    QElapsedTimer t;
    t.start();
    while (m_state != QLatin1String("finished") && t.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(2);
    }
    return m_state == QLatin1String("finished");
}

void Operation::showConflict(const ConflictQuestion &q)
{
    ++m_conflictNumber;
    const QString name = QFileInfo(q.relativePath).fileName();
    // Le nom que prendrait le fichier de l'archive avec « Garder les deux » (D7).
    const QDir dir(QFileInfo(QDir(m_destination).filePath(q.relativePath)).absolutePath());
    QString keepBoth = name;
    for (int n = 2; n < 10000; ++n) {
        keepBoth = zw::security::keepBothName(name, n);
        if (!dir.exists(keepBoth))
            break;
    }
    const bool newer = q.existing.modified.isValid() && q.incomingModified.isValid()
                       && q.existing.modified > q.incomingModified;
    m_conflict = {{QStringLiteral("name"), name},
                  {QStringLiteral("path"), q.relativePath},
                  {QStringLiteral("number"), m_conflictNumber},
                  {QStringLiteral("expected"), qMax(m_expectedConflicts, m_conflictNumber)},
                  {QStringLiteral("existingSize"), q.existing.size},
                  {QStringLiteral("existingModified"), q.existing.modified},
                  {QStringLiteral("existingIsDir"), q.existing.isDirectory},
                  {QStringLiteral("incomingSize"), q.incomingSize},
                  {QStringLiteral("incomingModified"), q.incomingModified},
                  {QStringLiteral("existingNewer"), newer},
                  {QStringLiteral("incomingNewer"), !newer && q.existing.modified != q.incomingModified},
                  {QStringLiteral("existingBigger"), q.existing.size > q.incomingSize},
                  {QStringLiteral("incomingBigger"), q.incomingSize > q.existing.size},
                  {QStringLiteral("keepBothName"), keepBoth}};
    m_pauseClock.start();
    emit conflictChanged();
    setState(QStringLiteral("conflict"));
}

double Operation::fraction() const
{
    const qint64 total = m_progress.bytesTotal > 0 ? m_progress.bytesTotal : m_knownTotal;
    if (total > 0)
        return qBound(0.0, double(m_progress.bytesDone) / double(total), 1.0);
    if (m_progress.entriesTotal > 0)
        return qBound(0.0, double(m_progress.entriesDone) / double(m_progress.entriesTotal), 1.0);
    return -1.0;
}

void Operation::onProgress(const zw::Progress &p)
{
    m_progress = p;
    emit progressChanged();
}

static qint64 activeMs(const QElapsedTimer &clock, qint64 pausedMs)
{
    return clock.isValid() ? clock.elapsed() - pausedMs : 0;
}

QString Operation::speedText() const
{
    const qint64 ms = activeMs(m_clock, m_pausedMs);
    // Vitesse affichée seulement si elle est fiable : au moins 1,5 s de travail mesuré.
    if (m_state != QLatin1String("running") || ms < 1500 || m_progress.bytesDone <= 0)
        return {};
    return Fmt::speed(double(m_progress.bytesDone) * 1000.0 / double(ms));
}

QString Operation::etaText() const
{
    const qint64 ms = activeMs(m_clock, m_pausedMs);
    const double f = fraction();
    const qint64 total = m_progress.bytesTotal > 0 ? m_progress.bytesTotal : m_knownTotal;
    if (m_state != QLatin1String("running") || ms < 3000 || total <= 0 || f < 0.03 || f > 0.995)
        return {};
    const double rate = double(m_progress.bytesDone) / double(ms);
    return rate > 0 ? Fmt::duration(double(total - m_progress.bytesDone) / rate / 1000.0) : QString();
}

static QVariantMap note(const QString &tone, const QString &title, const QString &detail = {})
{
    return {{QStringLiteral("tone"), tone}, {QStringLiteral("title"), title}, {QStringLiteral("detail"), detail}};
}

static QString someNames(const QStringList &names)
{
    QStringList shown = names.mid(0, 3);
    for (QString &s : shown)
        s = Fmt::isolate(s);
    return shown.join(QStringLiteral(", ")) + (names.size() > 3 ? QStringLiteral(" …") : QString());
}

void Operation::onFinished()
{
    if (!m_shared)
        return;
    if (m_state == QLatin1String("paused"))
        m_runner.setPaused(false);
    std::visit(
        [this](const auto &r) {
            using T = std::decay_t<decltype(r)>;
            if constexpr (std::is_same_v<T, ExtractReport>)
                summarizeExtract(r);
            else if constexpr (std::is_same_v<T, CreateReport>)
                summarizeCreate(r);
            else if constexpr (std::is_same_v<T, TestReport>)
                summarizeTest(r);
        },
        m_shared->report);
    m_conflict.clear();
    emit conflictChanged();
    setState(QStringLiteral("finished"));
    emit finished();
}

void Operation::summarizeExtract(const ExtractReport &r)
{
    QStringList risky, links, renamed, kept, replaced, failed, skippedByUser;
    QString firstFailure;
    for (const ItemResult &i : r.items) {
        const QString name = QFileInfo(QString(i.storedName).replace(QLatin1Char('\\'), QLatin1Char('/'))).fileName();
        const bool dangerous = i.findings.contains(Finding::ParentTraversal) || i.findings.contains(Finding::AbsolutePath)
                               || i.findings.contains(Finding::DriveLetter) || i.findings.contains(Finding::NetworkPath);
        QString outcomeText;
        switch (i.outcome) {
        case Outcome::Written:
            outcomeText = tr("Extrait");
            break;
        case Outcome::Renamed:
            renamed << QStringLiteral("%1 → %2").arg(Fmt::isolate(name), Fmt::isolate(i.writtenPath));
            outcomeText = tr("Extrait sous un autre nom");
            break;
        case Outcome::KeptBoth:
            kept << QStringLiteral("%1 → %2").arg(Fmt::isolate(name), Fmt::isolate(QFileInfo(i.writtenPath).fileName()));
            outcomeText = tr("Gardé en double");
            break;
        case Outcome::Replaced:
            replaced << name;
            outcomeText = tr("Remplacé");
            break;
        case Outcome::Skipped:
            if (dangerous)
                risky << name;
            else if (i.findings.isEmpty())
                skippedByUser << name;
            else
                links << name;
            outcomeText = tr("Ignoré");
            break;
        case Outcome::Failed:
            failed << name;
            outcomeText = tr("Non extrait");
            break;
        }
        m_details << QVariantMap{{QStringLiteral("name"), i.storedName},
                                 {QStringLiteral("outcome"), outcomeText},
                                 {QStringLiteral("target"), i.writtenPath}};
    }
    const int written = r.count(Outcome::Written) + r.count(Outcome::Renamed) + r.count(Outcome::KeptBoth)
                        + r.count(Outcome::Replaced);
    const QString where = Fmt::isolate(Desktop::displayPath(m_destination));
    m_resultPath = m_destination;

    const zw::ErrorCode code = r.status.code();
    if (r.status.isOk()) {
        m_outcome = QStringLiteral("success");
        m_resultTitle = tr("Extraction terminée");
        m_resultSubtitle = tr("%n fichier(s) dans %1", nullptr, written).arg(where);
    } else if (code == zw::ErrorCode::Cancelled) {
        m_outcome = QStringLiteral("cancelled");
        m_resultTitle = tr("Extraction annulée");
        m_resultSubtitle = written > 0 ? tr("%n fichier(s) terminé(s) sont gardés. Aucun fichier partiel n'est resté.",
                                            nullptr, written)
                                       : tr("Aucun fichier n'a été extrait.");
    } else if (!failed.isEmpty() && written > 0) {
        m_outcome = QStringLiteral("partial");
        m_resultTitle = tr("Extraction terminée, avec des erreurs");
        m_resultSubtitle = tr("%n fichier(s) dans %1", nullptr, written).arg(where);
    } else {
        m_outcome = QStringLiteral("failed");
        const Texts::Message m = Texts::forError(r.status);
        m_resultTitle = tr("L'extraction n'a pas pu se faire");
        m_resultSubtitle = m.title + QLatin1Char(' ') + m.action;
    }

    if (!failed.isEmpty())
        m_notes << note(QStringLiteral("danger"), tr("%n fichier(s) n'ont pas pu être extraits", nullptr, int(failed.size())),
                        someNames(failed));
    if (!risky.isEmpty())
        m_notes << note(QStringLiteral("warn"), tr("%n fichier(s) à risque ignoré(s)", nullptr, int(risky.size())),
                        someNames(risky));
    if (!links.isEmpty())
        m_notes << note(QStringLiteral("neutral"), tr("%n lien(s) ou fichier(s) spécial(aux) non créé(s)", nullptr,
                                                      int(links.size())),
                        someNames(links));
    if (!renamed.isEmpty())
        m_notes << note(QStringLiteral("neutral"), tr("%n fichier(s) enregistré(s) sous un autre nom", nullptr,
                                                      int(renamed.size())),
                        renamed.mid(0, 2).join(QStringLiteral(", ")) + (renamed.size() > 2 ? QStringLiteral(" …") : QString()));
    if (!kept.isEmpty())
        m_notes << note(QStringLiteral("neutral"), tr("%n fichier(s) gardé(s) en double", nullptr, int(kept.size())),
                        kept.mid(0, 2).join(QStringLiteral(", ")) + (kept.size() > 2 ? QStringLiteral(" …") : QString()));
    if (!replaced.isEmpty())
        m_notes << note(QStringLiteral("neutral"), tr("%n fichier(s) remplacé(s)", nullptr, int(replaced.size())),
                        someNames(replaced));
    if (!skippedByUser.isEmpty())
        m_notes << note(QStringLiteral("neutral"), tr("%n fichier(s) déjà présent(s) ignoré(s)", nullptr,
                                                      int(skippedByUser.size())),
                        someNames(skippedByUser));
    if (m_outcome != QLatin1String("failed"))
        m_notes << note(QStringLiteral("ok"), tr("Dates d'origine conservées · aucun fichier écrit hors du dossier"));

    // Dossier créé pour l'occasion et resté vide : on le retire.
    if (m_createdFolder && (m_outcome == QLatin1String("cancelled") || m_outcome == QLatin1String("failed"))) {
        QDir d(m_destination);
        if (d.exists() && d.isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System))
            d.removeRecursively();
    }
    qCInfo(zw::log::lcUi) << "Extraction terminée :" << m_outcome << written << "fichier(s)";
}

void Operation::summarizeCreate(const CreateReport &r)
{
    m_resultPath = m_destination;
    if (r.status.isOk()) {
        m_outcome = QStringLiteral("success");
        m_resultTitle = tr("Archive créée");
        //: Nom de l'archive, taille d'origine → taille de l'archive.
        m_resultSubtitle = tr("%1 · %2 → %3")
                               .arg(Fmt::isolate(QFileInfo(m_destination).fileName()), Fmt::size(r.bytesRead),
                                    Fmt::size(QFileInfo(m_destination).size()));
        m_notes << note(QStringLiteral("neutral"), tr("%n fichier(s) et %1 dossier(s)", nullptr, r.files)
                                                       .arg(Fmt::number(r.directories)));
        if (!r.skipped.isEmpty())
            m_notes << note(QStringLiteral("warn"), tr("%n lien(s) non suivi(s)", nullptr, int(r.skipped.size())),
                            tr("Les raccourcis et liens ne sont pas copiés dans l'archive."));
        m_notes << note(QStringLiteral("ok"), tr("Archive relue et vérifiée après écriture"));
    } else if (r.status.code() == zw::ErrorCode::Cancelled) {
        m_outcome = QStringLiteral("cancelled");
        m_resultTitle = tr("Compression annulée");
        m_resultSubtitle = tr("Aucune archive incomplète n'a été laissée.");
    } else {
        m_outcome = QStringLiteral("failed");
        const Texts::Message m = Texts::forError(r.status);
        m_resultTitle = tr("L'archive n'a pas pu être créée");
        m_resultSubtitle = m.title + QLatin1Char(' ') + m.action;
    }
    qCInfo(zw::log::lcUi) << "Compression terminée :" << m_outcome;
}

void Operation::summarizeTest(const TestReport &r)
{
    m_resultPath.clear();
    if (r.status.isOk()) {
        m_outcome = QStringLiteral("success");
        m_resultTitle = tr("L'archive est intacte");
        m_resultSubtitle = tr("%n élément(s) relu(s), sans erreur.", nullptr, r.entriesChecked);
    } else if (r.status.code() == zw::ErrorCode::Cancelled) {
        m_outcome = QStringLiteral("cancelled");
        m_resultTitle = tr("Vérification annulée");
    } else if (!r.failedEntries.isEmpty()) {
        m_outcome = QStringLiteral("failed");
        m_resultTitle = tr("Des fichiers sont abîmés");
        m_resultSubtitle = tr("%n fichier(s) ne se relisent pas correctement.", nullptr, int(r.failedEntries.size()));
        QStringList encrypted, damaged;
        for (const auto &[name, code] : r.failedEntries)
            (code == zw::ErrorCode::Encrypted ? encrypted : damaged) << QFileInfo(name).fileName();
        if (!damaged.isEmpty())
            m_notes << note(QStringLiteral("danger"), tr("%n fichier(s) abîmé(s)", nullptr, int(damaged.size())),
                            someNames(damaged));
        if (!encrypted.isEmpty())
            m_notes << note(QStringLiteral("neutral"),
                            tr("%n fichier(s) chiffré(s), non vérifiable(s) pour l'instant", nullptr,
                               int(encrypted.size())),
                            someNames(encrypted));
    } else {
        m_outcome = QStringLiteral("failed");
        const Texts::Message m = Texts::forError(r.status);
        m_resultTitle = m.title;
        m_resultSubtitle = m.action;
    }
}

} // namespace zw::ui
