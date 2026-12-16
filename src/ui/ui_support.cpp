// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "ui_support.h"

#include "language.h"
#include "zw/formats/registry.h"
#include "zw/security/safe_writer.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

#include <cmath>

namespace zw::ui {

using zw::formats::FormatId;
using zw::security::Finding;
using zw::security::Verdict;

namespace {

QLocale loc()
{
    return Language::instance()->locale();
}

} // namespace

// ---------------------------------------------------------------- Fmt

Fmt::Fmt(QObject *parent)
    : QObject(parent)
{
}

QString Fmt::size(qint64 bytes)
{
    if (bytes < 0)
        return QStringLiteral("—");
    if (bytes < 1024)
        return tr("%1 o").arg(loc().toString(bytes));
    const double kb = double(bytes) / 1024.0;
    const auto one = [](double v) { return v < 10.0 ? 1 : 0; };  // « 1,9 Go » mais « 18 Mo »
    if (kb < 1024.0)
        return tr("%1 Ko").arg(loc().toString(kb, 'f', one(kb)));
    const double mb = kb / 1024.0;
    if (mb < 1024.0)
        return tr("%1 Mo").arg(loc().toString(mb, 'f', one(mb)));
    const double gb = mb / 1024.0;
    if (gb < 1024.0)
        return tr("%1 Go").arg(loc().toString(gb, 'f', one(gb)));
    return tr("%1 To").arg(loc().toString(gb / 1024.0, 'f', 1));
}

QString Fmt::number(qint64 n)
{
    return loc().toString(n);
}

QString Fmt::date(const QDateTime &t)
{
    if (!t.isValid())
        return QStringLiteral("—");
    return loc().toString(t.toLocalTime().date(), QStringLiteral("d MMM yyyy"));
}

QString Fmt::dateTime(const QDateTime &t)
{
    if (!t.isValid())
        return QStringLiteral("—");
    const QDateTime l = t.toLocalTime();
    //: Date puis heure, par exemple « 3 déc. 2026, 14:02 ».
    return tr("%1, %2").arg(loc().toString(l.date(), QStringLiteral("d MMM yyyy")),
                            loc().toString(l.time(), QStringLiteral("HH:mm")));
}

QString Fmt::relativeDay(const QDateTime &t)
{
    if (!t.isValid())
        return QStringLiteral("—");
    const QDate d = t.toLocalTime().date();
    const QDate today = QDate::currentDate();
    if (d == today)
        return loc().toString(t.toLocalTime().time(), QStringLiteral("HH:mm"));
    if (d == today.addDays(-1))
        return tr("hier");
    if (d.year() == today.year())
        return loc().toString(d, QStringLiteral("d MMM"));
    return loc().toString(d, QStringLiteral("d MMM yyyy"));
}

QString Fmt::duration(double seconds)
{
    if (!std::isfinite(seconds) || !(seconds >= 0))
        return {};
    if (seconds < 60)
        return tr("environ %1 s").arg(qMax(1, int(std::ceil(seconds / 5.0) * 5)));
    if (seconds < 3600)
        return tr("environ %1 min").arg(int(std::ceil(seconds / 60.0)));
    return tr("environ %1 h").arg(loc().toString(seconds / 3600.0, 'f', 1));
}

QString Fmt::speed(double bytesPerSecond)
{
    if (!std::isfinite(bytesPerSecond) || bytesPerSecond < 0)
        return {};
    //: Débit, par exemple « 148 Mo/s ».
    return tr("%1/s").arg(size(qint64(bytesPerSecond)));
}

QString Fmt::percent(double ratio)
{
    if (!std::isfinite(ratio))
        return {};
    //: Pourcentage, avec l'espace insécable du français.
    return tr("%1 %").arg(loc().toString(qRound(ratio * 100.0)));
}

QString Fmt::isolate(const QString &text)
{
    return QChar(0x2066) + text + QChar(0x2069);  // LRI … PDI
}

// ---------------------------------------------------------------- Formats

Formats::Formats(QObject *parent)
    : QObject(parent)
{
    connect(Language::instance(), &Language::changed, this, &Formats::changed);
}

QString Formats::displayName(FormatId id)
{
    switch (id) {
    case FormatId::Zip:
        return QStringLiteral("ZIP");
    case FormatId::Tar:
        return QStringLiteral("TAR");
    case FormatId::TarGzip:
        return QStringLiteral("TAR.GZ");
    case FormatId::TarBzip2:
        return QStringLiteral("TAR.BZ2");
    case FormatId::SevenZip:
        return QStringLiteral("7z");
    case FormatId::Xz:
        return QStringLiteral("XZ");
    case FormatId::Rar:
        return QStringLiteral("RAR");
    case FormatId::Gzip:
        return QStringLiteral("GZ");
    case FormatId::Bzip2:
        return QStringLiteral("BZ2");
    case FormatId::Unknown:
        break;
    }
    return {};
}

QString Formats::supportedList() const
{
    QStringList names;
    for (const auto &f : zw::formats::FormatRegistry::all())
        if (f.can(zw::formats::Capability::Extract))
            names << displayName(f.id);
    if (names.size() <= 1)
        return names.join(QString());
    const QString last = names.takeLast();
    //: Liste de formats : « ZIP, TAR et TAR.GZ ».
    return tr("%1 et %2").arg(names.join(tr(", ")), last);
}

QVariantList Formats::creatable() const
{
    QVariantList out;
    for (const auto &f : zw::formats::FormatRegistry::all()) {
        if (!f.can(zw::formats::Capability::Create))
            continue;
        QString description;
        switch (f.id) {
        case FormatId::Zip:
            description = tr("s'ouvre partout, sans logiciel");
            break;
        case FormatId::Tar:
            description = tr("sans compression, sauvegardes");
            break;
        case FormatId::TarGzip:
            description = tr("Linux, compression rapide");
            break;
        case FormatId::TarBzip2:
            description = tr("Linux, plus compact");
            break;
        default:
            break;
        }
        out << QVariantMap{{QStringLiteral("key"), f.key},
                           {QStringLiteral("label"), displayName(f.id)},
                           {QStringLiteral("extension"), f.extensions.value(0)},
                           {QStringLiteral("description"), description},
                           {QStringLiteral("compresses"), f.id != FormatId::Tar}};
    }
    return out;
}

QStringList Formats::openFilters() const
{
    QStringList patterns;
    for (const auto &f : zw::formats::FormatRegistry::all())
        if (f.can(zw::formats::Capability::Extract))
            for (const QString &e : f.extensions)
                patterns << QStringLiteral("*.") + e;
    return {tr("Archives (%1)").arg(patterns.join(QLatin1Char(' '))), tr("Tous les fichiers (*)")};
}

QString Formats::classify(const QString &path) const
{
    if (QFileInfo(path).isDir())
        return QStringLiteral("unknown");
    const FormatId id = zw::formats::FormatRegistry::detect(path);
    if (id == FormatId::Unknown)
        return QStringLiteral("unknown");
    return zw::formats::FormatRegistry::info(id).can(zw::formats::Capability::List) ? QStringLiteral("supported")
                                                                                     : QStringLiteral("unsupported");
}

// ---------------------------------------------------------------- Desktop

Desktop::Desktop(QObject *parent)
    : QObject(parent)
{
}

QString Desktop::toLocal(const QVariant &urlOrPath)
{
    if (urlOrPath.metaType().id() == QMetaType::QUrl)
        return QDir::cleanPath(urlOrPath.toUrl().toLocalFile());
    const QString s = urlOrPath.toString();
    if (s.startsWith(QLatin1String("file:")))
        return QDir::cleanPath(QUrl(s).toLocalFile());
    return QDir::cleanPath(s);
}

QUrl Desktop::toUrl(const QString &path)
{
    return QUrl::fromLocalFile(path);
}

QString Desktop::displayPath(const QString &path)
{
    QString p = QDir::cleanPath(path);
    const QString home = QDir::homePath();
    if (p.startsWith(home + QLatin1Char('/'), Qt::CaseInsensitive))
        p = p.mid(home.size() + 1);
    return QDir::toNativeSeparators(p);
}

QString Desktop::folderName(const QString &path)
{
    const QDir d = QFileInfo(path).absoluteDir();
    if (d.absolutePath() == QDir::homePath())
        return tr("Dossier personnel");
    return d.dirName().isEmpty() ? QDir::toNativeSeparators(d.absolutePath()) : d.dirName();
}

QString Desktop::fileName(const QString &path)
{
    return QFileInfo(path).fileName();
}

QString Desktop::parentFolder(const QString &path)
{
    return QFileInfo(path).absolutePath();
}

QString Desktop::documentsFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

bool Desktop::exists(const QString &path)
{
    return !path.isEmpty() && QFileInfo::exists(path);
}

bool Desktop::isDirectory(const QString &path)
{
    return QFileInfo(path).isDir();
}

void Desktop::openFolder(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void Desktop::revealFile(const QString &path)
{
#ifdef Q_OS_WIN
    QProcess::startDetached(QStringLiteral("explorer.exe"),
                            {QStringLiteral("/select,"), QDir::toNativeSeparators(path)});
#else
    openFolder(QFileInfo(path).absolutePath());
#endif
}

bool Desktop::makeFolder(const QString &path)
{
    return QDir().mkpath(toLocal(path));
}

QString Desktop::archiveBaseName(const QString &path)
{
    const QString name = QFileInfo(path).fileName();
    static const char *const suffixes[] = {".tar.gz", ".tar.bz2", ".tgz", ".tbz2", ".tbz", ".tar", ".zip",
                                           ".gz",     ".bz2"};
    for (const char *s : suffixes) {
        const QLatin1StringView suffix(s);
        if (name.size() > suffix.size() && name.endsWith(suffix, Qt::CaseInsensitive))
            return name.left(name.size() - suffix.size());
    }
    return QFileInfo(path).completeBaseName();
}

QString Desktop::freeFolderName(const QString &folder, const QString &base)
{
    QString candidate = base;
    for (int n = 2; QFileInfo::exists(QDir(folder).filePath(candidate)) && n < 10000; ++n)
        candidate = QStringLiteral("%1 (%2)").arg(base).arg(n);
    return candidate;
}

// ---------------------------------------------------------------- Texts

Texts::Message Texts::forError(const zw::Status &status, FormatId format)
{
    using zw::ErrorCode;
    switch (status.code()) {
    case ErrorCode::None:
        return {};
    case ErrorCode::Cancelled:
        return {tr("Opération annulée."), tr("Aucun fichier partiel n'est resté.")};
    case ErrorCode::NotFound:
        return {tr("Le fichier ou le dossier est introuvable."),
                tr("Il a peut-être été déplacé ou supprimé. Vérifiez son emplacement.")};
    case ErrorCode::IoError:
        return {tr("Impossible de lire ou d'écrire sur le disque."),
                tr("Vérifiez qu'il reste de la place et que vous avez le droit d'écrire dans ce dossier.")};
    case ErrorCode::UnsupportedFormat:
        if (format != FormatId::Unknown && !Formats::displayName(format).isEmpty())
            return {tr("Les archives %1 ne sont pas encore prises en charge.").arg(Formats::displayName(format)),
                    tr("Cette version ouvre les archives %1.").arg(Formats().supportedList())};
        return {tr("Ce fichier n'est pas une archive que ZipWonder sait ouvrir."),
                tr("Cette version ouvre les archives %1.").arg(Formats().supportedList())};
    case ErrorCode::CorruptArchive:
        return {tr("L'archive est abîmée ou incomplète."),
                tr("Téléchargez-la de nouveau, ou demandez une autre copie à la personne qui l'a envoyée.")};
    case ErrorCode::ChecksumMismatch:
        return {tr("Des fichiers de l'archive sont abîmés."),
                tr("Téléchargez-la de nouveau, ou demandez une autre copie à la personne qui l'a envoyée.")};
    case ErrorCode::Encrypted:
        return {tr("Ces fichiers sont protégés par un mot de passe."),
                tr("Les archives chiffrées ne sont pas encore prises en charge par cette version.")};
    case ErrorCode::UnsafeArchive:
        return {tr("Des fichiers de l'archive essaient de sortir du dossier choisi."),
                tr("Rien n'a été extrait. Choisissez quoi faire dans l'avertissement.")};
    case ErrorCode::LinkRefused:
        return {tr("Un dossier de destination est un lien vers un autre emplacement."),
                tr("Par sécurité, ZipWonder n'écrit pas à travers un lien. Choisissez un autre dossier.")};
    case ErrorCode::AlreadyExists:
        return {tr("Un fichier porte déjà ce nom."), tr("Choisissez un autre nom.")};
    case ErrorCode::InvalidArgument:
        return {tr("Cette opération n'est pas possible."), tr("Vérifiez votre choix puis réessayez.")};
    }
    return {};
}

QString Texts::badge(const zw::security::PlannedEntry &p)
{
    const auto &f = p.findings;
    if (p.verdict == Verdict::Unsafe) {
        if (f.contains(Finding::NetworkPath))
            return tr("Chemin réseau");
        if (f.contains(Finding::AbsolutePath) || f.contains(Finding::DriveLetter))
            return tr("Chemin absolu");
        return tr("Hors dossier");
    }
    if (p.verdict == Verdict::Skipped) {
        if (f.contains(Finding::Link))
            return tr("Lien");
        if (f.contains(Finding::SpecialFile))
            return tr("Fichier spécial");
        if (f.contains(Finding::AlternateStream))
            return tr("Flux caché");
        return tr("Nom invalide");
    }
    if (p.entry.encrypted)
        return tr("Chiffré");
    if (p.verdict == Verdict::Renamed)
        return tr("Renommé");
    return {};
}

QString Texts::shortReason(const zw::security::PlannedEntry &p)
{
    const auto &f = p.findings;
    if (f.contains(Finding::NetworkPath))
        return tr("chemin réseau");
    if (f.contains(Finding::DriveLetter))
        return tr("autre disque");
    if (f.contains(Finding::AbsolutePath))
        return tr("chemin absolu");
    if (f.contains(Finding::ParentTraversal))
        return tr("remonte hors du dossier");
    return {};
}

QStringList Texts::explanations(const zw::security::PlannedEntry &p)
{
    QStringList out;
    const QString finalName = p.components.isEmpty() ? QString() : p.components.last();
    for (const Finding f : p.findings) {
        switch (f) {
        case Finding::ParentTraversal:
            out << tr("Ce fichier remonte hors du dossier où vous extrayez. Une archive normale ne fait pas cela.");
            break;
        case Finding::AbsolutePath:
            out << tr("Ce fichier vise un emplacement précis du disque, en dehors du dossier où vous extrayez.");
            break;
        case Finding::DriveLetter:
            out << tr("Ce fichier vise un autre disque, en dehors du dossier où vous extrayez.");
            break;
        case Finding::NetworkPath:
            out << tr("Ce fichier vise un ordinateur du réseau, en dehors du dossier où vous extrayez.");
            break;
        case Finding::Link:
            out << tr("C'est un lien vers un autre emplacement. ZipWonder ne crée pas de liens : il sera ignoré.");
            break;
        case Finding::SpecialFile:
            out << tr("C'est un fichier spécial du système. Il ne sera pas créé.");
            break;
        case Finding::NameTooLong:
            out << tr("Une partie de ce nom dépasse 255 caractères : le fichier sera ignoré.");
            break;
        case Finding::EmptyName:
            out << tr("Ce nom ne désigne aucun fichier : il sera ignoré.");
            break;
        case Finding::AlternateStream:
            out << tr("Ce nom contient « : » et vise une partie cachée d'un fichier Windows. Par sécurité, il sera ignoré.");
            break;
        case Finding::ReservedName:
            out << tr("Ce nom est réservé par Windows. Le fichier sera enregistré sous le nom « %1 ».").arg(finalName);
            break;
        case Finding::BackslashInName:
        case Finding::ForbiddenCharacter:
        case Finding::ControlCharacter:
        case Finding::TrailingDotOrSpace:
            out << tr("Ce nom contient un caractère refusé par Windows. Le fichier sera enregistré sous le nom « %1 ».")
                       .arg(finalName);
            break;
        }
    }
    if (p.entry.encrypted)
        out << tr("Ce fichier est protégé par un mot de passe. Cette version ne sait pas encore l'ouvrir.");
    out.removeDuplicates();
    return out;
}

QString Texts::kindName(zw::EntryType type)
{
    switch (type) {
    case zw::EntryType::File:
        return tr("Fichier");
    case zw::EntryType::Directory:
        return tr("Dossier");
    case zw::EntryType::Symlink:
        return tr("Lien symbolique");
    case zw::EntryType::Hardlink:
        return tr("Lien physique");
    case zw::EntryType::Special:
        return tr("Fichier spécial");
    }
    return {};
}

} // namespace zw::ui
