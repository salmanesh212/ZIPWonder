// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/formats/registry.h"
#include "zw/services/operations.h"

namespace zw::services {

using namespace zw::formats;

namespace {

// Puits qui jette ce qu'on lui écrit : on lit tout pour vérifier, sans rien écrire.
class NullSink final : public QIODevice
{
public:
    NullSink() { open(QIODevice::WriteOnly); }

protected:
    qint64 readData(char *, qint64) override { return -1; }
    qint64 writeData(const char *, qint64 size) override { return size; }
};

} // namespace

TestReport testArchive(const QString &archivePath, const zw::CancellationToken &token, zw::ProgressReporter *progress)
{
    TestReport report;
    zw::Status detectStatus;
    const FormatId id = FormatRegistry::detect(archivePath, &detectStatus);
    if (!detectStatus) {
        report.status = detectStatus;
        return report;
    }
    auto reader = FormatRegistry::createReader(id);
    if (!reader || !FormatRegistry::info(id).can(Capability::Test)) {
        report.status = zw::Status::error(zw::ErrorCode::UnsupportedFormat, FormatRegistry::info(id).unsupportedReason);
        return report;
    }
    if (zw::Status s = reader->open(archivePath); !s) {
        report.status = s;
        return report;
    }
    NullSink sink;
    zw::Progress prog;
    prog.bytesTotal = -1;
    for (;;) {
        zw::ArchiveEntry entry;
        bool atEnd = false;
        if (zw::Status s = reader->next(entry, atEnd); !s) {
            report.status = s;
            return report;
        }
        if (atEnd)
            break;
        prog.currentName = entry.name;
        if (entry.type == zw::EntryType::File) {
            const zw::Status s = reader->readData(sink, token, [&](qint64 n) {
                prog.bytesDone += n;
                if (progress)
                    progress->update(prog);
            });
            if (s.code() == zw::ErrorCode::Cancelled || s.code() == zw::ErrorCode::IoError) {
                report.status = s;
                return report;
            }
            if (!s) {
                report.failures << QStringLiteral("%1 : %2").arg(entry.name, s.message());
                report.failedEntries.append({entry.name, s.code()});
            }
        } else if (zw::Status s = reader->skipData(); !s) {
            report.status = s;
            return report;
        }
        ++report.entriesChecked;
        ++prog.entriesDone;
    }
    report.status = report.failures.isEmpty()
                        ? zw::Status::ok()
                        : zw::Status::error(zw::ErrorCode::ChecksumMismatch,
                                            QStringLiteral("%1 fichier(s) abîmé(s).").arg(report.failures.size()));
    return report;
}

} // namespace zw::services
