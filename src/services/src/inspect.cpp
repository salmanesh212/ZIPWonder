// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/formats/registry.h"
#include "zw/services/operations.h"

namespace zw::services {

using namespace zw::formats;

InspectResult inspectArchive(const QString &archivePath, const zw::CancellationToken &token)
{
    InspectResult r;
    zw::Status detectStatus;
    r.format = FormatRegistry::detect(archivePath, &detectStatus);
    if (!detectStatus) {
        r.status = detectStatus;
        return r;
    }
    const FormatInfo &info = FormatRegistry::info(r.format);
    auto reader = FormatRegistry::createReader(r.format);
    if (!reader) {
        r.status = zw::Status::error(zw::ErrorCode::UnsupportedFormat, info.unsupportedReason);
        return r;
    }
    if (zw::Status s = reader->open(archivePath); !s) {
        r.status = s;
        return r;
    }
    const auto rules = zw::security::PathRules::forHost(info.backslashIsSeparator);
    for (int index = 0;; ++index) {
        if (!token.checkpoint()) {
            r.status = zw::Status::error(zw::ErrorCode::Cancelled, QStringLiteral("Opération annulée."));
            return r;
        }
        zw::ArchiveEntry entry;
        bool atEnd = false;
        if (zw::Status s = reader->next(entry, atEnd); !s) {
            r.status = s;
            return r;
        }
        if (atEnd)
            break;
        r.plan.entries.append(zw::security::planEntry(index, entry, rules));
        if (entry.type == zw::EntryType::File && entry.size > 0)
            r.plan.totalBytes += entry.size;
        if (zw::Status s = reader->skipData(); !s) {
            r.status = s;
            return r;
        }
    }
    r.status = zw::Status::ok();
    return r;
}

} // namespace zw::services
