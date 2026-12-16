// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/compression/compression_device.h"

#include "../support/archive_builder.h"

#include <QBuffer>
#include <QTest>

using zw::compression::Codec;
using zw::compression::CompressionDevice;

class TstCompression : public QObject
{
    Q_OBJECT

    static QByteArray compress(Codec codec, const QByteArray &data)
    {
        QByteArray out;
        QBuffer sink(&out);
        sink.open(QIODevice::WriteOnly);
        CompressionDevice dev(codec, &sink);
        if (!dev.open(QIODevice::WriteOnly))
            return {};
        dev.write(data);
        dev.close();
        return out;
    }

    static QByteArray decompress(Codec codec, QByteArray data, zw::Status *status)
    {
        QBuffer src(&data);
        src.open(QIODevice::ReadOnly);
        CompressionDevice dev(codec, &src);
        if (!dev.open(QIODevice::ReadOnly)) {
            *status = dev.status();
            return {};
        }
        QByteArray out;
        char buf[4096];
        for (;;) {
            const qint64 n = dev.read(buf, sizeof buf);
            if (n <= 0)
                break;
            out.append(buf, n);
        }
        *status = dev.status();
        return out;
    }

private slots:
    void roundTrip_data()
    {
        QTest::addColumn<int>("codec");
        QTest::addColumn<QByteArray>("payload");
        for (const int c : {int(Codec::Gzip), int(Codec::Bzip2)}) {
            const char *n = c == int(Codec::Gzip) ? "gzip" : "bzip2";
            QTest::addRow("%s vide", n) << c << QByteArray();
            QTest::addRow("%s un octet", n) << c << QByteArray("x");
            QTest::addRow("%s texte", n) << c << QByteArray("Bonjour ZipWonder ! ").repeated(5000);
            QTest::addRow("%s aléatoire 1 Mio", n) << c << zwtest::pseudoRandom(1024 * 1024);
        }
    }
    void roundTrip()
    {
        QFETCH(int, codec);
        QFETCH(QByteArray, payload);
        const QByteArray packed = compress(Codec(codec), payload);
        QVERIFY(!packed.isEmpty());
        zw::Status s;
        QCOMPARE(decompress(Codec(codec), packed, &s), payload);
        QVERIFY2(s.isOk(), qPrintable(s.message()));
    }

    void concatenatedGzipMembers()
    {
        const QByteArray packed = compress(Codec::Gzip, "premier-") + compress(Codec::Gzip, "second");
        zw::Status s;
        QCOMPARE(decompress(Codec::Gzip, packed, &s), QByteArray("premier-second"));
        QVERIFY(s.isOk());
    }

    void truncatedStreamIsReported_data()
    {
        QTest::addColumn<int>("codec");
        QTest::newRow("gzip") << int(Codec::Gzip);
        QTest::newRow("bzip2") << int(Codec::Bzip2);
    }
    void truncatedStreamIsReported()
    {
        QFETCH(int, codec);
        QByteArray packed = compress(Codec(codec), zwtest::pseudoRandom(200000));
        packed.chop(packed.size() / 3);
        zw::Status s;
        decompress(Codec(codec), packed, &s);
        QCOMPARE(s.code(), zw::ErrorCode::CorruptArchive);
    }

    void garbageIsReported()
    {
        zw::Status s;
        decompress(Codec::Gzip, QByteArray("\x1f\x8b\x08\x00garbage-garbage-garbage", 26), &s);
        QCOMPARE(s.code(), zw::ErrorCode::CorruptArchive);
        decompress(Codec::Bzip2, QByteArray("BZh9 not really bzip2 at all"), &s);
        QCOMPARE(s.code(), zw::ErrorCode::CorruptArchive);
    }
};

QTEST_GUILESS_MAIN(TstCompression)
#include "tst_compression.moc"
