// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// M8 : ligne de commande de ZipWonder.exe et actions venues de l'Explorateur, de bout en bout dans la
// vraie fenêtre QML (rendu hors écran). Les archives sont fabriquées pendant le test.
#include "../support/archive_builder.h"
#include "launch_request.h"

#include <QDirIterator>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

Q_IMPORT_QML_PLUGIN(ZipWonder_UiPlugin)

using zw::formats::FormatId;
using zw::ui::LaunchRequest;
using zw::ui::parseLaunchRequest;
using zwtest::file;

namespace {

QString S(const char *s)
{
    return QString::fromUtf8(s);
}

QStringList tree(const QString &root)
{
    QStringList out;
    QDirIterator it(root, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext())
        out << QDir(root).relativeFilePath(it.next());
    out.sort();
    return out;
}

} // namespace

class TstShellLaunch : public QObject
{
    Q_OBJECT

    QTemporaryDir m_tmp;
    int m_counter = 0;

    QString freshDir()
    {
        const QString d = m_tmp.filePath(QStringLiteral("cas%1").arg(++m_counter));
        QDir().mkpath(d);
        return d;
    }

    // Charge la vraie fenêtre principale ; retourne sa racine QML.
    QObject *loadMain(QQmlApplicationEngine &engine)
    {
        engine.loadFromModule("ZipWonder.Ui", "Main");
        if (engine.rootObjects().size() != 1)
            return nullptr;
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        if (!window || !QTest::qWaitForWindowExposed(window))
            return nullptr;
        return window;
    }

