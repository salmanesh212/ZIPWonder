// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// M8 : logique de la DLL du menu contextuel (entrées montrées, textes, ligne de commande transmise).
// La ligne produite par la DLL est relue avec CommandLineToArgvW, puis par parseLaunchRequest :
// on vérifie que ZipWonder reçoit exactement les chemins sélectionnés, même avec espaces et guillemets.
#include "launch_request.h"
#include "shell_logic.h"

#include <QtTest>

#include <windows.h>
#include <shellapi.h>

using namespace zw::shell;

namespace {

std::vector<std::wstring> W(std::initializer_list<const wchar_t *> items)
{
    return {items.begin(), items.end()};
}

QStringList splitLikeWindows(const std::wstring &commandLine)
{
    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(commandLine.c_str(), &argc);
    QStringList out;
    for (int i = 0; i < argc; ++i)
        out << QString::fromWCharArray(argv[i]);
    LocalFree(argv);
    return out;
}

QString Q(const std::wstring &s)
{
    return QString::fromStdWString(s);
}

} // namespace

class TstShellLogic : public QObject
{
    Q_OBJECT

private slots:
    void archivesAreRecognisedByExtension()
    {
        for (const wchar_t *p : {L"C:\\a\\photos.zip", L"x.TAR", L"y.tar.gz", L"z.TGZ", L"w.tar.bz2", L"v.tbz2", L"u.tbz"})
            QVERIFY2(looksLikeArchive(p), qPrintable(QString::fromWCharArray(p)));
        for (const wchar_t *p : {L"notes.txt", L"seul.gz", L"seul.bz2", L"a.7z", L"b.rar", L"zip", L".zip", L"C:\\d.zip\\f"})
            QVERIFY2(!looksLikeArchive(p), qPrintable(QString::fromWCharArray(p)));
    }

    void visibleEntries()
    {
        const auto archive = W({L"C:\\a.zip"});
        const auto archives = W({L"C:\\a.zip", L"C:\\b.tar.gz"});
        const auto files = W({L"C:\\doc.txt", L"C:\\Images"});
        const auto mixed = W({L"C:\\a.zip", L"C:\\doc.txt"});
        // Une archive : 3 entrées (D10), pas de « Compresser ».
        QVERIFY(isVerbVisible(Verb::ExtractHere, archive));
        QVERIFY(isVerbVisible(Verb::ExtractTo, archive));
        QVERIFY(isVerbVisible(Verb::Open, archive));
        QVERIFY(!isVerbVisible(Verb::Compress, archive));
        // Plusieurs archives : pas « Ouvrir ».
        QVERIFY(isVerbVisible(Verb::ExtractHere, archives));
        QVERIFY(!isVerbVisible(Verb::Open, archives));
        // Fichiers, dossiers, mélange : seulement « Compresser ».
        for (const auto &sel : {files, mixed}) {
            QVERIFY(isVerbVisible(Verb::Compress, sel));
            QVERIFY(!isVerbVisible(Verb::ExtractHere, sel));
            QVERIFY(!isVerbVisible(Verb::ExtractTo, sel));
            QVERIFY(!isVerbVisible(Verb::Open, sel));
        }
        QVERIFY(!isVerbVisible(Verb::Compress, {}));
    }

    void titles()
    {
        const auto one = W({L"D:\\Vacances été.tar.gz"});
        QCOMPARE(Q(verbTitle(Verb::ExtractTo, Language::French, one)), QStringLiteral("Extraire vers « Vacances été »"));
        QCOMPARE(Q(verbTitle(Verb::ExtractTo, Language::English, one)),
                 QStringLiteral("Extract to \u201CVacances été\u201D"));
        QCOMPARE(Q(verbTitle(Verb::Compress, Language::English, one)), QStringLiteral("Compress with ZipWonder"));
        QCOMPARE(Q(verbTitle(Verb::ExtractTo, Language::French, W({L"a.zip", L"b.zip"}))),
                 QStringLiteral("Extraire chacune dans son dossier"));
        // Arabe : le nom latin est isolé (U+2068 … U+2069) pour ne pas casser le sens de lecture.
        const QString ar = Q(verbTitle(Verb::ExtractTo, Language::Arabic, one));
        QVERIFY(ar.contains(QChar(0x2068) + QStringLiteral("Vacances été") + QChar(0x2069)));
        for (const Verb v : {Verb::Compress, Verb::ExtractHere, Verb::ExtractTo, Verb::Open})
            for (const Language l : {Language::French, Language::English, Language::Arabic})
                QVERIFY(!verbTitle(v, l, one).empty());
    }

