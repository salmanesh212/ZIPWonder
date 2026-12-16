// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Abstraction des formats d'archive (ADR-0003).
//
// Chaque format déclare ses capacités. L'interface n'affiche que ce qui est déclaré, et chaque
// capacité déclarée est prouvée par un test (test d'acceptation 10 : tests/formats/tst_registry.cpp,
// cas declaredCapabilitiesWork).

#include "zw/core/archive_entry.h"
#include "zw/core/cancellation.h"
#include "zw/core/status.h"

#include <QFlags>
#include <QIODevice>
#include <QStringList>

#include <functional>

namespace zw::formats {

enum class FormatId {
    Unknown,
    Zip,
    Tar,
    TarGzip,
    TarBzip2,
    // Reconnus mais non pris en charge en v1 (ADR-0004) : message clair plutôt qu'« inconnu ».
    SevenZip,
    Xz,
    Rar,
    Gzip,   // fichier .gz qui ne contient pas de TAR
    Bzip2,  // fichier .bz2 qui ne contient pas de TAR
};

enum class Capability : quint32 {
    List = 0x01,           // lister le contenu
    Extract = 0x02,        // extraire
    Test = 0x04,           // vérifier l'intégrité
    Create = 0x08,         // créer une archive
    PreserveTimes = 0x10,  // conserver la date de modification
};
Q_DECLARE_FLAGS(Capabilities, Capability)

struct FormatInfo
{
    FormatId id = FormatId::Unknown;
    QString key;          // identifiant stable : "zip", "tar", "tar.gz"…
    QString displayName;  // nom affiché
    QStringList extensions;
    Capabilities capabilities;
    bool backslashIsSeparator = false;  // D3 : vrai pour ZIP, faux pour TAR
    QString unsupportedReason;          // explication si aucune capacité

    bool can(Capability c) const { return capabilities.testFlag(c); }
    bool isSupported() const { return can(Capability::List); }
};

using ByteCallback = std::function<void(qint64 bytes)>;

// Lecture séquentielle : next() avance à l'entrée suivante, readData() ou skipData() consomme
// son contenu. Un lecteur n'écrit JAMAIS sur le disque (ADR-0002).
class ArchiveReader
{
public:
    virtual ~ArchiveReader() = default;
    virtual zw::Status open(const QString &path) = 0;
    virtual zw::Status next(zw::ArchiveEntry &entry, bool &atEnd) = 0;
    virtual zw::Status readData(QIODevice &sink, const zw::CancellationToken &token,
                                const ByteCallback &onBytes = {}) = 0;
    virtual zw::Status skipData() = 0;
};

class ArchiveWriter
{
public:
    virtual ~ArchiveWriter() = default;
    void setLevel(int level) { m_level = level; }
    virtual zw::Status open(const QString &path) = 0;
    // data peut être nul pour un dossier. entry.size doit être exact pour un fichier.
    virtual zw::Status addEntry(const zw::ArchiveEntry &entry, QIODevice *data,
                                const zw::CancellationToken &token, const ByteCallback &onBytes = {}) = 0;
    virtual zw::Status finish() = 0;
    virtual void abort() = 0;

protected:
    int m_level = 6;
};

} // namespace zw::formats

Q_DECLARE_OPERATORS_FOR_FLAGS(zw::formats::Capabilities)
