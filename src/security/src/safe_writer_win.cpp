// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Écrivain sûr, version Windows (API Win32, chemins longs « \\?\ »).
#include <QtGlobal>

#ifdef Q_OS_WIN

#include "zw/core/logging.h"
#include "zw/security/safe_writer.h"

#include <QDir>
#include <QFile>
#include <QRandomGenerator>

#include <fcntl.h>
#include <io.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace zw::security {

namespace {

std::wstring wide(const QString &s)
{
    return s.toStdWString();
}

QString lastErrorText()
{
    return QStringLiteral("erreur Windows %1").arg(GetLastError());
}

FILETIME toFileTime(const QDateTime &t)
{
    // FILETIME : intervalles de 100 ns depuis le 1er janvier 1601 (UTC).
    const quint64 v = static_cast<quint64>(t.toMSecsSinceEpoch() + 11644473600000LL) * 10000ULL;
    FILETIME ft;
    ft.dwLowDateTime = static_cast<DWORD>(v & 0xFFFFFFFFu);
    ft.dwHighDateTime = static_cast<DWORD>(v >> 32);
    return ft;
}

QDateTime fromFileTime(const FILETIME &ft)
{
    const quint64 v = (static_cast<quint64>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    return QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(v / 10000ULL) - 11644473600000LL);
}

QString finalPathOf(HANDLE h)
{
    wchar_t buffer[32768];
    const DWORD n = GetFinalPathNameByHandleW(h, buffer, 32768, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
    if (n == 0 || n >= 32768)
        return {};
    return QString::fromWCharArray(buffer, static_cast<qsizetype>(n));
}

void deleteByHandle(HANDLE h)
{
    FILE_DISPOSITION_INFO info{TRUE};
    SetFileInformationByHandle(h, FileDispositionInfo, &info, sizeof info);
}

} // namespace

struct SafeWriter::Impl
{
    QString requestedRoot;
    QString root;  // chemin réel, forme « \\?\C:\… »
    QByteArray zoneIdentifier;

    QFile temp;
    QString tempPath;
    QStringList pendingComponents;
    bool pending = false;

    QString pathOf(const QStringList &components) const
    {
        QString p = root;
        for (const QString &c : components)
            p += QLatin1Char('\\') + c;
        return p;
    }

