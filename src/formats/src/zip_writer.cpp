// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zip_format.h"

#include <mz.h>
#include <mz_os.h>
#include <mz_strm.h>
#include <mz_zip.h>
#include <mz_zip_rw.h>

#include <ctime>

namespace zw::formats {

namespace {

class ZipWriter final : public ArchiveWriter
{
public:
    ~ZipWriter() override { abort(); }

    zw::Status open(const QString &path) override
    {
        m_handle = mz_zip_writer_create();
        mz_zip_writer_set_compress_method(m_handle, m_level == 0 ? MZ_COMPRESS_METHOD_STORE
                                                                 : MZ_COMPRESS_METHOD_DEFLATE);
        mz_zip_writer_set_compress_level(m_handle, static_cast<int16_t>(m_level));
        if (mz_zip_writer_open_file(m_handle, path.toUtf8().constData(), 0, 0) != MZ_OK)
            return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Impossible de créer l'archive."));
        return zw::Status::ok();
    }

    zw::Status addEntry(const zw::ArchiveEntry &entry, QIODevice *data, const zw::CancellationToken &token,
                        const ByteCallback &onBytes) override
    {
        const bool isDir = entry.type == zw::EntryType::Directory;
        const bool isLink = entry.type == zw::EntryType::Symlink;
        QByteArray name = entry.name.toUtf8();
        if (isDir && !name.endsWith('/'))
            name.append('/');

        mz_zip_file info = {};
        info.filename = name.constData();
        info.filename_size = static_cast<uint16_t>(name.size());
        info.flag = MZ_ZIP_FLAG_UTF8;
        info.modified_date = entry.modified.isValid() ? static_cast<time_t>(entry.modified.toSecsSinceEpoch())
                                                      : std::time(nullptr);
        info.uncompressed_size = isDir ? 0 : (isLink ? entry.linkTarget.toUtf8().size() : entry.size);
        info.compression_method = (isDir || isLink || m_level == 0) ? MZ_COMPRESS_METHOD_STORE
                                                                    : MZ_COMPRESS_METHOD_DEFLATE;
        if (isLink) {
            // Lien symbolique au sens Unix : mode 0120777 dans les attributs externes.
            info.version_madeby = static_cast<uint16_t>((MZ_HOST_SYSTEM_UNIX << 8) | MZ_VERSION_MADEBY_ZIP_VERSION);
            info.external_fa = 0120777u << 16;
        } else {
            info.version_madeby = static_cast<uint16_t>((MZ_HOST_SYSTEM_MSDOS << 8) | MZ_VERSION_MADEBY_ZIP_VERSION);
            info.external_fa = isDir ? 0x10u : 0x20u;  // attributs DOS : dossier ou archive
        }

        if (mz_zip_writer_entry_open(m_handle, &info) != MZ_OK)
            return zw::Status::error(zw::ErrorCode::IoError,
                                     QStringLiteral("Impossible d'ajouter « %1 ».").arg(entry.name));
        zw::Status status = zw::Status::ok();
        if (isLink) {
            const QByteArray target = entry.linkTarget.toUtf8();
            if (mz_zip_writer_entry_write(m_handle, target.constData(), static_cast<int32_t>(target.size()))
                != target.size())
                status = zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Écriture impossible."));
        } else if (!isDir && data) {
            status = copyData(entry, *data, token, onBytes);
        }
        if (mz_zip_writer_entry_close(m_handle) != MZ_OK && status.isOk())
            status = zw::Status::error(zw::ErrorCode::IoError,
                                       QStringLiteral("Impossible de terminer « %1 ».").arg(entry.name));
        return status;
    }

    zw::Status finish() override
    {
        if (!m_handle)
            return zw::Status::error(zw::ErrorCode::InvalidArgument, QStringLiteral("Archive non ouverte."));
        const int32_t err = mz_zip_writer_close(m_handle);
        mz_zip_writer_delete(&m_handle);
        m_handle = nullptr;
        if (err != MZ_OK)
            return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Impossible de terminer l'archive."));
        return zw::Status::ok();
    }

    void abort() override
    {
        if (m_handle) {
            mz_zip_writer_close(m_handle);
            mz_zip_writer_delete(&m_handle);
            m_handle = nullptr;
        }
    }

private:
    zw::Status copyData(const zw::ArchiveEntry &entry, QIODevice &data, const zw::CancellationToken &token,
                        const ByteCallback &onBytes)
    {
        QByteArray buffer(64 * 1024, Qt::Uninitialized);
        qint64 total = 0;
        for (;;) {
            if (!token.checkpoint())
                return zw::Status::error(zw::ErrorCode::Cancelled, QStringLiteral("Opération annulée."));
            const qint64 n = data.read(buffer.data(), buffer.size());
            if (n < 0)
                return zw::Status::error(zw::ErrorCode::IoError,
                                         QStringLiteral("Lecture de « %1 » impossible.").arg(entry.name));
            if (n == 0)
                break;
            if (mz_zip_writer_entry_write(m_handle, buffer.constData(), static_cast<int32_t>(n)) != n)
                return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Écriture impossible."));
            total += n;
            if (onBytes)
                onBytes(n);
        }
        if (entry.size >= 0 && total != entry.size)
            return zw::Status::error(zw::ErrorCode::IoError,
                                     QStringLiteral("« %1 » a changé pendant la compression.").arg(entry.name));
        return zw::Status::ok();
    }

    void *m_handle = nullptr;
};

} // namespace

std::unique_ptr<ArchiveWriter> makeZipWriter()
{
    return std::make_unique<ZipWriter>();
}

} // namespace zw::formats
