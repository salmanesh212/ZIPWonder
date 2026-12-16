// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Planification de l'extraction (décision D1 de la SPEC) : AVANT toute écriture, chaque entrée est
// résolue en un chemin relatif propre, à l'intérieur du dossier choisi, et classée.

#include "zw/core/archive_entry.h"

#include <QList>
#include <QStringList>

namespace zw::security {

struct PathRules
{
    bool backslashIsSeparator = false;  // D3 : vrai pour ZIP, faux pour TAR
    bool windowsNames = false;          // D15 : noms réservés et caractères interdits de Windows
    bool caseInsensitive = false;       // deux noms qui ne diffèrent que par la casse sont le même fichier

    // Règles du système sur lequel ZipWonder tourne.
    static PathRules forHost(bool backslashIsSeparator);
};

enum class Verdict {
    Safe,     // extrait tel quel
    Renamed,  // extrait sous un nom corrigé (D3, D15), et signalé
    Unsafe,   // vise hors du dossier : n'est extrait qu'avec l'accord de l'utilisateur, à l'intérieur (D2)
    Skipped,  // jamais créé (liens, fichiers spéciaux, flux NTFS, nom vide ou trop long)
};

enum class Finding {
    ParentTraversal,     // « .. » qui sort du dossier
    AbsolutePath,        // commence par « / »
    DriveLetter,         // commence par « C: »
    NetworkPath,         // commence par « \\serveur\partage »
    BackslashInName,     // « \ » dans un nom TAR (D3)
    ReservedName,        // CON, NUL, COM1… (D15)
    ForbiddenCharacter,  // < > : " | ? * sous Windows (D15)
    ControlCharacter,    // caractères invisibles de contrôle
    TrailingDotOrSpace,  // point ou espace final (D15)
    Link,                // lien symbolique ou physique (D12)
    SpecialFile,         // périphérique, FIFO… (D12)
    EmptyName,           // le nom ne désigne rien
    NameTooLong,         // un élément du chemin dépasse 255 caractères
    AlternateStream,     // « nom:flux » vise un flux NTFS caché (D12, ADR-0006)
};

struct PlannedEntry
{
    int index = -1;            // position dans l'archive
    zw::ArchiveEntry entry;    // tel que stocké (nom brut, pour l'affichage D4)
    QStringList components;    // chemin final relatif, nettoyé ; vide = le dossier lui-même
    Verdict verdict = Verdict::Safe;
    QList<Finding> findings;

    QString relativePath() const { return components.join(QLatin1Char('/')); }
};

struct ExtractionPlan
{
    QList<PlannedEntry> entries;
    qint64 totalBytes = 0;

    int count(Verdict v) const;
    bool hasUnsafe() const { return count(Verdict::Unsafe) > 0; }
};

// Classe une entrée. Fonction pure : aucun accès au disque.
PlannedEntry planEntry(int index, const zw::ArchiveEntry &entry, const PathRules &rules);

// Explication courte et sans jargon d'une constatation, pour l'interface et le rapport.
QString describe(Finding finding);

} // namespace zw::security
