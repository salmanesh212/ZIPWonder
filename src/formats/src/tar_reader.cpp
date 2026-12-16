// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Lecteur TAR écrit par ZipWonder d'après la norme publique POSIX.1 (formats ustar et pax),
// avec les noms longs GNU (types « L » et « K »). Chaque en-tête est vérifié par sa somme de contrôle.
#include "tar_format.h"

#include <QFile>
#include <QHash>
#include <QStringDecoder>
#include <QTimeZone>

#include <cstring>

namespace zw::formats {

namespace {

constexpr qint64 kBlock = 512;
constexpr qint64 kMaxMetaSize = 1024 * 1024;  // en-têtes pax et noms GNU : 1 Mio au plus

zw::Status corrupt(const QString &why)
{
    return zw::Status::error(zw::ErrorCode::CorruptArchive, QStringLiteral("Archive TAR abîmée : %1.").arg(why));
}

QString decodeName(QByteArray bytes)
{
    const qsizetype nul = bytes.indexOf('\0');
    if (nul >= 0)
        bytes.truncate(nul);
    QStringDecoder utf8(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    const QString s = utf8.decode(bytes);
    return utf8.hasError() ? QString::fromLatin1(bytes) : s;
}

// Champ numérique : octal (texte) ou, si le premier octet a son bit haut, binaire « base 256 ».
bool parseNumber(const char *field, int length, qint64 &out)
{
    const auto *f = reinterpret_cast<const unsigned char *>(field);
    if (f[0] & 0x80) {
        if (f[0] == 0xFF)
            return false;  // valeur négative
        quint64 v = f[0] & 0x7F;
        for (int i = 1; i < length; ++i) {
            if (v > (quint64(1) << 55))
                return false;
            v = (v << 8) | f[i];
        }
        out = static_cast<qint64>(v);
        return true;
    }
    int i = 0;
    while (i < length && (f[i] == ' ' || f[i] == 0))
        ++i;
    quint64 v = 0;
    bool any = false;
    for (; i < length && f[i] >= '0' && f[i] <= '7'; ++i) {
        if (v > (quint64(1) << 60))
            return false;
        v = v * 8 + (f[i] - '0');
        any = true;
    }
    for (; i < length; ++i)
        if (f[i] != ' ' && f[i] != 0)
            return false;
    out = any ? static_cast<qint64>(v) : 0;
    return true;
}

bool checksumOk(const char *block)
{
    qint64 stored = 0;
    if (!parseNumber(block + 148, 8, stored))
        return false;
    qint64 unsignedSum = 0;
    qint64 signedSum = 0;
    for (int i = 0; i < kBlock; ++i) {
        const bool inField = i >= 148 && i < 156;
        unsignedSum += inField ? 32 : static_cast<unsigned char>(block[i]);
        signedSum += inField ? 32 : static_cast<signed char>(block[i]);
    }
    return stored == unsignedSum || stored == signedSum;
}

// Enregistrements pax : « <longueur> <clé>=<valeur>\n », la longueur comptant tout l'enregistrement.
bool parsePax(const QByteArray &data, QHash<QString, QByteArray> &out)
{
    qsizetype pos = 0;
    while (pos < data.size()) {
        if (data.at(pos) == '\0')
            break;  // remplissage final toléré
        const qsizetype space = data.indexOf(' ', pos);
        if (space < 0)
            return false;
        bool ok = false;
        const qint64 len = data.mid(pos, space - pos).toLongLong(&ok);
        if (!ok || len <= space - pos + 1 || pos + len > data.size() || data.at(pos + len - 1) != '\n')
            return false;
        const QByteArray record = data.mid(space + 1, len - (space - pos) - 2);
        const qsizetype eq = record.indexOf('=');
        if (eq <= 0)
            return false;
        out.insert(QString::fromUtf8(record.left(eq)), record.mid(eq + 1));
        pos += len;
    }
    return true;
}

class TarReader final : public ArchiveReader
{
public:
    explicit TarReader(std::optional<zw::compression::Codec> codec)
        : m_codec(codec)
    {
    }

    zw::Status open(const QString &path) override
    {
        m_file.setFileName(path);
        if (!m_file.open(QIODevice::ReadOnly))
            return zw::Status::error(m_file.exists() ? zw::ErrorCode::IoError : zw::ErrorCode::NotFound,
                                     QStringLiteral("Impossible d'ouvrir l'archive."));
        if (m_codec) {
            m_decoder = std::make_unique<zw::compression::CompressionDevice>(*m_codec, &m_file);
            if (!m_decoder->open(QIODevice::ReadOnly))
                return corrupt(QStringLiteral("flux compressé illisible"));
            m_in = m_decoder.get();
        } else {
            m_in = &m_file;
        }
        return zw::Status::ok();
    }

    zw::Status next(zw::ArchiveEntry &entry, bool &atEnd) override
    {
        atEnd = false;
        if (m_ended) {
            atEnd = true;
            return zw::Status::ok();
        }
        if (zw::Status s = discard(m_remaining + m_padding); !s)
            return s;
        m_remaining = m_padding = 0;

        QHash<QString, QByteArray> pax;
        QByteArray gnuName;
        QByteArray gnuLink;
        for (;;) {
            char block[kBlock];
            bool cleanEof = false;
            if (zw::Status s = readExact(block, kBlock, &cleanEof); !s)
                return s;
            if (cleanEof || isZero(block)) {
                // Fin d'archive : deux blocs nuls (on tolère un seul, ou une fin de fichier propre).
                m_ended = true;
                atEnd = true;
                return drainCompressedTail();
            }
            if (!checksumOk(block))
                return corrupt(QStringLiteral("somme de contrôle d'un en-tête incorrecte"));
            qint64 size = 0;
            if (!parseNumber(block + 124, 12, size))
                return corrupt(QStringLiteral("taille illisible"));
            const char type = block[156];

            if (type == 'x' || type == 'g' || type == 'L' || type == 'K') {
                if (size > kMaxMetaSize)
                    return corrupt(QStringLiteral("en-tête étendu anormalement grand"));
                QByteArray data(size, Qt::Uninitialized);
                if (zw::Status s = readExact(data.data(), size); !s)
                    return s;
                if (zw::Status s = discard(paddingFor(size)); !s)
                    return s;
                if (type == 'L') {
                    gnuName = data;
                } else if (type == 'K') {
                    gnuLink = data;
                } else {
                    QHash<QString, QByteArray> records;
                    if (!parsePax(data, records))
                        return corrupt(QStringLiteral("en-tête pax invalide"));
                    auto &target = type == 'g' ? m_global : pax;
                    for (auto it = records.cbegin(); it != records.cend(); ++it)
                        target.insert(it.key(), it.value());
                }
                continue;
            }
            return buildEntry(block, size, pax, gnuName, gnuLink, entry);
        }
    }

    zw::Status readData(QIODevice &sink, const zw::CancellationToken &token, const ByteCallback &onBytes) override
    {
        QByteArray buffer(64 * 1024, Qt::Uninitialized);
        while (m_remaining > 0) {
            if (!token.checkpoint())
                return zw::Status::error(zw::ErrorCode::Cancelled, QStringLiteral("Opération annulée."));
            const qint64 chunk = std::min<qint64>(m_remaining, buffer.size());
            if (zw::Status s = readExact(buffer.data(), chunk); !s)
                return s;
            if (sink.write(buffer.constData(), chunk) != chunk)
                return zw::Status::error(zw::ErrorCode::IoError, QStringLiteral("Écriture impossible."));
            m_remaining -= chunk;
            if (onBytes)
                onBytes(chunk);
        }
        const zw::Status s = discard(m_padding);
        m_padding = 0;
        return s;
    }

    zw::Status skipData() override
    {
        const zw::Status s = discard(m_remaining + m_padding);
        m_remaining = m_padding = 0;
        return s;
    }

private:
    static bool isZero(const char *block)
    {
        for (int i = 0; i < kBlock; ++i)
            if (block[i] != 0)
                return false;
        return true;
    }

    // Lit le reste d'un flux compressé : sa somme de contrôle (CRC) se trouve tout à la fin et couvre
    // tout le flux. Sans cette lecture, un flux abîmé après le marqueur de fin passerait inaperçu.
    zw::Status drainCompressedTail()
    {
        if (!m_decoder)
            return zw::Status::ok();
        char buffer[16 * 1024];
        for (;;) {
            const qint64 n = m_in->read(buffer, sizeof buffer);
            if (n == 0)
                break;
            if (n < 0)
                return !m_decoder->status() ? m_decoder->status() : corrupt(QStringLiteral("flux compressé illisible"));
        }
        return m_decoder->status();
    }

    static qint64 paddingFor(qint64 size) { return (kBlock - size % kBlock) % kBlock; }

    zw::Status buildEntry(const char *block, qint64 headerSize, const QHash<QString, QByteArray> &pax,
                          const QByteArray &gnuName, const QByteArray &gnuLink, zw::ArchiveEntry &entry)
    {
        const auto value = [&](const QString &key) -> std::optional<QByteArray> {
            if (pax.contains(key))
                return pax.value(key);
            if (m_global.contains(key))
                return m_global.value(key);
            return std::nullopt;
        };

        entry = {};
        if (const auto p = value(QStringLiteral("path"))) {
            entry.name = QString::fromUtf8(*p);
        } else if (!gnuName.isEmpty()) {
            entry.name = decodeName(gnuName);
        } else {
            QByteArray name(block, 100);
            const bool posixUstar = std::memcmp(block + 257, "ustar\0", 6) == 0;
            if (posixUstar && block[345] != 0) {
                QByteArray prefix(block + 345, 155);
                const qsizetype nul = prefix.indexOf('\0');
                if (nul >= 0)
                    prefix.truncate(nul);
                const qsizetype nameNul = name.indexOf('\0');
                if (nameNul >= 0)
                    name.truncate(nameNul);
                name = prefix + '/' + name;
            }
            entry.name = decodeName(name);
        }

        qint64 size = headerSize;
        if (const auto s = value(QStringLiteral("size"))) {
            bool ok = false;
            size = s->toLongLong(&ok);
            if (!ok || size < 0)
                return corrupt(QStringLiteral("taille pax invalide"));
        }

        qint64 mtime = 0;
        if (const auto m = value(QStringLiteral("mtime"))) {
            bool ok = false;
            const double v = m->toDouble(&ok);
            if (ok)
                mtime = static_cast<qint64>(v);
        } else if (!parseNumber(block + 136, 12, mtime)) {
            return corrupt(QStringLiteral("date illisible"));
        }
        entry.modified = QDateTime::fromSecsSinceEpoch(mtime, QTimeZone::UTC);

        if (const auto l = value(QStringLiteral("linkpath")))
            entry.linkTarget = QString::fromUtf8(*l);
        else if (!gnuLink.isEmpty())
            entry.linkTarget = decodeName(gnuLink);
        else
            entry.linkTarget = decodeName(QByteArray(block + 157, 100));

        switch (block[156]) {
        case '0':
        case '\0':
        case '7':
            entry.type = entry.name.endsWith(QLatin1Char('/')) ? zw::EntryType::Directory : zw::EntryType::File;
            break;
        case '5':
            entry.type = zw::EntryType::Directory;
            break;
        case '1':
            entry.type = zw::EntryType::Hardlink;
            break;
        case '2':
            entry.type = zw::EntryType::Symlink;
            break;
        default:  // périphériques, FIFO, types propres à un fabricant : jamais créés (D12)
            entry.type = zw::EntryType::Special;
            break;
        }
        entry.size = entry.type == zw::EntryType::File ? size : 0;
        m_remaining = size;
        m_padding = paddingFor(size);
        return zw::Status::ok();
    }

    zw::Status readExact(char *dst, qint64 n, bool *cleanEof = nullptr)
    {
        qint64 got = 0;
        while (got < n) {
            const qint64 r = m_in->read(dst + got, n - got);
            if (r < 0)
                return m_decoder && !m_decoder->status() ? m_decoder->status()
                                                         : zw::Status::error(zw::ErrorCode::IoError,
                                                                             QStringLiteral("Lecture impossible."));
            if (r == 0) {
                if (got == 0 && cleanEof) {
                    *cleanEof = true;
                    return zw::Status::ok();
                }
                return corrupt(QStringLiteral("fichier tronqué"));
            }
            got += r;
        }
        return zw::Status::ok();
    }

    zw::Status discard(qint64 n)
    {
        char buffer[16 * 1024];
        while (n > 0) {
            const qint64 chunk = std::min<qint64>(n, sizeof buffer);
            if (zw::Status s = readExact(buffer, chunk); !s)
                return s;
            n -= chunk;
        }
        return zw::Status::ok();
    }

    std::optional<zw::compression::Codec> m_codec;
    QFile m_file;
    std::unique_ptr<zw::compression::CompressionDevice> m_decoder;
    QIODevice *m_in = nullptr;
    QHash<QString, QByteArray> m_global;
    qint64 m_remaining = 0;
    qint64 m_padding = 0;
    bool m_ended = false;
};

} // namespace

std::unique_ptr<ArchiveReader> makeTarReader(std::optional<zw::compression::Codec> codec)
{
    return std::make_unique<TarReader>(codec);
}

} // namespace zw::formats
