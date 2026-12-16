// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Écrivain TAR : en-têtes ustar, complétés par un en-tête pax (UTF-8) quand le nom est long,
// non ASCII, ou que la taille dépasse ce que l'octal peut contenir.
#include "tar_format.h"

#include <QFile>

#include <cstring>
#include <ctime>

namespace zw::formats {

namespace {

constexpr qint64 kBlock = 512;
constexpr qint64 kRecord = 20 * kBlock;  // taille d'enregistrement traditionnelle (10 240 octets)

void putOctal(char *field, int length, qint64 value)
{
    // length - 1 chiffres octaux puis un octet nul.
    const QByteArray digits = QByteArray::number(value, 8).rightJustified(length - 1, '0');
    std::memcpy(field, digits.constData(), static_cast<size_t>(length - 1));
    field[length - 1] = '\0';
}

bool fitsOctal(qint64 value, int length)
{
    return value >= 0 && QByteArray::number(value, 8).size() <= length - 1;
}

bool isAscii(const QByteArray &bytes)
{
    for (const char c : bytes)
        if (static_cast<unsigned char>(c) >= 0x80)
            return false;
    return true;
}

QByteArray paxRecord(const QByteArray &key, const QByteArray &value)
{
    // La longueur inclut ses propres chiffres : on ajuste jusqu'à stabilité.
    const qsizetype base = key.size() + value.size() + 3;  // espace, « = », saut de ligne
    qsizetype len = base + 1;
    while (QByteArray::number(len).size() + base != len)
        len = QByteArray::number(len).size() + base;
    return QByteArray::number(len) + ' ' + key + '=' + value + '\n';
}

class TarWriter final : public ArchiveWriter
{
public:
    explicit TarWriter(std::optional<zw::compression::Codec> codec)
        : m_codec(codec)
    {
    }
    ~TarWriter() override { abort(); }

    zw::Status open(const QString &path) override
    {
        m_file.setFileName(path);
        if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Impossible de créer l'archive."));
        if (m_codec) {
            m_encoder = std::make_unique<zw::compression::CompressionDevice>(*m_codec, &m_file);
            m_encoder->setLevel(m_level == 0 ? 1 : m_level);
            if (!m_encoder->open(QIODevice::WriteOnly))
                return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Compression impossible."));
            m_out = m_encoder.get();
        } else {
            m_out = &m_file;
        }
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
        const QByteArray link = isLink ? entry.linkTarget.toUtf8() : QByteArray();
        const qint64 size = (isDir || isLink) ? 0 : std::max<qint64>(entry.size, 0);
        const qint64 mtime = entry.modified.isValid() ? entry.modified.toSecsSinceEpoch()
                                                      : static_cast<qint64>(std::time(nullptr));

        QByteArray pax;
        if (name.size() > 100 || !isAscii(name))
            pax += paxRecord("path", name);
        if (link.size() > 100 || !isAscii(link))
            pax += paxRecord("linkpath", link);
        if (!fitsOctal(size, 12))
            pax += paxRecord("size", QByteArray::number(size));
        if (!pax.isEmpty()) {
            if (zw::Status s = writeHeader("PaxHeaders/" + asciiFallback(name).right(80), pax.size(), mtime, 'x', {});
                !s)
                return s;
            if (zw::Status s = writeRaw(pax.constData(), pax.size()); !s)
                return s;
            if (zw::Status s = pad(pax.size()); !s)
                return s;
        }

        const char type = isDir ? '5' : (isLink ? '2' : '0');
        if (zw::Status s = writeHeader(asciiFallback(name), size, mtime, type, asciiFallback(link)); !s)
            return s;
        if (isDir || isLink)
            return zw::Status::ok();

        QByteArray buffer(64 * 1024, Qt::Uninitialized);
        qint64 remaining = size;
        while (remaining > 0) {
            if (!token.checkpoint())
                return zw::Status::error(zw::ErrorCode::Cancelled, QStringLiteral("Opération annulée."));
            const qint64 n = data ? data->read(buffer.data(), std::min<qint64>(remaining, buffer.size())) : -1;
            if (n <= 0)
                return zw::Status::error(zw::ErrorCode::IoError,
                                         QStringLiteral("« %1 » a changé pendant la compression.").arg(entry.name));
            if (zw::Status s = writeRaw(buffer.constData(), n); !s)
                return s;
            remaining -= n;
            if (onBytes)
                onBytes(n);
        }
        return pad(size);
    }

