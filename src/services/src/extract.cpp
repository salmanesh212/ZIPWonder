// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/core/logging.h"
#include "zw/formats/registry.h"
#include "zw/services/operations.h"

#include <optional>

namespace zw::services {

using namespace zw::formats;
using zw::security::Verdict;

int ExtractReport::count(Outcome o) const
{
    int n = 0;
    for (const ItemResult &i : items)
        n += i.outcome == o ? 1 : 0;
    return n;
}

ExtractReport extractArchive(const ExtractOptions &options, const zw::CancellationToken &token,
                             zw::ProgressReporter *progress)
{
    ExtractReport report;

    // Phase 1 : le plan complet, avant toute écriture (D1).
    InspectResult inspected = inspectArchive(options.archivePath, token);
    if (!inspected.status) {
        report.status = inspected.status;
        return report;
    }
    const zw::security::ExtractionPlan &plan = inspected.plan;
    report.unsafeCount = plan.count(Verdict::Unsafe);
    if (report.unsafeCount > 0 && options.unsafePolicy == UnsafePolicy::Cancel) {
        for (const auto &p : plan.entries)
            if (p.verdict == Verdict::Unsafe)
                report.items.append({p.entry.name, {}, Outcome::Skipped, p.findings, {}});
        report.status = zw::Status::error(
            zw::ErrorCode::UnsafeArchive,
            QStringLiteral("%n fichier(s) de cette archive essaient d'écrire hors du dossier choisi. "
                           "Rien n'a été extrait.").replace(QStringLiteral("%n"), QString::number(report.unsafeCount)));
        qCWarning(zw::log::lcSecurity) << "Extraction refusée :" << report.unsafeCount << "entrée(s) dangereuse(s)";
        return report;
    }

    // Phase 2 : écriture sûre.
    zw::security::SafeWriter writer(options.destination);
    if (zw::Status s = writer.open(); !s) {
        report.status = s;
        return report;
    }
    if (options.propagateZoneIdentifier)
        writer.setZoneIdentifier(zw::security::readZoneIdentifier(options.archivePath));

    auto reader = FormatRegistry::createReader(inspected.format);
    if (zw::Status s = reader->open(options.archivePath); !s) {
        report.status = s;
        return report;
    }

    zw::Progress prog;
    prog.bytesTotal = plan.totalBytes;
    prog.entriesTotal = static_cast<int>(plan.entries.size());
    if (progress)
        progress->update(prog, true);

    std::optional<ConflictChoice> choiceForAll;
    QList<const zw::security::PlannedEntry *> directories;

    for (const zw::security::PlannedEntry &p : plan.entries) {
        if (!token.checkpoint()) {
            report.status = zw::Status::error(zw::ErrorCode::Cancelled, QStringLiteral("Opération annulée."));
            return report;
        }
        zw::ArchiveEntry entry;
        bool atEnd = false;
        if (zw::Status s = reader->next(entry, atEnd); !s) {
            report.status = s;
            return report;
        }
        if (atEnd || entry.name != p.entry.name) {
            report.status = zw::Status::error(zw::ErrorCode::CorruptArchive,
                                              QStringLiteral("L'archive a changé pendant l'extraction."));
            return report;
        }
        prog.currentName = p.entry.name;

        const bool unsafeSkipped = p.verdict == Verdict::Unsafe && options.unsafePolicy == UnsafePolicy::SafeOnly;
        if (p.verdict == Verdict::Skipped || unsafeSkipped) {
            if (p.entry.type != zw::EntryType::Directory)
                report.items.append({p.entry.name, {}, Outcome::Skipped, p.findings, {}});
            if (zw::Status s = reader->skipData(); !s) {
                report.status = s;
                return report;
            }
            ++prog.entriesDone;
            continue;
        }

        if (p.entry.type == zw::EntryType::Directory) {
            if (zw::Status s = writer.ensureDirectory(p.components); !s)
                report.items.append({p.entry.name, {}, Outcome::Failed, p.findings, s.message()});
            else if (!p.components.isEmpty())
                directories.append(&p);
            if (zw::Status s = reader->skipData(); !s) {
                report.status = s;
                return report;
            }
            ++prog.entriesDone;
            continue;
        }

        // Fichier : conflit éventuel (D5 à D7).
        zw::security::CommitMode mode = zw::security::CommitMode::NoReplace;
        const zw::security::ExistingInfo existing = writer.probe(p.components);
        if (existing.exists) {
            ConflictChoice choice = ConflictChoice::KeepBoth;
            if (choiceForAll) {
                choice = *choiceForAll;
            } else if (options.onConflict) {
                bool applyToAll = false;
                choice = options.onConflict({p.relativePath(), existing, p.entry.size, p.entry.modified}, &applyToAll);
                if (applyToAll)
                    choiceForAll = choice;
            }
            if (choice == ConflictChoice::Cancel) {
                report.status = zw::Status::error(zw::ErrorCode::Cancelled, QStringLiteral("Opération annulée."));
                return report;
            }
            if (choice == ConflictChoice::Skip || (choice == ConflictChoice::Replace && existing.isDirectory)) {
                report.items.append({p.entry.name, {}, Outcome::Skipped, p.findings,
                                     existing.isDirectory ? QStringLiteral("Un dossier porte déjà ce nom.")
                                                          : QStringLiteral("Existe déjà : ignoré.")});
                if (zw::Status s = reader->skipData(); !s) {
                    report.status = s;
                    return report;
                }
                ++prog.entriesDone;
                continue;
            }
            mode = choice == ConflictChoice::Replace ? zw::security::CommitMode::Replace
                                                     : zw::security::CommitMode::KeepBoth;
        }

        QIODevice *device = nullptr;
        if (zw::Status s = writer.beginFile(p.components, &device); !s) {
            report.items.append({p.entry.name, {}, Outcome::Failed, p.findings, s.message()});
            if (zw::Status k = reader->skipData(); !k) {
                report.status = k;
                return report;
            }
            ++prog.entriesDone;
            continue;
        }
        const zw::Status data = reader->readData(*device, token, [&](qint64 n) {
            prog.bytesDone += n;
            report.bytesWritten += n;
            if (progress)
                progress->update(prog);
        });
        if (!data) {
            writer.abortFile();  // D14 : aucun fichier partiel ne reste
            if (data.code() == zw::ErrorCode::Cancelled || data.code() == zw::ErrorCode::IoError) {
                report.status = data;
                return report;
            }
            report.items.append({p.entry.name, {}, Outcome::Failed, p.findings, data.message()});
            ++prog.entriesDone;
            continue;
        }
        QStringList finalComponents;
        zw::Status committed = writer.commitFile(mode, p.entry.modified, &finalComponents);
        if (!committed && committed.code() == zw::ErrorCode::AlreadyExists && mode == zw::security::CommitMode::NoReplace)
            committed = writer.commitFile(zw::security::CommitMode::KeepBoth, p.entry.modified, &finalComponents);
        if (!committed) {
            report.items.append({p.entry.name, {}, Outcome::Failed, p.findings, committed.message()});
        } else {
            Outcome outcome = Outcome::Written;
            if (mode == zw::security::CommitMode::Replace)
                outcome = Outcome::Replaced;
            else if (finalComponents != p.components)
                outcome = Outcome::KeptBoth;
            else if (p.verdict == Verdict::Renamed || p.verdict == Verdict::Unsafe)
                outcome = Outcome::Renamed;
            report.items.append({p.entry.name, finalComponents.join(QLatin1Char('/')), outcome, p.findings, {}});
        }
        ++prog.entriesDone;
        if (progress)
            progress->update(prog);
    }

    // Les dates des dossiers à la fin : écrire un fichier modifie la date de son dossier.
    for (auto it = directories.crbegin(); it != directories.crend(); ++it)
        (void)writer.setDirectoryTime((*it)->components, (*it)->entry.modified);

    if (progress)
        progress->update(prog, true);
    const int failed = report.count(Outcome::Failed);
    report.status = failed == 0 ? zw::Status::ok()
                                : zw::Status::error(zw::ErrorCode::CorruptArchive,
                                                    QStringLiteral("Extraction terminée, mais %1 fichier(s) n'ont pas "
                                                                   "pu être extraits.").arg(failed));
    return report;
}

} // namespace zw::services
