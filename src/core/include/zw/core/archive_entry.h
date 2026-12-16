// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

#include <QDateTime>
#include <QString>

namespace zw {

enum class EntryType { File, Directory, Symlink, Hardlink, Special };

// Une entrée telle qu'elle est enregistrée dans l'archive. Le nom n'est PAS nettoyé :
// c'est le rôle du planificateur d'extraction (zw::security).
struct ArchiveEntry
{
    QString name;
    EntryType type = EntryType::File;
    qint64 size = -1;            // -1 si inconnue
    qint64 compressedSize = -1;  // -1 si inconnue ou sans objet
    QDateTime modified;          // invalide si absente
    QString linkTarget;          // pour les liens
    bool encrypted = false;
};

} // namespace zw
