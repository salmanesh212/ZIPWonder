// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "launch_request.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>

#include <string>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace zw::ui {

namespace {

constexpr qint64 kMaxListBytes = 16 * 1024 * 1024;  // une liste plus grosse est refusée

// Chemin canonique d'un dossier existant, sous sa forme longue. Sous Windows, un même dossier peut s'écrire
// avec des noms courts « 8.3 » (C:\Users\WDAGUT~1) ou longs (C:\Users\WDAGUtilityAccount), et
// canonicalPath() ne les unifie pas : sans cela, deux écritures du même dossier ne seraient pas égales.
QString longCanonicalDir(const QString &dir)
{
    QString path = QDir(dir).canonicalPath();
#ifdef Q_OS_WIN
    if (path.isEmpty())
        return path;
    const std::wstring in = QDir::toNativeSeparators(path).toStdWString();
    const DWORD size = GetLongPathNameW(in.c_str(), nullptr, 0);
    if (size == 0)
        return path;
    std::wstring out(size, L'\0');
    const DWORD n = GetLongPathNameW(in.c_str(), out.data(), size);
    if (n == 0 || n >= size)
        return path;
    out.resize(n);
    path = QDir::fromNativeSeparators(QString::fromStdWString(out));
#endif
    return path;
}

// Lit un fichier de liste (un chemin par ligne). Le supprime s'il est dans le dossier temporaire :
// c'est la DLL du menu contextuel qui l'a écrit pour cette seule action.
bool readList(const QString &file, QStringList &out, QString &error)
{
    QFile f(file);
    if (f.size() > kMaxListBytes) {
        error = QStringLiteral("liste trop grande");
        return false;
    }
    if (!f.open(QIODevice::ReadOnly)) {
        error = QStringLiteral("liste illisible");
        return false;
    }
    const QString text = QString::fromUtf8(f.readAll());
    f.close();
    const QString temp = longCanonicalDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation));
    const QString dir = longCanonicalDir(QFileInfo(file).absolutePath());
    if (!temp.isEmpty() && dir.compare(temp, Qt::CaseInsensitive) == 0)
        QFile::remove(file);
    for (QString line : text.split(QLatin1Char('\n'))) {
        line = line.trimmed();
        if (!line.isEmpty())
            out << line;
    }
    return true;
}

} // namespace

QString LaunchRequest::actionName() const
{
    switch (action) {
    case Action::None:
        return {};
    case Action::Open:
        return QStringLiteral("open");
    case Action::Compress:
        return QStringLiteral("compress");
    case Action::ExtractHere:
        return QStringLiteral("extractHere");
    case Action::ExtractTo:
        return QStringLiteral("extractTo");
    }
    return {};
}

LaunchRequest parseLaunchRequest(const QStringList &arguments)
{
    using Action = LaunchRequest::Action;
    LaunchRequest r;
    QStringList raw;
    bool explicitAction = false;

    for (int i = 1; i < arguments.size(); ++i) {
        const QString &a = arguments.at(i);
        Action next = Action::None;
        if (a == QLatin1String("--open"))
            next = Action::Open;
        else if (a == QLatin1String("--compress"))
            next = Action::Compress;
        else if (a == QLatin1String("--extract-here"))
            next = Action::ExtractHere;
        else if (a == QLatin1String("--extract-to"))
            next = Action::ExtractTo;

        if (next != Action::None) {
            if (explicitAction && next != r.action) {
                r.error = QStringLiteral("plusieurs actions demandées");
                return LaunchRequest{Action::None, {}, r.error};
            }
            r.action = next;
            explicitAction = true;
        } else if (a == QLatin1String("--list")) {
            if (i + 1 >= arguments.size()) {
                r.error = QStringLiteral("--list sans fichier");
                return LaunchRequest{Action::None, {}, r.error};
            }
            QString error;
            if (!readList(arguments.at(++i), raw, error))
                return LaunchRequest{Action::None, {}, error};
        } else if (a == QLatin1String("--")) {
            raw << arguments.mid(i + 1);
            break;
        } else if (a.startsWith(QLatin1Char('-')) && a.size() > 1) {
            // Option inconnue : ignorée et signalée. Un chemin qui commence par « - » passe après « -- ».
            r.error = QStringLiteral("option inconnue : %1").arg(a);
        } else {
            raw << a;
        }
    }

    QSet<QString> seen;
    for (const QString &p : std::as_const(raw)) {
        const QString abs = QDir::cleanPath(QFileInfo(p).absoluteFilePath());
        const QString key = abs.toCaseFolded();
        if (seen.contains(key))
            continue;
        seen.insert(key);
        r.paths << abs;
    }

    if (!explicitAction && !r.paths.isEmpty())
        r.action = Action::Open;  // « ZipWonder.exe archive.zip »
    if (r.action == Action::Open && r.paths.size() > 1)
        r.paths = r.paths.mid(0, 1);  // une seule archive ouverte à la fois
    if (r.action != Action::None && r.paths.isEmpty()) {
        r.error = QStringLiteral("aucun fichier donné");
        r.action = Action::None;
    }
    return r;
}

} // namespace zw::ui
