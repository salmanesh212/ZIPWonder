// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "../support/archive_builder.h"

#include <QTemporaryDir>
#include <QTest>

#include <cstring>

using namespace zw::formats;

namespace {

// En-tête TAR brut, construit d'après la norme POSIX, pour simuler des archives venues d'ailleurs.
QByteArray header(const QByteArray &name, qint64 size, char type, bool base256Size = false, const QByteArray &link = {})
{
    QByteArray h(512, '\0');
    std::memcpy(h.data(), name.constData(), static_cast<size_t>(qMin<qsizetype>(name.size(), 100)));
    std::memcpy(h.data() + 100, "0000644", 7);
    std::memcpy(h.data() + 108, "0000000", 7);
    std::memcpy(h.data() + 116, "0000000", 7);
    if (base256Size) {
        h[124] = static_cast<char>(static_cast<unsigned char>(0x80u));
        for (int i = 0; i < 8; ++i)
            h[135 - i] = char((size >> (8 * i)) & 0xFF);
    } else {
        const QByteArray s = QByteArray::number(size, 8).rightJustified(11, '0');
        std::memcpy(h.data() + 124, s.constData(), 11);
    }
    std::memcpy(h.data() + 136, "14000000000", 11);
    h[156] = type;
    std::memcpy(h.data() + 157, link.constData(), static_cast<size_t>(qMin<qsizetype>(link.size(), 100)));
    std::memcpy(h.data() + 257, "ustar\0" "00", 8);
    std::memset(h.data() + 148, ' ', 8);
    unsigned sum = 0;
    for (const char c : h)
        sum += static_cast<unsigned char>(c);
    const QByteArray chk = QByteArray::number(sum, 8).rightJustified(6, '0');
    std::memcpy(h.data() + 148, chk.constData(), 6);
    h[154] = '\0';
    return h;
}

QByteArray body(const QByteArray &data)
{
    return data + QByteArray((512 - data.size() % 512) % 512, '\0');
}

QByteArray end()
{
    return QByteArray(1024, '\0');
}

} // namespace

class TstTar : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QString write(const QString &name, const QByteArray &bytes)
    {
        const QString p = m_dir.filePath(name);
        zwtest::writeFile(p, bytes);
        return p;
    }

