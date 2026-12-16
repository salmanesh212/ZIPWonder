// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Écriture sûre dans un dossier racine (ADR-0002, décisions D1, D12, D13, D14 de la SPEC).
//
// - Chaque dossier parent est créé ou vérifié un par un ; un lien ou une jonction est refusé.
// - Un fichier est écrit sous un nom temporaire (.zwpart), puis renommé d'un coup quand il est
//   complet : il est soit entier, soit absent.
// - Sur le fichier réellement ouvert, ZipWonder vérifie que son chemin final est bien dans la racine.
// - La date de modification d'origine est conservée (D8) et la marque « venu d'Internet » est
//   recopiée si l'archive la porte (D13).

#include "zw/core/status.h"

#include <QDateTime>
#include <QIODevice>
#include <QStringList>

#include <memory>

namespace zw::security {

enum class CommitMode {
    NoReplace,  // échoue (AlreadyExists) si le nom est pris
    Replace,    // remplace le fichier existant, en une seule opération
    KeepBoth,   // choisit « nom (2).ext », « nom (3).ext »… (D7)
};

struct ExistingInfo
{
    bool exists = false;
    bool isDirectory = false;
    bool isLink = false;
    qint64 size = -1;
    QDateTime modified;
};

class SafeWriter
{
public:
    explicit SafeWriter(QString rootDirectory);
    ~SafeWriter();
    SafeWriter(const SafeWriter &) = delete;
    SafeWriter &operator=(const SafeWriter &) = delete;

    // Vérifie que la racine existe et mémorise son chemin réel.
    zw::Status open();

    // Contenu du flux « Zone.Identifier » à recopier sur chaque fichier (vide = aucun).
    void setZoneIdentifier(const QByteArray &content);

    zw::Status ensureDirectory(const QStringList &components);
    ExistingInfo probe(const QStringList &components) const;

    // Crée les parents puis un fichier temporaire ; *device reçoit le flux où écrire le contenu.
    zw::Status beginFile(const QStringList &components, QIODevice **device);
    // Termine le fichier en cours : date, marque, puis renommage. *finalComponents reçoit le nom retenu.
    zw::Status commitFile(CommitMode mode, const QDateTime &modified, QStringList *finalComponents = nullptr);
    // Abandonne le fichier en cours et supprime le temporaire.
    void abortFile();

    zw::Status setDirectoryTime(const QStringList &components, const QDateTime &modified);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

// « rapport.pdf », 2 → « rapport (2).pdf » ; « .profil », 2 → « .profil (2) ».
QString keepBothName(const QString &fileName, int number);

// Contenu du flux « Zone.Identifier » d'un fichier (Windows), ou vide.
QByteArray readZoneIdentifier(const QString &path);

} // namespace zw::security
