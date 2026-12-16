// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Écrivain sûr, version Linux et macOS.
// PROVISOIRE : compilé en CI mais pas encore testé sur une vraie machine. Il sera durci au jalon M9
// (ouverture de chaque niveau avec openat et O_NOFOLLOW, pour fermer toute course entre vérification
// et écriture).
#include <QtGlobal>

#ifndef Q_OS_WIN

#include "zw/security/safe_writer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRandomGenerator>

#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace zw::security {

struct SafeWriter::Impl
{
    QString requestedRoot;
    QString root;
    QFile temp;
    QString tempPath;
    QStringList pendingComponents;
    bool pending = false;

    QString pathOf(const QStringList &components) const
    {
        QString p = root;
        for (const QString &c : components)
            p += QLatin1Char('/') + c;
        return p;
    }
};

SafeWriter::SafeWriter(QString rootDirectory)
    : d(std::make_unique<Impl>())
{
    d->requestedRoot = std::move(rootDirectory);
}

SafeWriter::~SafeWriter()
{
    abortFile();
}

void SafeWriter::setZoneIdentifier(const QByteArray &) {}

zw::Status SafeWriter::open()
{
    const QFileInfo info(d->requestedRoot);
    if (!info.exists() || !info.isDir())
        return zw::Status::error(zw::ErrorCode::NotFound, QStringLiteral("Le dossier de destination n'existe pas."));
    d->root = info.canonicalFilePath();
    return zw::Status::ok();
}

zw::Status SafeWriter::ensureDirectory(const QStringList &components)
{
    QString path = d->root;
    for (const QString &c : components) {
        path += QLatin1Char('/') + c;
        const QByteArray native = QFile::encodeName(path);
        struct stat st{};
        if (lstat(native.constData(), &st) != 0) {
            if (mkdir(native.constData(), 0755) != 0 && errno != EEXIST)
                return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Impossible de créer « %1 ».").arg(c));
            if (lstat(native.constData(), &st) != 0)
                return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Dossier « %1 » inaccessible.").arg(c));
        }
        if (S_ISLNK(st.st_mode))
            return zw::Status::error(zw::ErrorCode::LinkRefused,
                                     QStringLiteral("« %1 » est un lien : ZipWonder ne le traverse pas.").arg(c));
        if (!S_ISDIR(st.st_mode))
            return zw::Status::error(zw::ErrorCode::AlreadyExists,
                                     QStringLiteral("Un fichier porte déjà le nom du dossier « %1 ».").arg(c));
    }
    return zw::Status::ok();
}

ExistingInfo SafeWriter::probe(const QStringList &components) const
{
    ExistingInfo e;
    struct stat st{};
    if (lstat(QFile::encodeName(d->pathOf(components)).constData(), &st) != 0)
        return e;
    e.exists = true;
    e.isDirectory = S_ISDIR(st.st_mode);
    e.isLink = S_ISLNK(st.st_mode);
    e.size = static_cast<qint64>(st.st_size);
    e.modified = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(st.st_mtime));
    return e;
}

zw::Status SafeWriter::beginFile(const QStringList &components, QIODevice **device)
{
    abortFile();
    if (components.isEmpty())
        return zw::Status::error(zw::ErrorCode::InvalidArgument, QStringLiteral("Nom de fichier vide."));
    const QStringList parent = components.mid(0, components.size() - 1);
    if (zw::Status s = ensureDirectory(parent); !s)
        return s;
    const QString tempPath = d->pathOf(parent)
                             + QStringLiteral("/.zw-%1.zwpart")
                                   .arg(QRandomGenerator::system()->generate64(), 16, 16, QLatin1Char('0'));
    const int fd = ::open(QFile::encodeName(tempPath).constData(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0644);
    if (fd < 0 || !d->temp.open(fd, QIODevice::WriteOnly, QFileDevice::AutoCloseHandle)) {
        if (fd >= 0)
            ::close(fd);
        return zw::Status::error(zw::ErrorCode::IoError,
                                 QStringLiteral("Impossible de créer « %1 ».").arg(components.last()));
    }
    d->tempPath = tempPath;
    d->pendingComponents = components;
    d->pending = true;
    *device = &d->temp;
    return zw::Status::ok();
}

zw::Status SafeWriter::commitFile(CommitMode mode, const QDateTime &modified, QStringList *finalComponents)
{
    if (!d->pending)
        return zw::Status::error(zw::ErrorCode::InvalidArgument, QStringLiteral("Aucun fichier en cours."));
    if (!d->temp.flush()) {
        abortFile();
        return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Écriture impossible (disque plein ?)."));
    }
    if (modified.isValid()) {
        struct timespec times[2];
        times[0].tv_sec = times[1].tv_sec = static_cast<time_t>(modified.toSecsSinceEpoch());
        times[0].tv_nsec = times[1].tv_nsec = 0;
        futimens(d->temp.handle(), times);
    }
    d->temp.close();

    QStringList target = d->pendingComponents;
    const QString originalName = target.last();
    const QByteArray temp = QFile::encodeName(d->tempPath);
    for (int attempt = 1; attempt < 10000; ++attempt) {
        if (mode == CommitMode::KeepBoth && attempt > 1)
            target.last() = keepBothName(originalName, attempt);
        const QByteArray dest = QFile::encodeName(d->pathOf(target));
        if (mode == CommitMode::Replace) {
            if (::rename(temp.constData(), dest.constData()) == 0)
                break;
        } else if (::link(temp.constData(), dest.constData()) == 0) {  // link() échoue si le nom est pris
            ::unlink(temp.constData());
            break;
        } else if (errno == EEXIST) {
            if (mode == CommitMode::KeepBoth)
                continue;
            return zw::Status::error(zw::ErrorCode::AlreadyExists,
                                     QStringLiteral("« %1 » existe déjà.").arg(target.join(QLatin1Char('/'))));
        }
        abortFile();
        return zw::Status::error(zw::ErrorCode::IoError,
                                 QStringLiteral("Impossible d'enregistrer « %1 ».").arg(target.join(QLatin1Char('/'))));
    }
    d->pending = false;
    if (finalComponents)
        *finalComponents = target;
    return zw::Status::ok();
}

void SafeWriter::abortFile()
{
    if (!d->pending)
        return;
    if (d->temp.isOpen())
        d->temp.close();
    ::unlink(QFile::encodeName(d->tempPath).constData());
    d->pending = false;
}

zw::Status SafeWriter::setDirectoryTime(const QStringList &components, const QDateTime &modified)
{
    if (!modified.isValid() || components.isEmpty())
        return zw::Status::ok();
    struct timespec times[2];
    times[0].tv_sec = times[1].tv_sec = static_cast<time_t>(modified.toSecsSinceEpoch());
    times[0].tv_nsec = times[1].tv_nsec = 0;
    utimensat(AT_FDCWD, QFile::encodeName(d->pathOf(components)).constData(), times, AT_SYMLINK_NOFOLLOW);
    return zw::Status::ok();
}

QByteArray readZoneIdentifier(const QString &)
{
    return {};
}

} // namespace zw::security

#endif // !Q_OS_WIN
