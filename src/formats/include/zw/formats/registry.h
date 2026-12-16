// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

#include "zw/formats/format.h"

#include <memory>

namespace zw::formats {

// Registre statique des formats (ADR-0003) : la liste est fixée à la compilation.
class FormatRegistry
{
public:
    static const QList<FormatInfo> &all();
    static const FormatInfo &info(FormatId id);
    static const FormatInfo *findByKey(const QString &key);

    // Détecte le format d'après les premiers octets du fichier (sa signature), jamais d'après
    // l'extension, qui peut mentir.
    static FormatId detect(const QString &path, zw::Status *status = nullptr);

    // nullptr si le format ne déclare pas la capacité correspondante.
    static std::unique_ptr<ArchiveReader> createReader(FormatId id);
    static std::unique_ptr<ArchiveWriter> createWriter(FormatId id);
};

} // namespace zw::formats