    static void runShellTask(QObject *root, const QString &action, const QStringList &paths)
    {
        QMetaObject::invokeMethod(root, "runShellTask", Q_ARG(QVariant, action), Q_ARG(QVariant, paths));
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_tmp.isValid());
        QCoreApplication::setOrganizationName(QStringLiteral("ZipWonder-tests"));
        QCoreApplication::setApplicationName(QStringLiteral("tst_shell_launch"));
        QQuickStyle::setStyle(QStringLiteral("Basic"));
    }

    // ------------------------------------------------------------ lecture de la ligne de commande

    void parse_data()
    {
        QTest::addColumn<QStringList>("args");
        QTest::addColumn<QString>("action");
        QTest::addColumn<int>("pathCount");
        QTest::addColumn<bool>("hasError");

        const QString a = QDir::cleanPath(m_tmp.filePath(S("a.zip")));
        const QString b = QDir::cleanPath(m_tmp.filePath(S("b.tar")));
        QTest::newRow("rien") << QStringList{S("zw")} << QString() << 0 << false;
        QTest::newRow("archive seule = ouvrir") << QStringList{S("zw"), a} << S("open") << 1 << false;
        QTest::newRow("--open") << QStringList{S("zw"), S("--open"), a} << S("open") << 1 << false;
        QTest::newRow("ouvrir garde une seule archive") << QStringList{S("zw"), S("--open"), a, b} << S("open") << 1
                                                       << false;
        QTest::newRow("--compress plusieurs") << QStringList{S("zw"), S("--compress"), a, b} << S("compress") << 2
                                              << false;
        QTest::newRow("--extract-here") << QStringList{S("zw"), S("--extract-here"), a} << S("extractHere") << 1
                                        << false;
        QTest::newRow("--extract-to") << QStringList{S("zw"), S("--extract-to"), a, b} << S("extractTo") << 2
                                      << false;
        QTest::newRow("doublons retirés") << QStringList{S("zw"), S("--extract-to"), a, a, a.toUpper()}
                                          << S("extractTo") << 1 << false;
        QTest::newRow("action sans fichier") << QStringList{S("zw"), S("--compress")} << QString() << 0 << true;
        QTest::newRow("deux actions refusées") << QStringList{S("zw"), S("--compress"), a, S("--extract-here"), b}
                                               << QString() << 0 << true;
        QTest::newRow("option inconnue ignorée") << QStringList{S("zw"), S("--bizarre"), S("--extract-here"), a}
                                                 << S("extractHere") << 1 << true;
        QTest::newRow("chemin après --") << QStringList{S("zw"), S("--compress"), S("--"), S("-tiret.txt")}
                                         << S("compress") << 1 << false;
        QTest::newRow("--list sans fichier") << QStringList{S("zw"), S("--compress"), S("--list")} << QString() << 0
                                             << true;
    }

    void parse()
    {
        QFETCH(QStringList, args);
        QFETCH(QString, action);
        QFETCH(int, pathCount);
        QFETCH(bool, hasError);
        const LaunchRequest r = parseLaunchRequest(args);
        QCOMPARE(r.actionName(), action);
        QCOMPARE(r.paths.size(), pathCount);
        QCOMPARE(!r.error.isEmpty(), hasError);
        for (const QString &p : r.paths)
            QVERIFY2(QFileInfo(p).isAbsolute(), qPrintable(p));
    }

    // Grande sélection : la DLL du menu écrit la liste dans le dossier temporaire ; elle est lue puis supprimée.
    void listFileIsReadThenDeleted()
    {
        const QString temp = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        const QString list = QDir(temp).filePath(S("zw-test-liste-%1.txt").arg(QCoreApplication::applicationPid()));
        const QString one = QDir::cleanPath(m_tmp.filePath(S("un dossier")));
        const QString two = QDir::cleanPath(m_tmp.filePath(S("été.txt")));
        QVERIFY(zwtest::writeFile(list, (one + S("\r\n") + two + S("\n\n")).toUtf8()));
        const LaunchRequest r = parseLaunchRequest({S("zw"), S("--compress"), S("--list"), list});
        QCOMPARE(r.action, LaunchRequest::Action::Compress);
        QCOMPARE(r.paths, (QStringList{one, two}));
        QVERIFY(!QFileInfo::exists(list));
    }

    // Le dossier temporaire peut être écrit sous sa forme courte « 8.3 » (C:\Users\WDAGUT~1\…) : c'est ce
    // que la DLL du menu a transmis dans Windows Sandbox. La liste doit quand même être supprimée.
    void listFileWithShortTempPathIsDeleted()
    {
#ifndef Q_OS_WIN
        QSKIP("noms courts 8.3 : Windows seulement");
#else
        const QString longTemp = QDir::cleanPath(m_tmp.filePath(S("dossier temporaire long")));
        QVERIFY(QDir().mkpath(longTemp));
        const QByteArray oldTmp = qgetenv("TMP");
        qputenv("TMP", QDir::toNativeSeparators(longTemp).toLocal8Bit());
        const auto restore = qScopeGuard([&] { qputenv("TMP", oldTmp); });
        QCOMPARE(QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation)).canonicalPath(),
                 QDir(longTemp).canonicalPath());

        const QString list = QDir(longTemp).filePath(S("zipwonder-liste-test.txt"));
        const QString one = QDir::cleanPath(m_tmp.filePath(S("a.zip")));
        QVERIFY(zwtest::writeFile(list, one.toUtf8()));
        wchar_t shortBuf[MAX_PATH] = {};
        const DWORD n = GetShortPathNameW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(list).utf16()), shortBuf, MAX_PATH);
        const QString shortList = QString::fromWCharArray(shortBuf, int(n));
        if (n == 0 || n >= MAX_PATH || !shortList.contains(QLatin1Char('~')))
            QSKIP("ce volume ne crée pas de noms courts 8.3");

        const LaunchRequest r = parseLaunchRequest({S("zw"), S("--compress"), S("--list"), shortList});
        QCOMPARE(r.paths, QStringList{one});
        QVERIFY2(!QFileInfo::exists(list), qPrintable(shortList));