private slots:
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    void longAndUnicodeNamesUsePax()
    {
        const QString longName = QStringLiteral("a/").repeated(80) + QStringLiteral("fin.txt");  // 167 caractères
        const QString p = m_dir.filePath(QStringLiteral("pax.tar"));
        QCOMPARE(zwtest::build(FormatId::Tar, p,
                               {zwtest::file(longName, "long"), zwtest::file(QStringLiteral("é-日本-ع.txt"), "u")}),
                 QString());
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId::Tar, p, l).isOk());
        QCOMPARE(l.size(), 2);
        QCOMPARE(l[0].entry.name, longName);
        QCOMPARE(l[1].entry.name, QStringLiteral("é-日本-ع.txt"));
        QCOMPARE(QFileInfo(p).size() % 10240, 0);  // complété à un enregistrement entier
    }

    void readsGnuLongNamesAndBase256Sizes()
    {
        const QByteArray longName = QByteArray("g/").repeated(70) + "gnu.txt";
        QByteArray tar = header("././@LongLink", longName.size() + 1, 'L') + body(longName + '\0');
        tar += header("tronqué", 5, '0') + body("hello");
        tar += header("binaire.txt", 3, '0', true) + body("abc");
        tar += end();
        QList<zwtest::Listed> l;
        const zw::Status s = zwtest::readAll(FormatId::Tar, write(QStringLiteral("gnu.tar"), tar), l);
        QVERIFY2(s.isOk(), qPrintable(s.message()));
        QCOMPARE(l.size(), 2);
        QCOMPARE(l[0].entry.name, QString::fromLatin1(longName));
        QCOMPARE(l[0].data, QByteArray("hello"));
        QCOMPARE(l[1].data, QByteArray("abc"));
    }

    void classifiesLinksAndSpecialFiles()
    {
        QByteArray tar = header("lien", 0, '2', false, "/etc/passwd") + header("dur", 0, '1', false, "autre")
                         + header("fifo", 0, '6') + header("peripherique", 0, '3') + header("dossier/", 0, '5')
                         + end();
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId::Tar, write(QStringLiteral("links.tar"), tar), l).isOk());
        QCOMPARE(l.size(), 5);
        QCOMPARE(l[0].entry.type, zw::EntryType::Symlink);
        QCOMPARE(l[0].entry.linkTarget, QStringLiteral("/etc/passwd"));
        QCOMPARE(l[1].entry.type, zw::EntryType::Hardlink);
        QCOMPARE(l[2].entry.type, zw::EntryType::Special);
        QCOMPARE(l[3].entry.type, zw::EntryType::Special);
        QCOMPARE(l[4].entry.type, zw::EntryType::Directory);
    }

    void backslashIsAnOrdinaryCharacter()
    {
        const QByteArray tar = header("dossier\\fichier.txt", 1, '0') + body("x") + end();
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId::Tar, write(QStringLiteral("bs.tar"), tar), l).isOk());
        QCOMPARE(l[0].entry.name, QStringLiteral("dossier\\fichier.txt"));
        QVERIFY(!FormatRegistry::info(FormatId::Tar).backslashIsSeparator);
        QVERIFY(FormatRegistry::info(FormatId::Zip).backslashIsSeparator);
    }

    void damagedArchivesAreRefused_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QByteArray badChecksum = header("a.txt", 1, '0');
        badChecksum[0] = 'b';  // nom modifié après le calcul de la somme
        QTest::newRow("somme de contrôle") << badChecksum + body("x") + end();
        QTest::newRow("contenu tronqué") << header("a.txt", 4000, '0') + QByteArray(700, 'x');
        QTest::newRow("en-tête tronqué") << header("a.txt", 1, '0') + body("x") + QByteArray(100, 'y');
        QTest::newRow("pax démesuré") << header("PaxHeaders/x", 2 * 1024 * 1024, 'x') + end();
        QTest::newRow("pax invalide") << header("PaxHeaders/x", 10, 'x') + body("99 path=x\n") + end();
        QTest::newRow("taille illisible") << [] {
            QByteArray h = header("a.txt", 1, '0');
            std::memcpy(h.data() + 124, "12345678zzz", 11);
            std::memset(h.data() + 148, ' ', 8);
            unsigned sum = 0;
            for (const char c : h)
                sum += static_cast<unsigned char>(c);
            std::memcpy(h.data() + 148, QByteArray::number(sum, 8).rightJustified(6, '0').constData(), 6);
            h[154] = '\0';
            return h + body("x") + end();
        }();
    }
    void damagedArchivesAreRefused()
    {
        QFETCH(QByteArray, bytes);
        QList<zwtest::Listed> l;
        zw::Status s = zwtest::readAll(FormatId::Tar, write(QStringLiteral("bad.tar"), bytes), l);
        if (s.isOk())  // l'erreur peut aussi apparaître à la lecture du contenu
            for (const auto &e : l)
                if (!e.dataStatus.isOk())
                    s = e.dataStatus;
        QCOMPARE(s.code(), zw::ErrorCode::CorruptArchive);
    }

    // Le CRC de gzip est tout à la fin du flux, après le marqueur de fin du TAR : il doit être vérifié.
    void gzipTrailerChecksumIsVerified()
    {
        const QString p = m_dir.filePath(QStringLiteral("crc.tar.gz"));
        QCOMPARE(zwtest::build(FormatId::TarGzip, p, {zwtest::file(QStringLiteral("a.txt"), "abc")}), QString());
        QList<zwtest::Listed> ok;
        QVERIFY(zwtest::readAll(FormatId::TarGzip, p, ok).isOk());
        QByteArray bytes = zwtest::readFile(p);
        bytes[bytes.size() - 6] = char(bytes[bytes.size() - 6] ^ 0x55);  // un octet du CRC final
        zwtest::writeFile(p, bytes);
        QList<zwtest::Listed> l;
        QCOMPARE(zwtest::readAll(FormatId::TarGzip, p, l).code(), zw::ErrorCode::CorruptArchive);
    }

    void compressedVariantsRoundTrip_data()
    {
        QTest::addColumn<int>("format");
        QTest::newRow("tar.gz") << int(FormatId::TarGzip);
        QTest::newRow("tar.bz2") << int(FormatId::TarBzip2);
    }
    void compressedVariantsRoundTrip()
    {
        QFETCH(int, format);
        const QString p = m_dir.filePath(QStringLiteral("c-%1").arg(format));
        const QByteArray data = zwtest::pseudoRandom(700 * 1024, 3);
        QCOMPARE(zwtest::build(FormatId(format), p, {zwtest::file(QStringLiteral("d.bin"), data)}), QString());
        QList<zwtest::Listed> l;
        QVERIFY(zwtest::readAll(FormatId(format), p, l).isOk());
        QCOMPARE(l.size(), 1);
        QCOMPARE(l[0].data, data);
        QCOMPARE(l[0].entry.modified, zwtest::file({}).modified);  // TAR garde la seconde exacte
    }
};

QTEST_GUILESS_MAIN(TstTar)
#include "tst_tar.moc"
