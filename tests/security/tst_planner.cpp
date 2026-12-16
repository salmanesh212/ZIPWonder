// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Table de cas de la SPEC (D1, D3, D12, D15 ; observations O8, O9, O10). Aucun accès au disque.
#include "zw/security/extraction_plan.h"

#include <QTest>

using namespace zw::security;

Q_DECLARE_METATYPE(zw::security::Verdict)
Q_DECLARE_METATYPE(zw::security::Finding)

class TstPlanner : public QObject
{
    Q_OBJECT

private slots:
    void table_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<bool>("zip");      // vrai : « \ » est un séparateur
        QTest::addColumn<bool>("windows");  // règles de noms Windows
        QTest::addColumn<QString>("expected");
        QTest::addColumn<Verdict>("verdict");
        QTest::addColumn<Finding>("finding");

        const auto none = Finding::EmptyName;  // marqueur « aucune constatation attendue »
        const auto S = [](const char *s) { return QString::fromUtf8(s); };
        // Noms ordinaires.
        QTest::newRow("simple") << S("a/b.txt") << true << true << S("a/b.txt") << Verdict::Safe << none;
        QTest::newRow("point courant") << S("./a/./b.txt") << true << true << S("a/b.txt") << Verdict::Safe << none;
        QTest::newRow(".. interne") << S("a/x/../b.txt") << true << true << S("a/b.txt") << Verdict::Safe << none;
        QTest::newRow("unicode") << S("مرحبا/日本.txt") << true << true << S("مرحبا/日本.txt") << Verdict::Safe << none;
        // O8 : sorties par « .. ».
        QTest::newRow("O8 ../x") << S("../x") << true << true << S("x") << Verdict::Unsafe << Finding::ParentTraversal;
        QTest::newRow("O8 a/../../x") << S("a/../../x") << true << true << S("x") << Verdict::Unsafe
                                      << Finding::ParentTraversal;
        QTest::newRow("O8 zip ..\\x") << S("..\\..\\x") << true << true << S("x") << Verdict::Unsafe
                                      << Finding::ParentTraversal;
        QTest::newRow("O8 linux") << S("../../etc/x") << false << false << S("etc/x") << Verdict::Unsafe
                                  << Finding::ParentTraversal;
        // O9 : chemins absolus.
        QTest::newRow("O9 racine") << S("/etc/passwd") << true << true << S("etc/passwd") << Verdict::Unsafe
                                   << Finding::AbsolutePath;
        QTest::newRow("O9 lecteur") << S("C:/Windows/x.dll") << true << true << S("C/Windows/x.dll") << Verdict::Unsafe
                                    << Finding::DriveLetter;
        QTest::newRow("O9 lecteur \\") << S("C:\\Windows\\x.dll") << true << true << S("C/Windows/x.dll")
                                       << Verdict::Unsafe << Finding::DriveLetter;
        QTest::newRow("O9 lecteur sans /") << S("C:x.dll") << true << true << S("C/x.dll") << Verdict::Unsafe
                                           << Finding::DriveLetter;
        QTest::newRow("lecteur tar windows") << S("x:flux") << false << true << S("x/flux") << Verdict::Unsafe
                                             << Finding::DriveLetter;
        QTest::newRow("deux-points tar linux") << S("x:flux") << false << false << S("x:flux") << Verdict::Safe
                                               << none;
        QTest::newRow("O9 UNC") << S("\\\\hote\\partage\\x") << true << true << S("hote/partage/x") << Verdict::Unsafe
                                << Finding::NetworkPath;
        // O10 / D3 : « \ » dans un nom TAR.
        QTest::newRow("O10 tar windows") << S("a\\b.txt") << false << true << S("a_b.txt") << Verdict::Renamed
                                         << Finding::BackslashInName;
        QTest::newRow("O10 tar linux") << S("a\\b.txt") << false << false << S("a\\b.txt") << Verdict::Safe << none;
        QTest::newRow("tar ..\\ reste un nom") << S("..\\x") << false << true << S(".._x") << Verdict::Renamed
                                              << Finding::BackslashInName;
        // D15 : noms Windows.
        QTest::newRow("CON") << S("CON") << true << true << S("CON_") << Verdict::Renamed << Finding::ReservedName;
        QTest::newRow("con.txt") << S("dir/con.txt") << true << true << S("dir/con_.txt") << Verdict::Renamed
                                 << Finding::ReservedName;
        QTest::newRow("NUL.tar.gz") << S("NUL.tar.gz") << true << true << S("NUL_.tar.gz") << Verdict::Renamed
                                    << Finding::ReservedName;
        QTest::newRow("COM1") << S("com1.log") << true << true << S("com1_.log") << Verdict::Renamed
                              << Finding::ReservedName;
        QTest::newRow("LPT²") << S("LPT²") << true << true << S("LPT²_") << Verdict::Renamed << Finding::ReservedName;
        QTest::newRow("COM10 permis") << S("COM10") << true << true << S("COM10") << Verdict::Safe << none;
        QTest::newRow("console permise") << S("console.txt") << true << true << S("console.txt") << Verdict::Safe
                                         << none;
        QTest::newRow("CON linux") << S("CON") << true << false << S("CON") << Verdict::Safe << none;
        QTest::newRow("point final") << S("a/fin.") << true << true << S("a/fin_") << Verdict::Renamed
                                     << Finding::TrailingDotOrSpace;
        QTest::newRow("espace finale") << S("fin . ") << true << true << S("fin_") << Verdict::Renamed
                                       << Finding::TrailingDotOrSpace;
        QTest::newRow("caractère interdit") << S("a<b>|c?.txt") << true << true << S("a_b__c_.txt") << Verdict::Renamed
                                            << Finding::ForbiddenCharacter;
        // D12, ADR-0006 : « : » sous Windows = flux NTFS caché, jamais créé.
        QTest::newRow("flux NTFS") << S("a.txt:secret") << true << true << QString() << Verdict::Skipped
                                   << Finding::AlternateStream;
        QTest::newRow("flux NTFS $DATA") << S("dir/a.txt::$DATA") << true << true << QString() << Verdict::Skipped
                                         << Finding::AlternateStream;
        QTest::newRow("flux NTFS sur dossier") << S("dir:x/a.txt") << true << true << QString() << Verdict::Skipped
                                               << Finding::AlternateStream;
        QTest::newRow("flux NTFS tar windows") << S("a.txt:secret") << false << true << QString() << Verdict::Skipped
                                               << Finding::AlternateStream;
        QTest::newRow("deux-points linux") << S("a.txt:secret") << false << false << S("a.txt:secret") << Verdict::Safe
                                           << none;
        QTest::newRow("lecteur puis flux") << S("C:a.txt:secret") << true << true << QString() << Verdict::Skipped
                                           << Finding::AlternateStream;
        QTest::newRow("contrôle") << S("a\nb\x01.txt") << true << false << S("a_b_.txt") << Verdict::Renamed
                                  << Finding::ControlCharacter;
        // Rien à créer.
        QTest::newRow("vide") << QString() << true << true << QString() << Verdict::Skipped << Finding::EmptyName;
        QTest::newRow("que des ..") << S("../..") << true << true << QString() << Verdict::Skipped
                                    << Finding::EmptyName;
        QTest::newRow("trop long") << QString(256, QLatin1Char('n')) << true << true << QString() << Verdict::Skipped
                                   << Finding::NameTooLong;
        QTest::newRow("255 permis") << QString(255, QLatin1Char('n')) << true << true << QString(255, QLatin1Char('n'))
                                    << Verdict::Safe << none;
    }

    void table()
    {
        QFETCH(QString, name);
        QFETCH(bool, zip);
        QFETCH(bool, windows);
        QFETCH(QString, expected);
        QFETCH(Verdict, verdict);
        QFETCH(Finding, finding);

        PathRules rules;
        rules.backslashIsSeparator = zip;
        rules.windowsNames = windows;
        zw::ArchiveEntry e;
        e.name = name;
        const PlannedEntry p = planEntry(0, e, rules);
        QCOMPARE(p.verdict, verdict);
        if (verdict != Verdict::Skipped)
            QCOMPARE(p.relativePath(), expected);
        if (finding == Finding::EmptyName && verdict != Verdict::Skipped)
            QVERIFY(p.findings.isEmpty());
        else
            QVERIFY2(p.findings.contains(finding), qPrintable(describe(finding)));
        // Invariant central (D1) : aucun élément du chemin final ne permet de sortir.
        for (const QString &c : p.components) {
            QVERIFY(c != QLatin1String("..") && c != QLatin1String(".") && !c.isEmpty());
            QVERIFY(!c.contains(QLatin1Char('/')));
            if (zip || windows)
                QVERIFY(!c.contains(QLatin1Char('\\')));
            if (windows)
                QVERIFY(!c.contains(QLatin1Char(':')));
        }
    }

    void linksAndSpecialFilesAreNeverCreated()
    {
        for (const auto type : {zw::EntryType::Symlink, zw::EntryType::Hardlink, zw::EntryType::Special}) {
            zw::ArchiveEntry e;
            e.name = QStringLiteral("lien");
            e.type = type;
            QCOMPARE(planEntry(0, e, PathRules{}).verdict, Verdict::Skipped);
        }
    }

    void rootDirectoryEntryIsHarmless()
    {
        zw::ArchiveEntry e;
        e.name = QStringLiteral("./");
        e.type = zw::EntryType::Directory;
        const PlannedEntry p = planEntry(0, e, PathRules{});
        QCOMPARE(p.verdict, Verdict::Safe);
        QVERIFY(p.components.isEmpty());
    }

    void everyFindingHasAPlainExplanation()
    {
        for (int f = int(Finding::ParentTraversal); f <= int(Finding::NameTooLong); ++f)
            QVERIFY(!describe(Finding(f)).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TstPlanner)
#include "tst_planner.moc"
