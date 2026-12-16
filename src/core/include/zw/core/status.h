// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Résultat d'une opération : succès, ou code d'erreur accompagné d'un message lisible.

#include <QString>

namespace zw {

enum class ErrorCode {
    None,
    Cancelled,          // l'utilisateur a annulé
    IoError,            // lecture ou écriture sur le disque impossible
    NotFound,           // fichier introuvable
    UnsupportedFormat,  // format inconnu ou non pris en charge dans cette version
    CorruptArchive,     // archive abîmée ou tronquée
    ChecksumMismatch,   // contenu altéré (somme de contrôle différente)
    Encrypted,          // contenu chiffré : non pris en charge en v1
    UnsafeArchive,      // l'archive contient des chemins dangereux (D1, D2)
    LinkRefused,        // un lien ou une jonction aurait mené hors du dossier
    AlreadyExists,      // la destination existe déjà
    InvalidArgument,    // paramètre incorrect
};

class [[nodiscard]] Status
{
public:
    Status() = default;
    static Status ok() { return {}; }
    static Status error(ErrorCode code, QString message) { return Status(code, std::move(message)); }

    bool isOk() const { return m_code == ErrorCode::None; }
    explicit operator bool() const { return isOk(); }
    ErrorCode code() const { return m_code; }
    const QString &message() const { return m_message; }

private:
    Status(ErrorCode code, QString message)
        : m_code(code)
        , m_message(std::move(message))
    {
    }
    ErrorCode m_code = ErrorCode::None;
    QString m_message;
};

} // namespace zw
