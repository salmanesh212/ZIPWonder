// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Opérations complètes du moteur. Elles sont synchrones : l'interface les lance via JobRunner,
// sur un autre fil d'exécution, pour ne jamais geler la fenêtre.

#include "zw/core/cancellation.h"
#include "zw/core/progress.h"
#include "zw/core/status.h"
#include "zw/formats/format.h"
#include "zw/security/extraction_plan.h"
#include "zw/security/safe_writer.h"

#include <functional>

namespace zw::services {

// ---- Inspecter : lister et classer, sans rien écrire (D1, D4) ----
struct InspectResult
{
    zw::Status status;
    zw::formats::FormatId format = zw::formats::FormatId::Unknown;
    zw::security::ExtractionPlan plan;
};
InspectResult inspectArchive(const QString &archivePath, const zw::CancellationToken &token);

// ---- Extraire ----
enum class UnsafePolicy {
    Cancel,      // par défaut (D2) : rien n'est extrait
    SafeOnly,    // seuls les fichiers sûrs
    KeepInside,  // tout, les fichiers à risque étant ramenés et renommés DANS le dossier choisi
};

enum class ConflictChoice { KeepBoth, Replace, Skip, Cancel };

struct ConflictQuestion
{
    QString relativePath;
    zw::security::ExistingInfo existing;
    qint64 incomingSize = -1;
    QDateTime incomingModified;
};
// *applyToAll : à mettre à vrai pour appliquer le choix aux conflits suivants (D5).
using ConflictResolver = std::function<ConflictChoice(const ConflictQuestion &, bool *applyToAll)>;

struct ExtractOptions
{
    QString archivePath;
    QString destination;  // doit exister
    UnsafePolicy unsafePolicy = UnsafePolicy::Cancel;
    ConflictResolver onConflict;  // absent : « Garder les deux » (D5)
    bool propagateZoneIdentifier = true;  // D13
};

enum class Outcome { Written, Renamed, KeptBoth, Replaced, Skipped, Failed };

struct ItemResult
{
    QString storedName;   // nom tel qu'enregistré dans l'archive
    QString writtenPath;  // chemin relatif réellement écrit (vide si rien n'a été écrit)
    Outcome outcome = Outcome::Written;
    QList<zw::security::Finding> findings;
    QString message;
};

struct ExtractReport
{
    zw::Status status;
    QList<ItemResult> items;  // fichiers uniquement (les dossiers ne sont listés qu'en cas d'échec)
    qint64 bytesWritten = 0;
    int unsafeCount = 0;
    int count(Outcome o) const;
};
ExtractReport extractArchive(const ExtractOptions &options, const zw::CancellationToken &token,
                             zw::ProgressReporter *progress = nullptr);

// ---- Créer ----
struct CreateOptions
{
    QStringList inputs;  // fichiers et dossiers
    QString outputPath;  // ne doit pas exister (voir suggestArchiveName)
    zw::formats::FormatId format = zw::formats::FormatId::Zip;
    int level = 6;       // 0 = sans compression, 1 à 9
};

struct CreateReport
{
    zw::Status status;
    int files = 0;
    int directories = 0;
    QStringList skipped;  // liens et éléments non lisibles, avec la raison
    qint64 bytesRead = 0;
};
CreateReport createArchive(const CreateOptions &options, const zw::CancellationToken &token,
                           zw::ProgressReporter *progress = nullptr);

// Nom proposé pour une archive rapide (D11) : un fichier → son nom sans extension ; un dossier → son
// nom ; plusieurs éléments → le nom du dossier parent. « (2) », « (3) »… seulement si le nom est pris.
QString suggestArchiveName(const QStringList &inputs, const QString &extension);

// ---- Tester l'intégrité ----
struct TestReport
{
    zw::Status status;
    int entriesChecked = 0;
    QStringList failures;  // « nom : raison »
    QList<QPair<QString, zw::ErrorCode>> failedEntries;  // nom et cause, pour l'interface
};
TestReport testArchive(const QString &archivePath, const zw::CancellationToken &token,
                       zw::ProgressReporter *progress = nullptr);

} // namespace zw::services
