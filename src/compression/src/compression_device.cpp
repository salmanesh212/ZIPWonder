// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/compression/compression_device.h"

#include <bzlib.h>
#include <zlib.h>

#include <algorithm>
#include <climits>
#include <vector>

namespace zw::compression {

namespace {
constexpr qint64 kBufferSize = 64 * 1024;
}

struct CompressionDevice::Impl
{
    Codec codec;
    QIODevice *underlying = nullptr;
    int level = 6;
    bool reading = false;
    bool started = false;
    bool streamEnded = false;  // fin du flux compressé atteinte (lecture)
    bool inputEof = false;
    zw::Status status;

    z_stream z{};
    bz_stream bz{};
    std::vector<char> in = std::vector<char>(static_cast<size_t>(kBufferSize));
    std::vector<char> out = std::vector<char>(static_cast<size_t>(kBufferSize));

    void fail(zw::ErrorCode code, const QString &message)
    {
        if (status.isOk())
            status = zw::Status::error(code, message);
    }

    bool initDecoder()
    {
        if (codec == Codec::Gzip) {
            z = {};
            // 15 + 32 : fenêtre maximale et détection automatique de l'en-tête gzip.
            return inflateInit2(&z, 15 + 32) == Z_OK;
        }
        bz = {};
        return BZ2_bzDecompressInit(&bz, 0, 0) == BZ_OK;
    }

    void endDecoder()
    {
        if (codec == Codec::Gzip)
            inflateEnd(&z);
        else
            BZ2_bzDecompressEnd(&bz);
    }

    bool initEncoder()
    {
        if (codec == Codec::Gzip) {
            z = {};
            // 15 + 16 : fenêtre maximale et en-tête gzip.
            return deflateInit2(&z, level, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY) == Z_OK;
        }
        bz = {};
        return BZ2_bzCompressInit(&bz, std::clamp(level, 1, 9), 0, 0) == BZ_OK;
    }

    void endEncoder()
    {
        if (codec == Codec::Gzip)
            deflateEnd(&z);
        else
            BZ2_bzCompressEnd(&bz);
    }

    unsigned availIn() const { return codec == Codec::Gzip ? z.avail_in : bz.avail_in; }

    bool refillInput()
    {
        if (availIn() > 0 || inputEof)
            return true;
        const qint64 n = underlying->read(in.data(), kBufferSize);
        if (n < 0) {
            fail(zw::ErrorCode::IoError, QStringLiteral("lecture impossible"));
            return false;
        }
        if (n == 0) {
            inputEof = true;
            return true;
        }
        if (codec == Codec::Gzip) {
            z.next_in = reinterpret_cast<Bytef *>(in.data());
            z.avail_in = static_cast<uInt>(n);
        } else {
            bz.next_in = in.data();
            bz.avail_in = static_cast<unsigned>(n);
        }
        return true;
    }

    // Décompresse jusqu'à maxSize octets. Retourne -1 en cas d'erreur.
    qint64 decode(char *dst, qint64 maxSize)
    {
        qint64 produced = 0;
        while (produced < maxSize && !streamEnded) {
            if (!refillInput())
                return -1;
            const unsigned chunk = static_cast<unsigned>(std::min<qint64>(maxSize - produced, UINT_MAX));
            if (codec == Codec::Gzip) {
                z.next_out = reinterpret_cast<Bytef *>(dst + produced);
                z.avail_out = chunk;
                const int r = inflate(&z, Z_NO_FLUSH);
                produced += chunk - z.avail_out;
                if (r == Z_STREAM_END) {
                    if (!handleMemberEnd())
                        return -1;
                } else if (r == Z_BUF_ERROR && inputEof && z.avail_in == 0) {
                    fail(zw::ErrorCode::CorruptArchive, QStringLiteral("flux gzip tronqué"));
                    return -1;
                } else if (r != Z_OK && r != Z_BUF_ERROR) {
                    fail(zw::ErrorCode::CorruptArchive, QStringLiteral("données gzip invalides"));
                    return -1;
                }
            } else {
                bz.next_out = dst + produced;
                bz.avail_out = chunk;
                const int r = BZ2_bzDecompress(&bz);
                produced += chunk - bz.avail_out;
                if (r == BZ_STREAM_END) {
                    if (!handleMemberEnd())
                        return -1;
                } else if (r != BZ_OK) {
                    fail(zw::ErrorCode::CorruptArchive, QStringLiteral("données bzip2 invalides"));
                    return -1;
                } else if (inputEof && bz.avail_in == 0 && chunk == bz.avail_out) {
                    fail(zw::ErrorCode::CorruptArchive, QStringLiteral("flux bzip2 tronqué"));
                    return -1;
                }
            }
        }
        return produced;
    }

