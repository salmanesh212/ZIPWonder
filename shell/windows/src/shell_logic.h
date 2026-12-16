// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Logique du menu contextuel de l'Explorateur, sans COM ni Qt : elle est testée à part
// (tests/shell/tst_shell_logic.cpp). La DLL ne fait que décider quelles entrées montrer et lancer
// ZipWonder.exe avec les bons arguments (voir src/ui/launch_request.h). Aucune archive n'est lue ici :
// l'Explorateur charge cette DLL, elle doit rester rapide et ne jamais planter.

#include <string>
#include <vector>

namespace zw::shell {

enum class Verb { Compress, ExtractHere, ExtractTo, Open };

enum class Language { French, English, Arabic };

// Vrai si le nom porte une extension d'archive que ZipWonder sait extraire (ZIP, TAR, TAR.GZ, TAR.BZ2).
// Simple test d'extension : ZipWonder vérifie ensuite le vrai contenu et explique s'il ne convient pas.
bool looksLikeArchive(const std::wstring &path);

// Entrées montrées pour une sélection (D9, D10 de la SPEC : 3 entrées au plus) :
// - que des archives : Extraire ici, Extraire vers…, et Ouvrir s'il n'y en a qu'une ;
// - sinon (fichiers, dossiers, sélection mélangée) : Compresser avec ZipWonder.
bool isVerbVisible(Verb verb, const std::vector<std::wstring> &selection);

// Texte de l'entrée. Pour « Extraire vers », le nom du sous-dossier est celui de l'archive.
std::wstring verbTitle(Verb verb, Language language, const std::vector<std::wstring> &selection);

// Nom du sous-dossier proposé pour une archive : « photos.tar.gz » donne « photos ».
std::wstring archiveBaseName(const std::wstring &path);

// Option de ligne de commande de ZipWonder.exe pour ce verbe.
const wchar_t *verbOption(Verb verb);

// Met un argument entre guillemets selon les règles de CommandLineToArgvW (barres obliques inverses
// et guillemets compris), pour que ZipWonder reçoive exactement le chemin d'origine.
std::wstring quoteArgument(const std::wstring &argument);

// Ligne de commande complète. Si elle dépasse maxLength caractères, les chemins doivent passer par un
// fichier de liste : la fonction retourne alors une chaîne vide.
std::wstring buildCommandLine(const std::wstring &exePath, Verb verb, const std::vector<std::wstring> &paths,
                              size_t maxLength = 30000);

// Ligne de commande qui passe les chemins par un fichier de liste (« --list fichier »).
std::wstring buildListCommandLine(const std::wstring &exePath, Verb verb, const std::wstring &listFile);

// Contenu UTF-8 du fichier de liste : un chemin par ligne.
std::string listFileContent(const std::vector<std::wstring> &paths);

// Langue des entrées : réglage de ZipWonder (« fr », « en », « ar ») s'il existe, sinon celle de Windows
// (identifiant de langue principal, LANG_FRENCH = 0x0C, LANG_ARABIC = 0x01).
Language pickLanguage(const std::wstring &zipWonderSetting, unsigned short windowsPrimaryLanguage);

} // namespace zw::shell
