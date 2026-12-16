// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zip_format.h"

#include <QStringDecoder>

#include <mz.h>
#include <mz_strm.h>
#include <mz_zip.h>
#include <mz_zip_rw.h>

#include <array>

namespace zw::formats {

namespace {

// Moitié haute de la page de code IBM 437 (octets 0x80 à 0xFF), générée depuis la table publique.
constexpr std::array<char16_t, 128> kCp437High = {0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7, 0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5, 0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9, 0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x20A7, 0x0192, 0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA, 0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB, 0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556, 0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510, 0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F, 0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567, 0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B, 0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580, 0x03B1, 0x00DF, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4, 0x03A6, 0x0398, 0x03A9, 0x03B4, 0x221E, 0x03C6, 0x03B5, 0x2229, 0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248, 0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0};

zw::Status zipError(int32_t err, const QString &what)
{
    switch (err) {
    case MZ_CRC_ERROR:
        return zw::Status::error(zw::ErrorCode::ChecksumMismatch,
                                 QStringLiteral("%1 : le contenu ne correspond pas à sa somme de contrôle.").arg(what));
    case MZ_PASSWORD_ERROR:
        return zw::Status::error(zw::ErrorCode::Encrypted, QStringLiteral("%1 : contenu chiffré.").arg(what));
    case MZ_SUPPORT_ERROR:
        return zw::Status::error(zw::ErrorCode::UnsupportedFormat,
                                 QStringLiteral("%1 : méthode de compression non prise en charge.").arg(what));
    case MZ_OPEN_ERROR:
    case MZ_READ_ERROR:
        return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("%1 : lecture impossible.").arg(what));
    default:
        return zw::Status::error(zw::ErrorCode::CorruptArchive,
                                 QStringLiteral("%1 : archive ZIP abîmée (code %2).").arg(what).arg(err));
    }
}

class ZipReader final : public ArchiveReader
{
public:
    ~ZipReader() override
    {
        if (m_handle) {
            mz_zip_reader_close(m_handle);
            mz_zip_reader_delete(&m_handle);
        }
    }

    zw::Status open(const QString &path) override
    {
        m_handle = mz_zip_reader_create();
        // Pas de reconstruction silencieuse d'un sommaire perdu : une archive abîmée est signalée.
        mz_zip_reader_set_recover(m_handle, 0);
        const int32_t err = mz_zip_reader_open_file(m_handle, path.toUtf8().constData());
        if (err != MZ_OK)
            return zipError(err, QStringLiteral("Ouverture de l'archive"));
        return zw::Status::ok();
    }

    zw::Status next(zw::ArchiveEntry &entry, bool &atEnd) override
    {
        const int32_t err = m_first ? mz_zip_reader_goto_first_entry(m_handle)
                                    : mz_zip_reader_goto_next_entry(m_handle);
        m_first = false;
        atEnd = false;
        if (err == MZ_END_OF_LIST) {
            atEnd = true;
            return zw::Status::ok();
        }
        if (err != MZ_OK)
            return zipError(err, QStringLiteral("Lecture du sommaire"));
        mz_zip_file *info = nullptr;
        if (mz_zip_reader_entry_get_info(m_handle, &info) != MZ_OK || !info)
            return zipError(MZ_FORMAT_ERROR, QStringLiteral("Lecture d'une entrée"));

        entry = {};
        const QByteArray raw(info->filename, info->filename_size);
        entry.name = decodeZipName(raw, (info->flag & MZ_ZIP_FLAG_UTF8) != 0);
        entry.size = info->uncompressed_size;
        entry.compressedSize = info->compressed_size;
        if (info->modified_date > 0)
            entry.modified = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(info->modified_date));
        entry.encrypted = (info->flag & MZ_ZIP_FLAG_ENCRYPTED) != 0;
        if (mz_zip_reader_entry_is_dir(m_handle) == MZ_OK) {
            entry.type = zw::EntryType::Directory;
            entry.size = 0;
        } else if (mz_zip_attrib_is_symlink(info->external_fa, info->version_madeby) == MZ_OK) {
            entry.type = zw::EntryType::Symlink;
            if (info->linkname && *info->linkname)
                entry.linkTarget = QString::fromUtf8(info->linkname);
        }
        m_encrypted = entry.encrypted;
        m_name = entry.name;
        return zw::Status::ok();
    }

    zw::Status readData(QIODevice &sink, const zw::CancellationToken &token, const ByteCallback &onBytes) override
    {
        if (m_encrypted)
            return zw::Status::error(zw::ErrorCode::Encrypted,
                                     QStringLiteral("« %1 » est chiffré : les archives chiffrées ne sont pas encore "
                                                    "prises en charge.").arg(m_name));
        int32_t err = mz_zip_reader_entry_open(m_handle);
        if (err != MZ_OK)
            return zipError(err, m_name);
        QByteArray buffer(64 * 1024, Qt::Uninitialized);
        for (;;) {
            if (!token.checkpoint()) {
                mz_zip_reader_entry_close(m_handle);
                return zw::Status::error(zw::ErrorCode::Cancelled, QStringLiteral("Opération annulée."));
            }
            const int32_t n = mz_zip_reader_entry_read(m_handle, buffer.data(), static_cast<int32_t>(buffer.size()));
            if (n < 0) {
                mz_zip_reader_entry_close(m_handle);
                return zipError(n, m_name);
            }
            if (n == 0)
                break;
            if (sink.write(buffer.constData(), n) != n) {
                mz_zip_reader_entry_close(m_handle);
                return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Écriture impossible."));
            }
            if (onBytes)
                onBytes(n);
        }
        err = mz_zip_reader_entry_close(m_handle);
        if (err != MZ_OK)
            return zipError(err, m_name);
        return zw::Status::ok();
    }

    zw::Status skipData() override { return zw::Status::ok(); }  // accès direct : rien à consommer

private:
    void *m_handle = nullptr;
    bool m_first = true;
    bool m_encrypted = false;
    QString m_name;
};

} // namespace

QString decodeZipName(const QByteArray &raw, bool utf8Flag)
{
    QStringDecoder utf8(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    const QString asUtf8 = utf8.decode(raw);
    if (utf8Flag || !utf8.hasError())
        return asUtf8;
    QString out;
    out.reserve(raw.size());
    for (const char c : raw) {
        const auto b = static_cast<unsigned char>(c);
        out.append(QChar(b < 0x80 ? static_cast<char16_t>(b) : kCp437High[b - 0x80]));
    }
    return out;
}

std::unique_ptr<ArchiveReader> makeZipReader()
{
    return std::make_unique<ZipReader>();
}

} // namespace zw::formats
