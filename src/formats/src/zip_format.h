// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

#include "zw/formats/format.h"

namespace zw::formats {

std::unique_ptr<ArchiveReader> makeZipReader();
std::unique_ptr<ArchiveWriter> makeZipWriter();

// Décode un nom stocké dans un ZIP : UTF-8 si le drapeau l'indique ou si les octets sont de
// l'UTF-8 valide, sinon page de code IBM 437 (valeur historique du format).
QString decodeZipName(const QByteArray &raw, bool utf8Flag);

} // namespace zw::formats