    void baseNames()
    {
        QCOMPARE(Q(archiveBaseName(L"C:\\x\\photos.tar.gz")), QStringLiteral("photos"));
        QCOMPARE(Q(archiveBaseName(L"Rapport.ZIP")), QStringLiteral("Rapport"));
        QCOMPARE(Q(archiveBaseName(L"a.b.tbz2")), QStringLiteral("a.b"));
    }

    void language()
    {
        QCOMPARE(pickLanguage(L"ar", 0x0C), Language::Arabic);  // le réglage de ZipWonder passe d'abord
        QCOMPARE(pickLanguage(L"", 0x0C), Language::French);
        QCOMPARE(pickLanguage(L"", 0x01), Language::Arabic);
        QCOMPARE(pickLanguage(L"", 0x09), Language::English);
        QCOMPARE(pickLanguage(L"de", 0x07), Language::English);
    }

    // Les chemins difficiles arrivent intacts jusqu'à parseLaunchRequest.
    void commandLineRoundTrip()
    {
        const std::wstring exe = L"C:\\Program Files\\ZipWonder\\ZipWonder.exe";
        const auto paths = W({L"C:\\Mes documents\\été 2026.zip", L"C:\\fin\\", L"C:\\a\"b.zip", L"C:\\plain.tar",
                              L"C:\\deux  espaces\\x.zip", L"-tiret.zip", L"C:\\\u0645\u0644\u0641.zip"});
        const std::wstring line = buildCommandLine(exe, Verb::ExtractTo, paths);
        QVERIFY(!line.empty());
        const QStringList argv = splitLikeWindows(line);
        QCOMPARE(argv.first(), Q(exe));
        QCOMPARE(argv.at(1), QStringLiteral("--extract-to"));
        QCOMPARE(argv.at(2), QStringLiteral("--"));
        QCOMPARE(argv.size(), 3 + int(paths.size()));
        for (size_t i = 0; i < paths.size(); ++i)
            QCOMPARE(argv.at(3 + int(i)), Q(paths[i]));

        const zw::ui::LaunchRequest r = zw::ui::parseLaunchRequest(argv);
        QCOMPARE(r.action, zw::ui::LaunchRequest::Action::ExtractTo);
        QCOMPARE(r.paths.size(), int(paths.size()));
    }

    void longSelectionNeedsListFile()
    {
        std::vector<std::wstring> many(400, std::wstring(100, L'x'));
        for (size_t i = 0; i < many.size(); ++i)
            many[i] = L"C:\\" + std::to_wstring(i) + L"\\" + many[i];
        QVERIFY(buildCommandLine(L"Z.exe", Verb::Compress, many).empty());
        const QStringList argv = splitLikeWindows(buildListCommandLine(L"C:\\Z W\\Z.exe", Verb::Compress, L"C:\\T\\l t.txt"));
        QCOMPARE(argv, (QStringList{QStringLiteral("C:\\Z W\\Z.exe"), QStringLiteral("--compress"),
                                    QStringLiteral("--list"), QStringLiteral("C:\\T\\l t.txt")}));
        const std::string content = listFileContent(W({L"C:\\été", L"C:\\\U0001F4E6.zip"}));
        QCOMPARE(QString::fromUtf8(content), QStringLiteral("C:\\été\nC:\\\U0001F4E6.zip\n"));
    }
};

QTEST_GUILESS_MAIN(TstShellLogic)
#include "tst_shell_logic.moc"