    bool isUnderRoot(const QString &finalPath) const
    {
        return finalPath.startsWith(root + QLatin1Char('\\'), Qt::CaseInsensitive);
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

void SafeWriter::setZoneIdentifier(const QByteArray &content)
{
    d->zoneIdentifier = content;
}

zw::Status SafeWriter::open()
{
    const QString native = QDir::toNativeSeparators(QDir::cleanPath(QDir(d->requestedRoot).absolutePath()));
    HANDLE h = CreateFileW(wide(native).c_str(), FILE_READ_ATTRIBUTES,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return zw::Status::error(zw::ErrorCode::NotFound, QStringLiteral("Le dossier de destination n'existe pas."));
    BY_HANDLE_FILE_INFORMATION info{};
    const bool isDir = GetFileInformationByHandle(h, &info) && (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
    d->root = finalPathOf(h);
    CloseHandle(h);
    if (!isDir || d->root.isEmpty())
        return zw::Status::error(zw::ErrorCode::InvalidArgument, QStringLiteral("La destination n'est pas un dossier."));
    return zw::Status::ok();
}

zw::Status SafeWriter::ensureDirectory(const QStringList &components)
{
    QString path = d->root;
    for (const QString &c : components) {
        path += QLatin1Char('\\') + c;
        DWORD attrs = GetFileAttributesW(wide(path).c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES) {
            if (!CreateDirectoryW(wide(path).c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
                return zw::Status::error(zw::ErrorCode::IoError,
                                         QStringLiteral("Impossible de créer le dossier « %1 » (%2).")
                                             .arg(c, lastErrorText()));
            attrs = GetFileAttributesW(wide(path).c_str());
        }
        if (attrs == INVALID_FILE_ATTRIBUTES)
            return zw::Status::error(zw::ErrorCode::IoError,
                                     QStringLiteral("Dossier « %1 » inaccessible (%2).").arg(c, lastErrorText()));
        if (attrs & FILE_ATTRIBUTE_REPARSE_POINT)
            return zw::Status::error(zw::ErrorCode::LinkRefused,
                                     QStringLiteral("« %1 » est un lien ou une jonction : ZipWonder ne le traverse "
                                                    "pas, pour ne rien écrire hors du dossier choisi.").arg(c));
        if (!(attrs & FILE_ATTRIBUTE_DIRECTORY))
            return zw::Status::error(zw::ErrorCode::AlreadyExists,
                                     QStringLiteral("Un fichier porte déjà le nom du dossier « %1 ».").arg(c));
    }
    return zw::Status::ok();
}

ExistingInfo SafeWriter::probe(const QStringList &components) const
{
    ExistingInfo e;
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(wide(d->pathOf(components)).c_str(), GetFileExInfoStandard, &data))
        return e;
    e.exists = true;
    e.isDirectory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    e.isLink = (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
    e.size = (static_cast<qint64>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
    e.modified = fromFileTime(data.ftLastWriteTime);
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

    const QString tempName = QStringLiteral(".zw-%1.zwpart")
                                 .arg(QRandomGenerator::system()->generate64(), 16, 16, QLatin1Char('0'));
    const QString tempPath = d->pathOf(parent) + QLatin1Char('\\') + tempName;
    HANDLE h = CreateFileW(wide(tempPath).c_str(), GENERIC_WRITE | DELETE, 0, nullptr, CREATE_NEW,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return zw::Status::error(zw::ErrorCode::IoError,
                                 QStringLiteral("Impossible de créer « %1 » (%2).").arg(components.last(), lastErrorText()));

    // Vérification sur le fichier réellement ouvert : il doit être dans la racine.
    if (!d->isUnderRoot(finalPathOf(h))) {
        deleteByHandle(h);
        CloseHandle(h);
        return zw::Status::error(zw::ErrorCode::LinkRefused,
                                 QStringLiteral("L'écriture de « %1 » aurait abouti hors du dossier choisi : refusée.")
                                     .arg(components.join(QLatin1Char('/'))));
    }
    const int fd = _open_osfhandle(reinterpret_cast<intptr_t>(h), _O_WRONLY | _O_BINARY);
    if (fd < 0) {
        deleteByHandle(h);
        CloseHandle(h);
        return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Fichier temporaire inutilisable."));
    }
    if (!d->temp.open(fd, QIODevice::WriteOnly, QFileDevice::AutoCloseHandle)) {
        _close(fd);
        DeleteFileW(wide(tempPath).c_str());
        return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Fichier temporaire inutilisable."));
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
        const FILETIME ft = toFileTime(modified);
        SetFileTime(reinterpret_cast<HANDLE>(_get_osfhandle(d->temp.handle())), nullptr, nullptr, &ft);
    }
    d->temp.close();

    if (!d->zoneIdentifier.isEmpty()) {
        const std::wstring ads = wide(d->tempPath + QStringLiteral(":Zone.Identifier"));
        HANDLE h = CreateFileW(ads.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            WriteFile(h, d->zoneIdentifier.constData(), static_cast<DWORD>(d->zoneIdentifier.size()), &written, nullptr);
            CloseHandle(h);
        } else {
            qCWarning(zw::log::lcSecurity) << "Marque de provenance non recopiée :" << lastErrorText();
        }
    }

    QStringList target = d->pendingComponents;
    const QString originalName = target.last();
    for (int attempt = 1; attempt < 10000; ++attempt) {
        if (mode == CommitMode::KeepBoth && attempt > 1)
            target.last() = keepBothName(originalName, attempt);
        if (mode == CommitMode::KeepBoth && probe(target).exists)
            continue;
        const DWORD flags = mode == CommitMode::Replace ? MOVEFILE_REPLACE_EXISTING : 0;
        if (MoveFileExW(wide(d->tempPath).c_str(), wide(d->pathOf(target)).c_str(), flags)) {
            d->pending = false;
            if (finalComponents)
                *finalComponents = target;
            return zw::Status::ok();
        }
        const DWORD err = GetLastError();
        const bool taken = err == ERROR_ALREADY_EXISTS || err == ERROR_FILE_EXISTS;
        if (taken && mode == CommitMode::KeepBoth)
            continue;  // pris entre-temps : on essaie le numéro suivant
        if (taken && mode == CommitMode::NoReplace)
            return zw::Status::error(zw::ErrorCode::AlreadyExists,
                                     QStringLiteral("« %1 » existe déjà.").arg(target.join(QLatin1Char('/'))));
        abortFile();
        return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Impossible d'enregistrer « %1 » (erreur Windows %2).")
                                                             .arg(target.join(QLatin1Char('/'))).arg(err));
    }
    abortFile();
    return zw::Status::error(zw::ErrorCode::AlreadyExists, QStringLiteral("Aucun nom libre trouvé."));
}

void SafeWriter::abortFile()
{
    if (!d->pending)
        return;
    if (d->temp.isOpen())
        d->temp.close();
    DeleteFileW(wide(d->tempPath).c_str());
    d->pending = false;
}

zw::Status SafeWriter::setDirectoryTime(const QStringList &components, const QDateTime &modified)
{
    if (!modified.isValid() || components.isEmpty())
        return zw::Status::ok();
    HANDLE h = CreateFileW(wide(d->pathOf(components)).c_str(), FILE_WRITE_ATTRIBUTES,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Date du dossier non modifiable."));
    const FILETIME ft = toFileTime(modified);
    SetFileTime(h, nullptr, nullptr, &ft);
    CloseHandle(h);
    return zw::Status::ok();
}

QByteArray readZoneIdentifier(const QString &path)
{
    QFile ads(QDir::toNativeSeparators(QDir(path).absolutePath()) + QStringLiteral(":Zone.Identifier"));
    if (!ads.open(QIODevice::ReadOnly))
        return {};
    return ads.read(64 * 1024);
}

} // namespace zw::security

#endif // Q_OS_WIN
