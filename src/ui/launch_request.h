// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Ligne de commande de ZipWonder.exe (M8). C'est par elle que l'Explorateur de Windows (DLL du menu
// contextuel, ou verbes du registre) demande une action :
//   ZipWonder.exe <archive>                      ouvrir (double-clic, « Ouvrir avec »)
//   ZipWonder.exe --open <archive>               ouvrir
//   ZipWonder.exe --compress <élément>...        préparer une archive avec ces fichiers et dossiers
//   ZipWonder.exe --extract-here <archive>...    extraire dans le dossier de chaque archive
//   ZipWonder.exe --extract-to <archive>...      extraire dans un sous-dossier « nom de l'archive »
// Pour une très grande sélection, la liste des chemins peut venir d'un fichier texte UTF-8, un chemin
// par ligne : --list <fichier>. Ce fichier est lu puis supprimé s'il est dans le dossier temporaire.

#include <QString>
#include <QStringList>

namespace zw::ui {

struct LaunchRequest
{
    enum class Action { None, Open, Compress, ExtractHere, ExtractTo };

    Action action = Action::None;
    QStringList paths;  // chemins absolus, sans doublon, dans l'ordre reçu
    QString error;      // non vide : la ligne de commande était incorrecte (journalisé, jamais bloquant)

    // Nom stable passé au QML : "open", "compress", "extractHere", "extractTo" ou "".
    QString actionName() const;
};

// Lit les arguments (arguments[0] est le programme). Fonction pure, sauf la lecture de --list.
LaunchRequest parseLaunchRequest(const QStringList &arguments);

} // namespace zw::ui