#endif
    }

    // Une liste hors du dossier temporaire est lue mais jamais supprimée.
    void listFileOutsideTempIsKept()
    {
        const QString list = m_tmp.filePath(S("liste.txt"));
        QVERIFY(zwtest::writeFile(list, m_tmp.filePath(S("x.zip")).toUtf8()));
        const LaunchRequest r = parseLaunchRequest({S("zw"), S("--extract-here"), S("--list"), list});
        QCOMPARE(r.paths.size(), 1);
        QVERIFY(QFileInfo::exists(list));
    }

    // ------------------------------------------------------------ actions dans la vraie fenêtre

    // « Extraire vers "nom" » sur deux archives : un sous-dossier par archive, puis ZipWonder se ferme seul.
    void extractToSeveralArchivesThenQuits()
    {
        const QString d = freshDir();
        QCOMPARE(zwtest::build(FormatId::Zip, d + S("/photos.zip"), {file(S("a.jpg")), file(S("sous/b.jpg"))}), QString());
        QCOMPARE(zwtest::build(FormatId::Tar, d + S("/notes.tar"), {file(S("n.txt"))}), QString());
        QDir().mkpath(d + S("/photos"));  // déjà pris : « photos (2) » est utilisé

        QQmlApplicationEngine engine;
        QSignalSpy quit(&engine, &QQmlEngine::quit);
        QObject *root = loadMain(engine);
        QVERIFY(root);
        runShellTask(root, S("extractTo"), {d + S("/photos.zip"), d + S("/notes.tar")});
        QVERIFY(quit.wait(20000));
        QCOMPARE(tree(d + S("/photos (2)")), (QStringList{S("a.jpg"), S("sous"), S("sous/b.jpg")}));
        QCOMPARE(tree(d + S("/notes")), (QStringList{S("n.txt")}));
        QCOMPARE(tree(d + S("/photos")), QStringList());
    }

    // « Extraire ici » : les fichiers arrivent à côté de l'archive.
    void extractHereThenQuits()
    {
        const QString d = freshDir();
        QCOMPARE(zwtest::build(FormatId::TarGzip, d + S("/r.tar.gz"), {file(S("rapport.txt"))}), QString());
        QQmlApplicationEngine engine;
        QSignalSpy quit(&engine, &QQmlEngine::quit);
        QObject *root = loadMain(engine);
        QVERIFY(root);
        runShellTask(root, S("extractHere"), {d + S("/r.tar.gz")});
        QVERIFY(quit.wait(20000));
        QCOMPARE(tree(d), (QStringList{S("r.tar.gz"), S("rapport.txt")}));
    }

    // Archive piégée depuis l'Explorateur : rien n'est écrit avant le choix, et « Annuler » referme sans rien écrire.
    void unsafeArchiveStillAsksFirst()
    {
        const QString d = freshDir();
        QCOMPARE(zwtest::build(FormatId::Zip, d + S("/piege.zip"), {file(S("../evade.txt")), file(S("ok.txt"))}),
                 QString());
        QQmlApplicationEngine engine;
        QSignalSpy quit(&engine, &QQmlEngine::quit);
        QObject *root = loadMain(engine);
        QVERIFY(root);
        runShellTask(root, S("extractHere"), {d + S("/piege.zip")});
        QObject *dialog = root->findChild<QObject *>(S("unsafeDialog"));
        QVERIFY(dialog);
        QTRY_VERIFY_WITH_TIMEOUT(dialog->property("opened").toBool(), 10000);
        QCOMPARE(tree(d), (QStringList{S("piege.zip")}));
        QCOMPARE(quit.count(), 0);
        QMetaObject::invokeMethod(dialog, "close");
        QVERIFY(quit.wait(10000));
        QCOMPARE(tree(d), (QStringList{S("piege.zip")}));
        QVERIFY(!QFileInfo::exists(m_tmp.filePath(S("evade.txt"))));
    }

    // « Compresser avec ZipWonder » ouvre le dialogue de création déjà rempli ; « Annuler » referme ZipWonder.
    void compressOpensPrefilledDialog()
    {
        const QString d = freshDir();
        QVERIFY(zwtest::writeFile(d + S("/doc.txt"), "x"));
        QDir().mkpath(d + S("/images"));
        QQmlApplicationEngine engine;
        QSignalSpy quit(&engine, &QQmlEngine::quit);
        QObject *root = loadMain(engine);
        QVERIFY(root);
        runShellTask(root, S("compress"), {d + S("/doc.txt"), d + S("/images")});
        QObject *dialog = root->findChild<QObject *>(S("createDialog"));
        QObject *draft = root->findChild<QObject *>(S("draft"));
        QVERIFY(dialog && draft);
        QTRY_VERIFY_WITH_TIMEOUT(dialog->property("opened").toBool(), 10000);
        QCOMPARE(draft->property("inputs").toStringList().size(), 2);
        QMetaObject::invokeMethod(dialog, "close");
        QVERIFY(quit.wait(10000));
    }

    // Un fichier qui n'est pas une archive : ZipWonder reste ouvert avec un message, sans rien écrire.
    void notAnArchiveStaysOpen()
    {
        const QString d = freshDir();
        QVERIFY(zwtest::writeFile(d + S("/texte.txt"), "pas une archive"));
        QQmlApplicationEngine engine;
        QSignalSpy quit(&engine, &QQmlEngine::quit);
        QObject *root = loadMain(engine);
        QVERIFY(root);
        runShellTask(root, S("extractHere"), {d + S("/texte.txt")});
        QTest::qWait(500);
        QCOMPARE(quit.count(), 0);
        QCOMPARE(root->property("shellAction").toString(), QString());
        QCOMPARE(tree(d), (QStringList{S("texte.txt")}));
    }
};

QTEST_MAIN(TstShellLaunch)
#include "tst_shell_launch.moc"
