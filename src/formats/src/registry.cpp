// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/formats/registry.h"

#include "tar_format.h"
#include "zip_format.h"
#include "zw/compression/compression_device.h"

#include <QFile>

namespace zw::formats {

namespace {

constexpr Capabilities kFull = Capability::List | Capability::Extract | Capability::Test
                               | Capability::Create | Capability::PreserveTimes;

QList<FormatInfo> buildFormats()
{
    const QString later = QStringLiteral(
        "Ce format n'est pas encore pris en charge par cette version de ZipWonder.");
    return {
        {FormatId::Zip, QStringLiteral("zip"), QStringLiteral("ZIP"), {QStringLiteral("zip")}, kFull, true, {}},
        {FormatId::Tar, QStringLiteral("tar"), QStringLiteral("TAR"), {QStringLiteral("tar")}, kFull, false, {}},
        {FormatId::TarGzip, QStringLiteral("tar.gz"), QStringLiteral("TAR + gzip"),
         {QStringLiteral("tar.gz"), QStringLiteral("tgz")}, kFull, false, {}},
        {FormatId::TarBzip2, QStringLiteral("tar.bz2"), QStringLiteral("TAR + bzip2"),
         {QStringLiteral("tar.bz2"), QStringLiteral("tbz2")}, kFull, false, {}},
        {FormatId::SevenZip, QStringLiteral("7z"), QStringLiteral("7z"), {QStringLiteral("7z")}, {}, false, later},
        {FormatId::Xz, QStringLiteral("xz"), QStringLiteral("xz"), {QStringLiteral("xz"), QStringLiteral("txz")}, {},
         false, later},
        {FormatId::Rar, QStringLiteral("rar"), QStringLiteral("RAR"), {QStringLiteral("rar")}, {}, false, later},
        {FormatId::Gzip, QStringLiteral("gz"), QStringLiteral("gzip"), {QStringLiteral("gz")}, {}, false,
         QStringLiteral("Seules les archives TAR compressées en gzip (.tar.gz) sont prises en charge pour l'instant.")},
        {FormatId::Bzip2, QStringLiteral("bz2"), QStringLiteral("bzip2"), {QStringLiteral("bz2")}, {}, false,
         QStringLiteral("Seules les archives TAR compressées en bzip2 (.tar.bz2) sont prises en charge pour l'instant.")},
    };
}

const FormatInfo &unknownInfo()
{
    static const FormatInfo info{FormatId::Unknown, QStringLiteral("unknown"), QStringLiteral("Inconnu"), {}, {},
                                 false, QStringLiteral("Ce fichier n'est pas une archive reconnue.")};
    return info;
}

// Un en-tête TAR valide : signature « ustar » ou somme de contrôle correcte (anciens TAR).
bool looksLikeTar(const QByteArray &block)
{
    if (block.size() < 512)
        return false;
    if (block.mid(257, 5) == "ustar")
        return true;
    const QByteArray field = block.mid(148, 8);
    bool ok = false;
    const qint64 stored = QString::fromLatin1(field).trimmed().remove(QChar(0)).toLongLong(&ok, 8);
    if (!ok || block.at(0) == 0)
        return false;
    qint64 sum = 0;
    for (int i = 0; i < 512; ++i)
        sum += (i >= 148 && i < 156) ? 32 : static_cast<unsigned char>(block.at(i));
    return sum == stored;
}

QByteArray decompressedHead(const QString &path, zw::compression::Codec codec)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    zw::compression::CompressionDevice dev(codec, &file);
    if (!dev.open(QIODevice::ReadOnly))
        return {};
    QByteArray head(512, 0);
    qint64 got = 0;
    while (got < 512) {
        const qint64 n = dev.read(head.data() + got, 512 - got);
        if (n <= 0)
            break;
        got += n;
    }
    head.truncate(static_cast<int>(got));
    return head;
}

} // namespace

const QList<FormatInfo> &FormatRegistry::all()
{
    static const QList<FormatInfo> formats = buildFormats();
    return formats;
}

const FormatInfo &FormatRegistry::info(FormatId id)
{
    for (const FormatInfo &f : all())
        if (f.id == id)
            return f;
    return unknownInfo();
}

const FormatInfo *FormatRegistry::findByKey(const QString &key)
{
    for (const FormatInfo &f : all())
        if (f.key == key)
            return &f;
    return nullptr;
}

FormatId FormatRegistry::detect(const QString &path, zw::Status *status)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (status)
            *status = zw::Status::error(file.exists() ? zw::ErrorCode::IoError : zw::ErrorCode::NotFound,
                                        QStringLiteral("Impossible d'ouvrir le fichier."));
        return FormatId::Unknown;
    }
    const QByteArray head = file.read(512);
    file.close();
    if (status)
        *status = zw::Status::ok();

    if (head.startsWith("PK\x03\x04") || head.startsWith("PK\x05\x06") || head.startsWith("PK\x07\x08"))
        return FormatId::Zip;
    if (head.startsWith(QByteArray::fromHex("377abcaf271c")))
        return FormatId::SevenZip;
    if (head.startsWith(QByteArray::fromHex("fd377a585a00")))
        return FormatId::Xz;
    if (head.startsWith("Rar!\x1a\x07"))
        return FormatId::Rar;
    if (head.startsWith("\x1f\x8b"))
        return looksLikeTar(decompressedHead(path, zw::compression::Codec::Gzip)) ? FormatId::TarGzip
                                                                                  : FormatId::Gzip;
    if (head.startsWith("BZh"))
        return looksLikeTar(decompressedHead(path, zw::compression::Codec::Bzip2)) ? FormatId::TarBzip2
                                                                                   : FormatId::Bzip2;
    if (looksLikeTar(head))
        return FormatId::Tar;
    if (status)
        *status = zw::Status::error(zw::ErrorCode::UnsupportedFormat, unknownInfo().unsupportedReason);
    return FormatId::Unknown;
}

std::unique_ptr<ArchiveReader> FormatRegistry::createReader(FormatId id)
{
    if (!info(id).can(Capability::List))
        return nullptr;
    switch (id) {
    case FormatId::Zip:
        return makeZipReader();
    case FormatId::Tar:
        return makeTarReader(std::nullopt);
    case FormatId::TarGzip:
        return makeTarReader(zw::compression::Codec::Gzip);
    case FormatId::TarBzip2:
        return makeTarReader(zw::compression::Codec::Bzip2);
    default:
        return nullptr;
    }
}

std::unique_ptr<ArchiveWriter> FormatRegistry::createWriter(FormatId id)
{
    if (!info(id).can(Capability::Create))
        return nullptr;
    switch (id) {
    case FormatId::Zip:
        return makeZipWriter();
    case FormatId::Tar:
        return makeTarWriter(std::nullopt);
    case FormatId::TarGzip:
        return makeTarWriter(zw::compression::Codec::Gzip);
    case FormatId::TarBzip2:
        return makeTarWriter(zw::compression::Codec::Bzip2);
    default:
        return nullptr;
    }
}

} // namespace zw::formats