    // Un fichier gzip ou bzip2 peut contenir plusieurs flux à la suite : on enchaîne.
    bool handleMemberEnd()
    {
        if (!refillInput())
            return false;
        if (availIn() == 0 && inputEof) {
            streamEnded = true;
            return true;
        }
        // Copie des octets restants puis réinitialisation du décodeur pour le flux suivant.
        const unsigned remaining = availIn();
        std::vector<char> rest(remaining);
        std::copy_n(codec == Codec::Gzip ? reinterpret_cast<const char *>(z.next_in) : bz.next_in, remaining,
                    rest.begin());
        endDecoder();
        if (!initDecoder()) {
            fail(zw::ErrorCode::CorruptArchive, QStringLiteral("flux suivant illisible"));
            return false;
        }
        std::copy(rest.begin(), rest.end(), in.begin());
        if (codec == Codec::Gzip) {
            z.next_in = reinterpret_cast<Bytef *>(in.data());
            z.avail_in = remaining;
        } else {
            bz.next_in = in.data();
            bz.avail_in = remaining;
        }
        return true;
    }

    bool flushOut(unsigned produced)
    {
        if (produced == 0)
            return true;
        if (underlying->write(out.data(), produced) != static_cast<qint64>(produced)) {
            fail(zw::ErrorCode::IoError, QStringLiteral("écriture impossible"));
            return false;
        }
        return true;
    }

    bool encode(const char *src, qint64 size, bool finish)
    {
        qint64 offset = 0;
        for (;;) {
            const unsigned chunk = static_cast<unsigned>(std::min<qint64>(size - offset, UINT_MAX));
            int r;
            unsigned produced;
            if (codec == Codec::Gzip) {
                z.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(src + offset));
                z.avail_in = chunk;
                z.next_out = reinterpret_cast<Bytef *>(out.data());
                z.avail_out = static_cast<uInt>(kBufferSize);
                r = deflate(&z, finish ? Z_FINISH : Z_NO_FLUSH);
                offset += chunk - z.avail_in;
                produced = static_cast<unsigned>(kBufferSize) - z.avail_out;
                if (r == Z_STREAM_ERROR) {
                    fail(zw::ErrorCode::IoError, QStringLiteral("compression gzip impossible"));
                    return false;
                }
            } else {
                bz.next_in = const_cast<char *>(src + offset);
                bz.avail_in = chunk;
                bz.next_out = out.data();
                bz.avail_out = static_cast<unsigned>(kBufferSize);
                r = BZ2_bzCompress(&bz, finish ? BZ_FINISH : BZ_RUN);
                offset += chunk - bz.avail_in;
                produced = static_cast<unsigned>(kBufferSize) - bz.avail_out;
                if (r < 0) {
                    fail(zw::ErrorCode::IoError, QStringLiteral("compression bzip2 impossible"));
                    return false;
                }
            }
            if (!flushOut(produced))
                return false;
            const bool inputConsumed = offset >= size;
            if (finish) {
                if (r == Z_STREAM_END || r == BZ_STREAM_END)
                    return true;
            } else if (inputConsumed && produced < static_cast<unsigned>(kBufferSize)) {
                return true;
            }
        }
    }
};

CompressionDevice::CompressionDevice(Codec codec, QIODevice *underlying)
    : d(std::make_unique<Impl>())
{
    d->codec = codec;
    d->underlying = underlying;
}

CompressionDevice::~CompressionDevice()
{
    close();
}

void CompressionDevice::setLevel(int level)
{
    d->level = std::clamp(level, 1, 9);
}

bool CompressionDevice::open(OpenMode mode)
{
    const bool read = mode.testFlag(ReadOnly);
    const bool write = mode.testFlag(WriteOnly);
    if (read == write || !d->underlying || !d->underlying->isOpen())
        return false;
    d->reading = read;
    d->started = read ? d->initDecoder() : d->initEncoder();
    if (!d->started) {
        d->fail(zw::ErrorCode::IoError, QStringLiteral("initialisation du filtre impossible"));
        return false;
    }
    return QIODevice::open(mode | Unbuffered);
}

void CompressionDevice::close()
{
    if (!isOpen())
        return;
    if (d->started) {
        if (d->reading) {
            d->endDecoder();
        } else {
            d->encode(nullptr, 0, true);
            d->endEncoder();
        }
        d->started = false;
    }
    QIODevice::close();
}

bool CompressionDevice::atEnd() const
{
    return d->reading && d->streamEnded;
}

zw::Status CompressionDevice::status() const
{
    return d->status;
}

qint64 CompressionDevice::readData(char *data, qint64 maxSize)
{
    if (!d->reading || !d->status.isOk())
        return -1;
    return d->decode(data, maxSize);
}

qint64 CompressionDevice::writeData(const char *data, qint64 size)
{
    if (d->reading || !d->status.isOk())
        return -1;
    return d->encode(data, size, false) ? size : -1;
}

} // namespace zw::compression
