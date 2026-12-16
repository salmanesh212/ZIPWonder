// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/security/extraction_plan.h"

#include <QRegularExpression>

namespace zw::security {

namespace {

constexpr int kMaxComponent = 255;

void addFinding(PlannedEntry &p, Finding f)
{
    if (!p.findings.contains(f))
        p.findings.append(f);
}

bool isReservedWindowsName(const QString &component)
{
    // Le nom « de base » est ce qui précède le premier point, espaces finaux ignorés : « con.txt » est réservé.
    QString base = component.section(QLatin1Char('.'), 0, 0).trimmed().toUpper();
    static const QStringList fixed = {QStringLiteral("CON"), QStringLiteral("PRN"), QStringLiteral("AUX"),
                                      QStringLiteral("NUL"), QStringLiteral("CONIN$"), QStringLiteral("CONOUT$")};
    if (fixed.contains(base))
        return true;
    if (base.size() == 4 && (base.startsWith(QLatin1String("COM")) || base.startsWith(QLatin1String("LPT")))) {
        const QChar d = base.at(3);
        // Chiffres 1 à 9, et les exposants ¹ ² ³ que Windows traite aussi comme des numéros de port.
        return (d >= QLatin1Char('1') && d <= QLatin1Char('9')) || d == QChar(0x00B9) || d == QChar(0x00B2)
               || d == QChar(0x00B3);
    }
    return false;
}

// Corrige un élément de chemin selon les règles. Retourne l'élément corrigé.
QString sanitizeComponent(QString c, const PathRules &rules, PlannedEntry &p)
{
    for (QChar &ch : c) {
        if (ch.unicode() < 0x20 || ch.unicode() == 0x7F) {
            ch = QLatin1Char('_');
            addFinding(p, Finding::ControlCharacter);
        } else if (ch == QLatin1Char('\\')) {
            // Uniquement possible si « \ » n'est pas un séparateur (TAR, D3).
            if (rules.windowsNames) {
                ch = QLatin1Char('_');
                addFinding(p, Finding::BackslashInName);
            }
        } else if (rules.windowsNames && QStringLiteral("<>:\"|?*").contains(ch)) {
            ch = QLatin1Char('_');
            addFinding(p, Finding::ForbiddenCharacter);
        }
    }
    if (rules.windowsNames) {
        if (c.endsWith(QLatin1Char('.')) || c.endsWith(QLatin1Char(' '))) {
            while (c.endsWith(QLatin1Char('.')) || c.endsWith(QLatin1Char(' ')))
                c.chop(1);
            c.append(QLatin1Char('_'));
            addFinding(p, Finding::TrailingDotOrSpace);
        }
        if (isReservedWindowsName(c)) {
            const qsizetype dot = c.indexOf(QLatin1Char('.'));
            c.insert(dot < 0 ? c.size() : dot, QLatin1Char('_'));
            addFinding(p, Finding::ReservedName);
        }
    }
    return c;
}

} // namespace

PathRules PathRules::forHost(bool backslashIsSeparator)
{
    PathRules r;
    r.backslashIsSeparator = backslashIsSeparator;
#ifdef Q_OS_WIN
    r.windowsNames = true;
    r.caseInsensitive = true;
#endif
    return r;
}

int ExtractionPlan::count(Verdict v) const
{
    int n = 0;
    for (const PlannedEntry &e : entries)
        n += e.verdict == v ? 1 : 0;
    return n;
}

PlannedEntry planEntry(int index, const zw::ArchiveEntry &entry, const PathRules &rules)
{
    PlannedEntry p;
    p.index = index;
    p.entry = entry;

    if (entry.type == zw::EntryType::Symlink || entry.type == zw::EntryType::Hardlink) {
        p.verdict = Verdict::Skipped;
        addFinding(p, Finding::Link);
        return p;
    }
    if (entry.type == zw::EntryType::Special) {
        p.verdict = Verdict::Skipped;
        addFinding(p, Finding::SpecialFile);
        return p;
    }

    QString name = entry.name;
    if (rules.backslashIsSeparator)
        name.replace(QLatin1Char('\\'), QLatin1Char('/'));

    // Préfixes qui désignent un autre endroit que le dossier choisi (D1).
    bool outside = false;
    static const QRegularExpression drive(QStringLiteral("^[A-Za-z]:"));
    if (name.startsWith(QLatin1String("//"))) {
        addFinding(p, Finding::NetworkPath);
        outside = true;
    } else if (name.startsWith(QLatin1Char('/'))) {
        addFinding(p, Finding::AbsolutePath);
        outside = true;
    } else if ((rules.windowsNames || rules.backslashIsSeparator) && drive.match(name).hasMatch()) {
        // Sous Windows (et dans un ZIP, venu le plus souvent de Windows), « C:x » vise le lecteur C.
        // Sous Linux, dans un TAR, « x:y » est un nom ordinaire.
        addFinding(p, Finding::DriveLetter);
        outside = true;
        name.replace(1, 1, QLatin1Char('/'));  // « C:x » devient « C/x » : la lettre devient un dossier (O9)
    }

    // Résolution de « . » et « .. » sans jamais remonter au-dessus du dossier choisi.
    QStringList stack;
    for (const QString &part : name.split(QLatin1Char('/'), Qt::SkipEmptyParts)) {
        if (part == QLatin1String("."))
            continue;
        if (part == QLatin1String("..")) {
            if (stack.isEmpty()) {
                addFinding(p, Finding::ParentTraversal);
                outside = true;
            } else {
                stack.removeLast();
            }
            continue;
        }
        stack.append(part);
    }

    // D12, ADR-0006 : sous Windows, « : » dans un nom désigne un flux NTFS caché (« a.txt:secret »).
    // Ces entrées ne sont jamais créées, comme les liens : elles sont ignorées et signalées.
    // Le « C: » d'une lettre de lecteur a déjà été traité plus haut.
    if (rules.windowsNames) {
        for (const QString &part : stack) {
            if (part.contains(QLatin1Char(':'))) {
                addFinding(p, Finding::AlternateStream);
                p.verdict = Verdict::Skipped;
                return p;
            }
        }
    }

    for (QString &part : stack) {
        part = sanitizeComponent(part, rules, p);
        if (part.size() > kMaxComponent) {
            addFinding(p, Finding::NameTooLong);
            p.verdict = Verdict::Skipped;
            return p;
        }
    }
    p.components = stack;

    if (stack.isEmpty() && entry.type != zw::EntryType::Directory) {
        addFinding(p, Finding::EmptyName);
        p.verdict = Verdict::Skipped;
        return p;
    }
    if (outside)
        p.verdict = Verdict::Unsafe;
    else if (!p.findings.isEmpty())
        p.verdict = Verdict::Renamed;
    else
        p.verdict = Verdict::Safe;
    return p;
}

QString describe(Finding finding)
{
    switch (finding) {
    case Finding::ParentTraversal:
        return QStringLiteral("Ce fichier essaie de sortir du dossier choisi (« .. »).");
    case Finding::AbsolutePath:
        return QStringLiteral("Ce fichier vise un emplacement précis du disque, hors du dossier choisi.");
    case Finding::DriveLetter:
        return QStringLiteral("Ce fichier vise un autre disque, hors du dossier choisi.");
    case Finding::NetworkPath:
        return QStringLiteral("Ce fichier vise un emplacement réseau, hors du dossier choisi.");
    case Finding::BackslashInName:
        return QStringLiteral("Le nom contient « \\ », interdit dans un nom de fichier Windows : il est remplacé.");
    case Finding::ReservedName:
        return QStringLiteral("Ce nom est réservé par Windows (par exemple CON ou NUL) : il est modifié.");
    case Finding::ForbiddenCharacter:
        return QStringLiteral("Le nom contient un caractère interdit par Windows : il est remplacé.");
    case Finding::ControlCharacter:
        return QStringLiteral("Le nom contient un caractère invisible : il est remplacé.");
    case Finding::TrailingDotOrSpace:
        return QStringLiteral("Le nom finit par un point ou une espace, refusé par Windows : il est modifié.");
    case Finding::Link:
        return QStringLiteral("Les liens ne sont pas créés, par sécurité.");
    case Finding::SpecialFile:
        return QStringLiteral("Les fichiers spéciaux (périphériques…) ne sont pas créés.");
    case Finding::EmptyName:
        return QStringLiteral("Le nom de ce fichier est vide.");
    case Finding::NameTooLong:
        return QStringLiteral("Un élément du nom dépasse 255 caractères.");
    case Finding::AlternateStream:
        return QStringLiteral("Ce nom vise un flux caché de Windows : il n'est pas créé, par sécurité.");
    }
    return {};
}

} // namespace zw::security
