// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/security/safe_writer.h"

namespace zw::security {

QString keepBothName(const QString &fileName, int number)
{
    const qsizetype dot = fileName.lastIndexOf(QLatin1Char('.'));
    const bool hasExtension = dot > 0;  // un point en première position n'est pas une extension
    const QString base = hasExtension ? fileName.left(dot) : fileName;
    const QString ext = hasExtension ? fileName.mid(dot) : QString();
    return QStringLiteral("%1 (%2)%3").arg(base).arg(number).arg(ext);
}

} // namespace zw::security
