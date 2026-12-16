// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Journalisation de ZipWonder.
//
// Chaque partie du programme écrit dans sa propre « catégorie » (zw.app, zw.core…),
// ce qui permet d'activer ou de couper le détail par partie, par exemple :
//   QT_LOGGING_RULES="zw.core.debug=true"
//
// Par défaut, le niveau « debug » est coupé (niveau minimal : info).
// Règle de confidentialité : on ne journalise jamais le contenu d'un fichier ni un mot
// de passe. Les chemins complets ne sont écrits qu'au niveau « debug ».

#include <QLoggingCategory>
#include <QString>

namespace zw::log {

Q_DECLARE_LOGGING_CATEGORY(lcApp)
Q_DECLARE_LOGGING_CATEGORY(lcCore)
Q_DECLARE_LOGGING_CATEGORY(lcFormats)
Q_DECLARE_LOGGING_CATEGORY(lcSecurity)
Q_DECLARE_LOGGING_CATEGORY(lcUi)

struct Options
{
    QString directory;                     // dossier des journaux ; vide = console seulement
    QString baseName = QStringLiteral("zipwonder");
    qint64 maxFileBytes = 1024 * 1024;     // au-delà, le fichier est tourné
    int keepFiles = 3;                     // nombre d'anciens fichiers conservés
    bool echoToConsole = true;
};

// Installe le gestionnaire de messages. Retourne false si le fichier ne peut pas être
// ouvert : la journalisation continue alors sur la console uniquement.
bool install(const Options &options);

// Restaure le gestionnaire précédent et ferme le fichier.
void shutdown();

// Chemin du fichier de journal actif, ou chaîne vide.
QString currentFilePath();

} // namespace zw::log
