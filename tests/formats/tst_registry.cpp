// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Détection par signature et test d'acceptation 10 : chaque capacité déclarée est prouvée ici.
#include "../support/archive_builder.h"
#include "zw/compression/compression_device.h"

#include <QTemporaryDir>
#include <QTest>

using namespace zw::formats;

class TstRegistry : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QString path(const QString &name) const { return m_dir.filePath(name); }

private slots:
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    void v1FormatsOnly()
    {
        // ADR-0004 : seuls ZIP, TAR, TAR.GZ et TAR.BZ2 ont des capacités en v1.
        QList<FormatId> supported;
        for (const FormatInfo &f : FormatRegistry::all()) {
            if (f.isSupported())
                supported << f.id;
            else
                QVERIFY2(!f.unsupportedReason.isEmpty(), qPrintable(f.key));
        }
        QCOMPARE(supported, (QList<FormatId>{FormatId::Zip, FormatId::Tar, FormatId::TarGzip, FormatId::TarBzip2}));
        for (const FormatId id : {FormatId::SevenZip, FormatId::Xz, FormatId::Rar, FormatId::Gzip, FormatId::Bzip2}) {
            QVERIFY(!FormatRegistry::createReader(id));
            QVERIFY(!FormatRegistry::createWriter(id));  // jamais de création RAR, notamment
        }
    }

    void detectsBySignatureNotExtension_data()
    {
        QTest::addColumn<int>("format");
        QTest::addColumn<QString>("misleadingName");
        QTest::newRow("zip nommé .tar") << int(FormatId::Zip) << QStringLiteral("a.tar");
        QTest::newRow("tar nommé .zip") << int(FormatId::Tar) << QStringLiteral("b.zip");
        QTest::newRow("tar.gz nommé .txt") << int(FormatId::TarGzip) << QStringLiteral("c.txt");
        QTest::newRow("tar.bz2 sans extension") << int(FormatId::TarBzip2) << QStringLiteral("d");
    }
    void detectsBySignatureNotExtension()
    {
        QFETCH(int, format);
        QFETCH(QString, misleadingName);
        QCOMPARE(zwtest::build(FormatId(format), path(misleadingName), {zwtest::file(QStringLiteral("x.txt"))}), QString());
        zw::Status s;
        QCOMPARE(int(FormatRegistry::detect(path(misleadingName), &s)), format);
        QVERIFY(s.isOk());
    }

    void recognisesButRefusesDisabledFormats_data()
    {
        QTest::addColumn<QByteArray>("magic");
        QTest::addColumn<int>("format");
        QTest::newRow("7z") << QByteArray("7z\xBC\xAF\x27\x1C\x00\x04", 8) << int(FormatId::SevenZip);
        QTest::newRow("xz") << QByteArray("\xFD" "7zXZ\x00\x00\x04", 8) << int(FormatId::Xz);
        QTest::newRow("rar") << QByteArray("Rar!\x1A\x07\x01\x00", 8) << int(FormatId::Rar);
    }
    void recognisesButRefusesDisabledFormats()
    {
        QFETCH(QByteArray, magic);
        QFETCH(int, format);
        QVERIFY(zwtest::writeFile(path(QStringLiteral("m.bin")), magic + QByteArray(600, '\0')));
        QCOMPARE(int(FormatRegistry::detect(path(QStringLiteral("m.bin")))), format);
        QVERIFY(!FormatRegistry::createReader(FormatId(format)));
    }

    void plainGzipIsNotTar()
    {
        // Un .gz qui ne contient pas de TAR est reconnu comme gzip simple, non pris en charge en v1.
        zwtest::writeFile(path(QStringLiteral("plain.txt")), "juste du texte");
        QByteArray packed;
        {
            QFile out(path(QStringLiteral("plain.gz")));
            QVERIFY(out.open(QIODevice::WriteOnly));
            zw::compression::CompressionDevice dev(zw::compression::Codec::Gzip, &out);
            QVERIFY(dev.open(QIODevice::WriteOnly));
            dev.write(QByteArray("juste du texte, pas une archive").repeated(40));
            dev.close();
        }
        QCOMPARE(FormatRegistry::detect(path(QStringLiteral("plain.gz"))), FormatId::Gzip);
    }

    void unknownAndEmptyFiles()
    {
        zwtest::writeFile(path(QStringLiteral("empty")), {});
        zwtest::writeFile(path(QStringLiteral("text")), QByteArray("hello world").repeated(100));
        for (const QString &n : {QStringLiteral("empty"), QStringLiteral("text")}) {
            zw::Status s;
            QCOMPARE(FormatRegistry::detect(path(n), &s), FormatId::Unknown);
            QCOMPARE(s.code(), zw::ErrorCode::UnsupportedFormat);
        }
        zw::Status s;
        QCOMPARE(FormatRegistry::detect(path(QStringLiteral("absent")), &s), FormatId::Unknown);
        QVERIFY(!s.isOk());
    }

    // ---- Test d'acceptation 10 : toutes les capacités déclarées, format par format ----
    void declaredCapabilitiesWork_data()
    {
        QTest::addColumn<int>("format");
        for (const FormatInfo &f : FormatRegistry::all())
            if (f.isSupported())
                QTest::newRow(qPrintable(f.key)) << int(f.id);
    }
    void declaredCapabilitiesWork()
    {
        QFETCH(int, format);
        const FormatInfo &info = FormatRegistry::info(FormatId(format));
        const QString file = path(QStringLiteral("cap-%1").arg(info.key));
        const QByteArray big = zwtest::pseudoRandom(300 * 1024, 7);
        const QList<zwtest::Spec> specs = {zwtest::dir(QStringLiteral("dossier")),
                                           zwtest::file(QStringLiteral("dossier/données.bin"), big),
                                           zwtest::file(QStringLiteral("vide.txt"), {}),
                                           zwtest::file(QStringLiteral("مرحبا/日本語.txt"), "unicode")};

        QVERIFY(info.can(Capability::Create));
        QCOMPARE(zwtest::build(FormatId(format), file, specs), QString());
        QCOMPARE(FormatRegistry::detect(file), FormatId(format));

        QVERIFY(info.can(Capability::List));
        QVERIFY(info.can(Capability::Extract));
        QList<zwtest::Listed> listed;
        const zw::Status s = zwtest::readAll(FormatId(format), file, listed);
        QVERIFY2(s.isOk(), qPrintable(s.message()));
        QCOMPARE(listed.size(), specs.size());
        for (int i = 0; i < specs.size(); ++i) {
            QCOMPARE(listed[i].entry.name.chopped(listed[i].entry.type == zw::EntryType::Directory
                                                      && listed[i].entry.name.endsWith(QLatin1Char('/')) ? 1 : 0),
                     specs[i].name);
            QCOMPARE(listed[i].entry.type, specs[i].type);
            QVERIFY(listed[i].dataStatus.isOk());
            QCOMPARE(listed[i].data, specs[i].data);
            if (info.can(Capability::PreserveTimes))
                QVERIFY2(qAbs(listed[i].entry.modified.secsTo(specs[i].modified)) <= 2,
                         qPrintable(listed[i].entry.modified.toString(Qt::ISODate)));
        }
        QVERIFY(info.can(Capability::Test));
    }
};

QTEST_GUILESS_MAIN(TstRegistry)
#include "tst_registry.moc"