    zw::Status finish() override
    {
        if (!m_out)
            return zw::Status::error(zw::ErrorCode::InvalidArgument, QStringLiteral("Archive non ouverte."));
        const QByteArray zeros(2 * kBlock, '\0');
        if (zw::Status s = writeRaw(zeros.constData(), zeros.size()); !s)
            return s;
        const qint64 tail = (kRecord - m_written % kRecord) % kRecord;
        if (tail > 0) {
            const QByteArray fill(tail, '\0');
            if (zw::Status s = writeRaw(fill.constData(), fill.size()); !s)
                return s;
        }
        zw::Status status = zw::Status::ok();
        if (m_encoder) {
            m_encoder->close();
            status = m_encoder->status();
            m_encoder.reset();
        }
        m_out = nullptr;
        if (!m_file.flush() && status.isOk())
            status = zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Écriture impossible."));
        m_file.close();
        return status;
    }

    void abort() override
    {
        m_encoder.reset();
        m_out = nullptr;
        if (m_file.isOpen())
            m_file.close();
    }

private:
    static QByteArray asciiFallback(const QByteArray &bytes)
    {
        QByteArray out = bytes.left(100);
        for (char &c : out)
            if (static_cast<unsigned char>(c) >= 0x80)
                c = '_';
        return out;
    }

    zw::Status writeHeader(const QByteArray &name, qint64 size, qint64 mtime, char type, const QByteArray &link)
    {
        char h[kBlock];
        std::memset(h, 0, sizeof h);
        std::memcpy(h, name.constData(), static_cast<size_t>(std::min<qsizetype>(name.size(), 100)));
        putOctal(h + 100, 8, type == '5' ? 0755 : 0644);
        putOctal(h + 108, 8, 0);
        putOctal(h + 116, 8, 0);
        putOctal(h + 124, 12, fitsOctal(size, 12) ? size : 0);
        putOctal(h + 136, 12, fitsOctal(mtime, 12) ? mtime : 0);
        h[156] = type;
        std::memcpy(h + 157, link.constData(), static_cast<size_t>(std::min<qsizetype>(link.size(), 100)));
        std::memcpy(h + 257, "ustar\0" "00", 8);
        std::memset(h + 148, ' ', 8);
        unsigned sum = 0;
        for (const char c : h)
            sum += static_cast<unsigned char>(c);
        const QByteArray chk = QByteArray::number(sum, 8).rightJustified(6, '0');
        std::memcpy(h + 148, chk.constData(), 6);
        h[154] = '\0';
        h[155] = ' ';
        return writeRaw(h, kBlock);
    }

    zw::Status pad(qint64 size)
    {
        const qint64 n = (kBlock - size % kBlock) % kBlock;
        if (n == 0)
            return zw::Status::ok();
        const QByteArray zeros(n, '\0');
        return writeRaw(zeros.constData(), n);
    }

    zw::Status writeRaw(const char *data, qint64 n)
    {
        if (m_out->write(data, n) != n)
            return m_encoder && !m_encoder->status()
                       ? m_encoder->status()
                       : zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Écriture impossible."));
        m_written += n;
        return zw::Status::ok();
    }

    std::optional<zw::compression::Codec> m_codec;
    QFile m_file;
    std::unique_ptr<zw::compression::CompressionDevice> m_encoder;
    QIODevice *m_out = nullptr;
    qint64 m_written = 0;
};

} // namespace

std::unique_ptr<ArchiveWriter> makeTarWriter(std::optional<zw::compression::Codec> codec)
{
    return std::make_unique<TarWriter>(codec);
}

} // namespace zw::formats
