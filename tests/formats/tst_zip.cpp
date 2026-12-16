// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "../support/archive_builder.h"
#include "zip_format.h"

#include <QTemporaryDir>
#include <QTest>

using namespace zw::formats;

class TstZip : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    // Modifie toutes les occurrences d'un motif (en-tête local et répertoire central).
    static int patch(QByteArray &bytes, const QByteArray &signature, int offset, char orMask)
    {
        int n = 0;
        for (qsizetype i = bytes.indexOf(signature); i >= 0; i = bytes.indexOf(signature, i + 1)) {
            bytes[i + offset] = char(bytes[i + offset] | orMask);
            ++n;
        }
        return n;
    }

private slots:
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    void decodesLegacyNames()
    {
        QCOMPARE(decodeZipName(QByteArray("caf\xC3\xA9.txt"), true), QStringLiteral("café.txt"));
        QCOMPARE(decodeZipName(QByteArray("caf\xC3\xA9.txt"), false), QStringLiteral("café.txt"));  // UTF-8 valide
        // Page de code 437 (anciens outils DOS et Windows) : 0x82 = é, 0x87 = ç.
        QCOMPARE(decodeZipName(QByteArray("caf\x82 gar\x87on.txt"), false), QStringLiteral("café garçon.txt"));
    }

    void storedAndDeflatedRoundTrip_data()
    {
        QTest::addColumn<int>("level");
        QTest::newRow("sans compression") << 0;
        QTest::newRow("rapide") << 1;
        QTest::newRow("maximale") << 9;
    }
    void storedAndDeflatedRoundTrip()
    {
        QFETCH(int, level);
        const QString p = m_dir.filePath(QStringLiteral("l%1.zip").arg(level));
        const QByteArray data = QByteArray("ZipWonder ").repeated(30000);
        QCOMPARE(zwtest::build(FormatId::Zip, p, {zwtest::file(QStringLiteral("t.txt"), data)}, level), QString());
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId::Zip, p, l).isOk());
        QCOMPARE(l[0].data, data);
        if (level == 0)
            QCOMPARE(l[0].entry.compressedSize, l[0].entry.size);
        else
            QVERIFY(l[0].entry.compressedSize < l[0].entry.size / 10);
    }

    void corruptedContentFailsChecksum()
    {
        const QString p = m_dir.filePath(QStringLiteral("crc.zip"));
        const QByteArray marker("CONTENU-A-ABIMER-0123456789");
        QCOMPARE(zwtest::build(FormatId::Zip, p, {zwtest::file(QStringLiteral("a.txt"), marker)}, 0), QString());
        QByteArray bytes = zwtest::readFile(p);
        const qsizetype at = bytes.indexOf(marker);
        QVERIFY(at > 0);
        bytes[at + 3] = 'X';
        zwtest::writeFile(p, bytes);
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId::Zip, p, l).isOk());
        QCOMPARE(l[0].dataStatus.code(), zw::ErrorCode::ChecksumMismatch);
    }

    void encryptedEntriesAreReportedNotGuessed()
    {
        const QString p = m_dir.filePath(QStringLiteral("enc.zip"));
        QCOMPARE(zwtest::build(FormatId::Zip, p, {zwtest::file(QStringLiteral("secret.txt"), "abc")}, 0), QString());
        QByteArray bytes = zwtest::readFile(p);
        // Bit 0 des « drapeaux » : contenu chiffré. Local : décalage 6 ; central : décalage 8.
        QCOMPARE(patch(bytes, QByteArray("PK\x03\x04", 4), 6, 1), 1);
        QCOMPARE(patch(bytes, QByteArray("PK\x01\x02", 4), 8, 1), 1);
        zwtest::writeFile(p, bytes);
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId::Zip, p, l).isOk());
        QVERIFY(l[0].entry.encrypted);
        QCOMPARE(l[0].dataStatus.code(), zw::ErrorCode::Encrypted);
    }

    // ADR-0004 : LZMA, XZ, Zstandard… ne sont pas compilés. Une telle entrée est refusée clairement.
    void disabledMethodsAreRefused_data()
    {
        QTest::addColumn<int>("method");
        QTest::newRow("lzma (14)") << 14;
        QTest::newRow("xz (95)") << 95;
        QTest::newRow("zstd (93)") << 93;
        QTest::newRow("ppmd (98)") << 98;
    }
    void disabledMethodsAreRefused()
    {
        QFETCH(int, method);
        const QString p = m_dir.filePath(QStringLiteral("m%1.zip").arg(method));
        QCOMPARE(zwtest::build(FormatId::Zip, p, {zwtest::file(QStringLiteral("a.txt"), "abc")}, 0), QString());
        QByteArray bytes = zwtest::readFile(p);
        // Méthode de compression : décalage 8 dans l'en-tête local, 10 dans le répertoire central.
        for (const auto &[sig, offset] : {std::pair{QByteArray("PK\x03\x04", 4), 8}, std::pair{QByteArray("PK\x01\x02", 4), 10}}) {
            const qsizetype at = bytes.indexOf(sig);
            QVERIFY(at >= 0);
            bytes[at + offset] = char(method);
            bytes[at + offset + 1] = 0;
        }
        zwtest::writeFile(p, bytes);
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId::Zip, p, l).isOk());
        QCOMPARE(l[0].dataStatus.code(), zw::ErrorCode::UnsupportedFormat);
    }

    void symlinksAreRecognised()
    {
        const QString p = m_dir.filePath(QStringLiteral("lnk.zip"));
        QCOMPARE(zwtest::build(FormatId::Zip, p, {zwtest::link(QStringLiteral("l"), QStringLiteral("../../x"))}),
                 QString());
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId::Zip, p, l).isOk());
        QCOMPARE(l[0].entry.type, zw::EntryType::Symlink);
    }

    void truncatedArchiveIsRefused()
    {
        const QString p = m_dir.filePath(QStringLiteral("trunc.zip"));
        QCOMPARE(zwtest::build(FormatId::Zip, p, {zwtest::file(QStringLiteral("a"), zwtest::pseudoRandom(5000))}),
                 QString());
        QByteArray bytes = zwtest::readFile(p);
        bytes.chop(30);  // le répertoire central est perdu
        zwtest::writeFile(p, bytes);
        QList<zwtest::Listed> l;
        const zw::Status s = zwtest::readAll(FormatId::Zip, p, l);
        QVERIFY(!s.isOk());
    }
};

QTEST_GUILESS_MAIN(TstZip)
#include "tst_zip.moc"
