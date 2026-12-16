// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Fabrique des archives de test (y compris piégées) pendant l'exécution, dans un dossier temporaire.
// Aucune archive piégée n'est jamais versionnée.

#include "zw/core/cancellation.h"
#include "zw/formats/registry.h"

#include <QBuffer>
#include <QDateTime>
#include <QFile>
#include <QList>
#include <QTimeZone>

namespace zwtest {

struct Spec
{
    QString name;
    QByteArray data;
    zw::EntryType type = zw::EntryType::File;
    QString linkTarget;
    QDateTime modified = QDateTime(QDate(2021, 3, 4), QTime(5, 6, 8), QTimeZone::UTC);
};

inline Spec file(const QString &name, const QByteArray &data = QByteArrayLiteral("contenu"))
{
    return Spec{name, data, zw::EntryType::File, {}, QDateTime(QDate(2021, 3, 4), QTime(5, 6, 8), QTimeZone::UTC)};
}

inline Spec dir(const QString &name)
{
    return Spec{name, {}, zw::EntryType::Directory, {}, QDateTime(QDate(2020, 1, 2), QTime(3, 4, 6), QTimeZone::UTC)};
}

inline Spec link(const QString &name, const QString &target)
{
    return Spec{name, {}, zw::EntryType::Symlink, target, QDateTime(QDate(2021, 3, 4), QTime(5, 6, 8), QTimeZone::UTC)};
}

// Écrit l'archive ; retourne un message d'erreur, vide si tout va bien.
inline QString build(zw::formats::FormatId format, const QString &path, const QList<Spec> &specs, int level = 6)
{
    auto writer = zw::formats::FormatRegistry::createWriter(format);
    if (!writer)
        return QStringLiteral("pas d'écrivain");
    writer->setLevel(level);
    if (zw::Status s = writer->open(path); !s)
        return s.message();
    zw::CancellationToken token;
    for (const Spec &spec : specs) {
        zw::ArchiveEntry e;
        e.name = spec.name;
        e.type = spec.type;
        e.size = spec.data.size();
        e.modified = spec.modified;
        e.linkTarget = spec.linkTarget;
        QByteArray copy = spec.data;
        QBuffer buffer(&copy);
        buffer.open(QIODevice::ReadOnly);
        if (zw::Status s = writer->addEntry(e, &buffer, token); !s)
            return s.message();
    }
    if (zw::Status s = writer->finish(); !s)
        return s.message();
    return {};
}

struct Listed
{
    zw::ArchiveEntry entry;
    QByteArray data;
    zw::Status dataStatus;
};

// Lit toute l'archive avec le lecteur du registre.
inline zw::Status readAll(zw::formats::FormatId format, const QString &path, QList<Listed> &out)
{
    auto reader = zw::formats::FormatRegistry::createReader(format);
    if (!reader)
        return zw::Status::error(zw::ErrorCode::UnsupportedFormat, QStringLiteral("pas de lecteur"));
    if (zw::Status s = reader->open(path); !s)
        return s;
    zw::CancellationToken token;
    for (;;) {
        Listed l;
        bool atEnd = false;
        if (zw::Status s = reader->next(l.entry, atEnd); !s)
            return s;
        if (atEnd)
            return zw::Status::ok();
        if (l.entry.type == zw::EntryType::File) {
            QBuffer buffer(&l.data);
            buffer.open(QIODevice::WriteOnly);
            l.dataStatus = reader->readData(buffer, token, {});
        } else {
            l.dataStatus = reader->skipData();
        }
        out.append(l);
    }
}

inline QByteArray pseudoRandom(qsizetype size, quint32 seed = 42)
{
    QByteArray b(size, Qt::Uninitialized);
    quint32 x = seed;
    for (qsizetype i = 0; i < size; ++i) {
        x = x * 1664525u + 1013904223u;
        b[i] = static_cast<char>(x >> 24);
    }
    return b;
}

inline QByteArray readFile(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

inline bool writeFile(const QString &path, const QByteArray &data)
{
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(data) == data.size();
}

} // namespace zwtest
