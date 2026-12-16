// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/formats/registry.h"
#include "zw/services/operations.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRandomGenerator>

namespace zw::services {

using namespace zw::formats;

namespace {

struct Item
{
    QString sourcePath;
    QString archiveName;
    bool isDirectory = false;
    qint64 size = 0;
    QDateTime modified;
};

bool isLinkLike(const QFileInfo &fi)
{
    return fi.isSymLink() || fi.isJunction() || fi.isShortcut();
}

} // namespace

QString suggestArchiveName(const QStringList &inputs, const QString &extension)
{
    if (inputs.isEmpty())
        return {};
    const QFileInfo first(inputs.first());
    const QDir parent = first.absoluteDir();
    QString base;
    if (inputs.size() == 1)
        base = first.isDir() ? first.fileName() : first.completeBaseName();
    else
        base = parent.dirName();
    if (base.isEmpty())
        base = QStringLiteral("archive");
    QString candidate = parent.filePath(base + QLatin1Char('.') + extension);
    for (int n = 2; QFileInfo::exists(candidate) && n < 10000; ++n)
        candidate = parent.filePath(QStringLiteral("%1 (%2).%3").arg(base).arg(n).arg(extension));
    return candidate;
}

CreateReport createArchive(const CreateOptions &options, const zw::CancellationToken &token,
                           zw::ProgressReporter *progress)
{
    CreateReport report;
    auto writer = FormatRegistry::createWriter(options.format);
    if (!writer) {
        report.status = zw::Status::error(zw::ErrorCode::UnsupportedFormat,
                                          QStringLiteral("Ce format ne permet pas de créer d'archive."));
        return report;
    }
    if (options.inputs.isEmpty()) {
        report.status = zw::Status::error(zw::ErrorCode::InvalidArgument, QStringLiteral("Rien à compresser."));
        return report;
    }
    if (QFileInfo::exists(options.outputPath)) {
        report.status = zw::Status::error(zw::ErrorCode::AlreadyExists, QStringLiteral("L'archive existe déjà."));
        return report;
    }
    const QString outputAbs = QFileInfo(options.outputPath).absoluteFilePath();

    // Inventaire, sans suivre les liens.
    QList<Item> items;
    qint64 totalBytes = 0;
    for (const QString &input : options.inputs) {
        const QFileInfo root(input);
        if (!root.exists()) {
            report.status = zw::Status::error(zw::ErrorCode::NotFound,
                                              QStringLiteral("« %1 » est introuvable.").arg(input));
            return report;
        }
        if (isLinkLike(root)) {
            report.skipped << QStringLiteral("%1 : lien non suivi").arg(root.fileName());
            continue;
        }
        if (!root.isDir()) {
            items.append({root.absoluteFilePath(), root.fileName(), false, root.size(), root.lastModified()});
            totalBytes += root.size();
            continue;
        }
        items.append({root.absoluteFilePath(), root.fileName(), true, 0, root.lastModified()});
        QDirIterator it(root.absoluteFilePath(), QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                        QDirIterator::Subdirectories);
        const QDir base(root.absoluteFilePath());
        while (it.hasNext()) {
            const QFileInfo fi = it.nextFileInfo();
            const QString rel = root.fileName() + QLatin1Char('/') + base.relativeFilePath(fi.absoluteFilePath());
            if (fi.absoluteFilePath().compare(outputAbs, Qt::CaseInsensitive) == 0)
                continue;
            if (isLinkLike(fi)) {
                report.skipped << QStringLiteral("%1 : lien non suivi").arg(rel);
                continue;
            }
            items.append({fi.absoluteFilePath(), rel, fi.isDir(), fi.isDir() ? 0 : fi.size(), fi.lastModified()});
            if (!fi.isDir())
                totalBytes += fi.size();
        }
    }

    // Écriture dans un fichier temporaire, renommé à la fin (D14).
    const QString temp = QStringLiteral("%1.%2.zwpart")
                             .arg(outputAbs)
                             .arg(QRandomGenerator::system()->generate(), 8, 16, QLatin1Char('0'));
    writer->setLevel(options.level);
    const auto fail = [&](const zw::Status &s) {
        writer->abort();
        QFile::remove(temp);
        report.status = s;
        return report;
    };
    if (zw::Status s = writer->open(temp); !s)
        return fail(s);

    zw::Progress prog;
    prog.bytesTotal = totalBytes;
    prog.entriesTotal = static_cast<int>(items.size());
    if (progress)
        progress->update(prog, true);

    for (const Item &item : items) {
        if (!token.checkpoint())
            return fail(zw::Status::error(zw::ErrorCode::Cancelled, QStringLiteral("Opération annulée.")));
        prog.currentName = item.archiveName;
        zw::ArchiveEntry entry;
        entry.name = item.archiveName;
        entry.modified = item.modified;
        if (item.isDirectory) {
            entry.type = zw::EntryType::Directory;
            entry.size = 0;
            if (zw::Status s = writer->addEntry(entry, nullptr, token); !s)
                return fail(s);
            ++report.directories;
        } else {
            QFile file(item.sourcePath);
            if (!file.open(QIODevice::ReadOnly))
                return fail(zw::Status::error(zw::ErrorCode::IoError,
                                              QStringLiteral("Impossible de lire « %1 ».").arg(item.archiveName)));
            entry.type = zw::EntryType::File;
            entry.size = item.size;
            const zw::Status s = writer->addEntry(entry, &file, token, [&](qint64 n) {
                prog.bytesDone += n;
                report.bytesRead += n;
                if (progress)
                    progress->update(prog);
            });
            if (!s)
                return fail(s);
            ++report.files;
        }
        ++prog.entriesDone;
    }
    if (zw::Status s = writer->finish(); !s)
        return fail(s);
    if (!QFile::rename(temp, outputAbs)) {  // ne remplace jamais un fichier existant
        QFile::remove(temp);
        report.status = zw::Status::error(zw::ErrorCode::AlreadyExists,
                                          QStringLiteral("Impossible d'enregistrer l'archive sous ce nom."));
        return report;
    }
    if (progress)
        progress->update(prog, true);
    report.status = zw::Status::ok();
    return report;
}

} // namespace zw::services
