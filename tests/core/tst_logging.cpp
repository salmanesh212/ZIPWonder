// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/core/logging.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class TestLogging : public QObject
{
    Q_OBJECT

private:
    static QStringList readLines(const QString &path)
    {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
            return {};
        return QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    }

private slots:
    void cleanup() { zw::log::shutdown(); }

    void writesCategoryAndLevelToFile()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        zw::log::Options o;
        o.directory = dir.path();
        o.echoToConsole = false;
        QVERIFY(zw::log::install(o));
        const QString path = zw::log::currentFilePath();
        QCOMPARE(path, QDir(dir.path()).filePath(QStringLiteral("zipwonder.log")));

        qCInfo(zw::log::lcCore) << "bonjour";
        qCWarning(zw::log::lcSecurity) << "chemin refusé";
        zw::log::shutdown();

        const QStringList lines = readLines(path);
        QCOMPARE(lines.size(), 2);
        QVERIFY2(lines[0].contains(QStringLiteral("INF [zw.core] bonjour")), qPrintable(lines[0]));
        QVERIFY2(lines[1].contains(QStringLiteral("WRN [zw.security] chemin refusé")), qPrintable(lines[1]));
    }

    void debugIsOffByDefault()
    {
        QTemporaryDir dir;
        zw::log::Options o;
        o.directory = dir.path();
        o.echoToConsole = false;
        QVERIFY(zw::log::install(o));
        const QString path = zw::log::currentFilePath();
        qCDebug(zw::log::lcFormats) << "détail invisible";
        zw::log::shutdown();
        QVERIFY(readLines(path).isEmpty());
    }

    void rotatesAndKeepsBoundedFileCount()
    {
        QTemporaryDir dir;
        zw::log::Options o;
        o.directory = dir.path();
        o.echoToConsole = false;
        o.maxFileBytes = 512;
        o.keepFiles = 2;
        QVERIFY(zw::log::install(o));
        for (int i = 0; i < 200; ++i)
            qCInfo(zw::log::lcCore) << "ligne" << i;
        zw::log::shutdown();

        const QStringList files = QDir(dir.path()).entryList({QStringLiteral("zipwonder*.log")}, QDir::Files);
        QCOMPARE(files.size(), 3); // fichier actif + 2 anciens
        for (const QString &f : files)
            QVERIFY2(QFileInfo(QDir(dir.path()).filePath(f)).size() <= 512 + 128, qPrintable(f));
        // La toute dernière ligne est bien dans le fichier actif.
        QVERIFY(readLines(QDir(dir.path()).filePath(QStringLiteral("zipwonder.log"))).last()
                    .contains(QStringLiteral("ligne 199")));
    }

    void consoleOnlyWhenNoDirectory()
    {
        zw::log::Options o;
        o.echoToConsole = false;
        QVERIFY(zw::log::install(o));
        QVERIFY(zw::log::currentFilePath().isEmpty());
    }

    void reportsFailureWhenDirectoryIsUnusable()
    {
        QTemporaryDir dir;
        const QString blocker = QDir(dir.path()).filePath(QStringLiteral("fichier"));
        QFile f(blocker);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        zw::log::Options o;
        o.directory = blocker + QStringLiteral("/logs"); // un fichier ne peut pas contenir de dossier
        o.echoToConsole = false;
        QVERIFY(!zw::log::install(o));
        QVERIFY(zw::log::currentFilePath().isEmpty());
        qCInfo(zw::log::lcCore) << "ne doit pas planter";
    }
};

QTEST_GUILESS_MAIN(TestLogging)
#include "tst_logging.moc"
