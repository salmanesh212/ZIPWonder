// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Extractions de bout en bout sur le vrai disque : D1, D2, D5 à D8, D11 à D15, test d'acceptation 6.
#include "../support/archive_builder.h"
#include "zw/services/operations.h"

#include <QDirIterator>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

using namespace zw::services;
using zw::formats::FormatId;
using zwtest::dir;
using zwtest::file;

namespace {

QString S(const char *s)
{
    return QString::fromUtf8(s);
}

QStringList tree(const QString &root)
{
    QStringList out;
    QDirIterator it(root, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                    QDirIterator::Subdirectories);
    while (it.hasNext())
        out << QDir(root).relativeFilePath(it.next());
    out.sort();
    return out;
}

} // namespace

class TstSafeExtraction : public QObject
{
    Q_OBJECT

    QTemporaryDir m_tmp;
    int m_counter = 0;

    // Chaque cas a son bac à sable : <bac>/voisin (témoin qui doit rester vide), <bac>/bac/a.zip et
    // <bac>/bac/cible. Ainsi « ../voisin » depuis la cible ne vise pas le témoin, mais
    // « ../../voisin » le viserait : les deux profondeurs sont essayées.
    struct Case
    {
        QString archive;
        QString target;
        QString witness;
    };

    Case makeCase(FormatId format, const QList<zwtest::Spec> &specs, int level = 6)
    {
        const QString root = m_tmp.filePath(QStringLiteral("cas%1").arg(++m_counter));
        Case c{root + (format == FormatId::Zip ? S("/bac/a.zip") : S("/bac/a.tar")), root + S("/bac/cible"),
               root + S("/voisin")};
        QDir().mkpath(c.target);
        QDir().mkpath(c.witness);
        const QString err = zwtest::build(format, c.archive, specs, level);
        if (!err.isEmpty())
            qFatal("construction impossible : %s", qPrintable(err));
        return c;
    }

    static void verifyNothingOutside(const Case &c)
    {
        QStringList expected{QFileInfo(c.archive).fileName(), S("cible")};
        expected.sort();
        QStringList actual = QDir(QFileInfo(c.archive).absolutePath())
                                 .entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
        actual.sort();
        QCOMPARE(actual, expected);
        QCOMPARE(tree(c.witness), QStringList());
    }

    static ExtractReport extract(const Case &c, UnsafePolicy policy, ConflictResolver resolver = {})
    {
        ExtractOptions o;
        o.archivePath = c.archive;
        o.destination = c.target;
        o.unsafePolicy = policy;
        o.onConflict = std::move(resolver);
        zw::CancellationToken token;
        return extractArchive(o, token);
    }

    static QList<zwtest::Spec> trapped()
    {
        return {file(S("bon.txt"), "bon"),
                file(S("../voisin/evade.txt"), "evade"),
                file(S("a/../../../voisin/evade2.txt"), "evade2"),
                file(S("..\\..\\voisin\\evade3.txt"), "evade3"),
                file(S("/racine.txt"), "racine"),
                file(S("C:/Windows/system.ini"), "lecteur")};
    }

private slots:
    void initTestCase() { QVERIFY(m_tmp.isValid()); }

    // D2 : par défaut, rien n'est extrait si l'archive contient une entrée dangereuse.
    void unsafeArchiveExtractsNothingByDefault()
    {
        const Case c = makeCase(FormatId::Zip, trapped());
        const ExtractReport r = extract(c, UnsafePolicy::Cancel);
        QCOMPARE(r.status.code(), zw::ErrorCode::UnsafeArchive);
        QCOMPARE(r.unsafeCount, 5);
        QCOMPARE(r.items.size(), 5);  // la liste des entrées dangereuses, pour l'avertissement
        QCOMPARE(tree(c.target), QStringList());
        verifyNothingOutside(c);
    }

    void safeOnlySkipsRiskyEntries()
    {
        const Case c = makeCase(FormatId::Zip, trapped());
        const ExtractReport r = extract(c, UnsafePolicy::SafeOnly);
        QVERIFY2(r.status.isOk(), qPrintable(r.status.message()));
        QCOMPARE(tree(c.target), QStringList{S("bon.txt")});
        QCOMPARE(r.count(Outcome::Skipped), 5);
        verifyNothingOutside(c);
    }

    void keepInsideRewritesIntoTarget()
    {
        const Case c = makeCase(FormatId::Zip, trapped());
        const ExtractReport r = extract(c, UnsafePolicy::KeepInside);
        QVERIFY2(r.status.isOk(), qPrintable(r.status.message()));
        QCOMPARE(tree(c.target),
                 (QStringList{S("C"), S("C/Windows"), S("C/Windows/system.ini"), S("bon.txt"), S("racine.txt"),
                              S("voisin"), S("voisin/evade.txt"), S("voisin/evade2.txt"), S("voisin/evade3.txt")}));
        QCOMPARE(r.count(Outcome::Renamed), 5);  // chaque réécriture est signalée
        QCOMPARE(zwtest::readFile(c.target + S("/voisin/evade.txt")), QByteArray("evade"));
        verifyNothingOutside(c);
    }

    void tarTraversalIsRefusedToo()
    {
        const Case c = makeCase(FormatId::Tar, {file(S("../../voisin/t.txt"))});
        QCOMPARE(extract(c, UnsafePolicy::Cancel).status.code(), zw::ErrorCode::UnsafeArchive);
        verifyNothingOutside(c);
    }

    // D12 : les liens ne sont jamais créés, même pour y écrire ensuite à travers.
    void linksAreSkippedAndReported()
    {
        const Case c = makeCase(FormatId::Tar, {zwtest::link(S("lien"), S("../../voisin")), file(S("lien/x.txt"), "x")});
        const ExtractReport r = extract(c, UnsafePolicy::Cancel);
        QVERIFY2(r.status.isOk(), qPrintable(r.status.message()));
        QCOMPARE(r.count(Outcome::Skipped), 1);
        QVERIFY(QFileInfo(c.target + S("/lien")).isDir());  // un vrai dossier, pas un lien
        QVERIFY(!QFileInfo(c.target + S("/lien")).isSymLink());
        verifyNothingOutside(c);
    }

#ifdef Q_OS_WIN
    // Une jonction déjà présente dans la cible ne doit jamais être traversée.
    void existingJunctionIsNotFollowed()
    {
        const Case c = makeCase(FormatId::Zip, {file(S("passage/piege.txt"), "piege"), file(S("ok.txt"), "ok")});
        QProcess mk;
        mk.start(S("cmd.exe"), {S("/c"), S("mklink"), S("/J"), QDir::toNativeSeparators(c.target + S("/passage")),
                                QDir::toNativeSeparators(c.witness)});
        QVERIFY(mk.waitForFinished(10000));
        QCOMPARE(mk.exitCode(), 0);
        const ExtractReport r = extract(c, UnsafePolicy::Cancel);
        QCOMPARE(r.count(Outcome::Failed), 1);
        QCOMPARE(r.count(Outcome::Written), 1);
        QVERIFY(!QFileInfo::exists(c.witness + S("/piege.txt")));
        QVERIFY(QDir().rmdir(c.target + S("/passage")));  // supprime la jonction, pas sa cible
        verifyNothingOutside(c);
    }

    // D15 : noms réservés et invalides.
    void windowsNamesAreMadeSafe()
    {
        const Case c = makeCase(FormatId::Tar, {file(S("CON.txt")), file(S("aux")), file(S("fin. ")),
                                                file(S("a\\b.txt"))});
        const ExtractReport r = extract(c, UnsafePolicy::Cancel);
        QVERIFY2(r.status.isOk(), qPrintable(r.status.message()));
        QCOMPARE(tree(c.target), (QStringList{S("CON_.txt"), S("a_b.txt"), S("aux_"), S("fin_")}));
        QCOMPARE(r.count(Outcome::Renamed), 4);
    }

    // D12, ADR-0006 : « nom:flux » viserait un flux NTFS caché. L'entrée est ignorée et signalée,
    // le fichier visible du même nom reste intact et sans flux ajouté.
    void alternateStreamsAreSkipped()
    {
        const Case c = makeCase(FormatId::Zip, {file(S("doc.txt"), "visible"), file(S("doc.txt:secret"), "cache"),
                                                file(S("dos:flux/x.txt"), "x"), file(S("ok.txt"), "ok")});
        const ExtractReport r = extract(c, UnsafePolicy::Cancel);
        QVERIFY2(r.status.isOk(), qPrintable(r.status.message()));
        QCOMPARE(r.count(Outcome::Skipped), 2);
        QCOMPARE(r.count(Outcome::Written), 2);
        QCOMPARE(tree(c.target), (QStringList{S("doc.txt"), S("ok.txt")}));
        QCOMPARE(zwtest::readFile(c.target + S("/doc.txt")), QByteArray("visible"));
        QVERIFY(!QFileInfo::exists(c.target + S("/doc.txt:secret")));
        verifyNothingOutside(c);
    }

    // D13 : la marque « venu d'Internet » est recopiée sur chaque fichier extrait.
    void markOfTheWebIsPropagated()
    {
        const Case c = makeCase(FormatId::Zip, {file(S("doc.txt")), file(S("d/macro.js"))});
        const QByteArray zone("[ZoneTransfer]\r\nZoneId=3\r\n");
        QVERIFY(zwtest::writeFile(c.archive + S(":Zone.Identifier"), zone));
        QVERIFY(extract(c, UnsafePolicy::Cancel).status.isOk());
        QCOMPARE(zwtest::readFile(c.target + S("/doc.txt:Zone.Identifier")), zone);
        QCOMPARE(zwtest::readFile(c.target + S("/d/macro.js:Zone.Identifier")), zone);
    }
#endif

    // D8 : la date d'origine est conservée, pour les fichiers comme pour les dossiers.
    void modificationTimesArePreserved()
    {
        const Case c = makeCase(FormatId::Tar, {dir(S("d")), file(S("d/f.txt"))});
        QVERIFY(extract(c, UnsafePolicy::Cancel).status.isOk());
        QCOMPARE(QFileInfo(c.target + S("/d/f.txt")).lastModified().toUTC(), file({}).modified);
        QCOMPARE(QFileInfo(c.target + S("/d")).lastModified().toUTC(), dir({}).modified);
    }

    // D5 à D7 : conflits.
    void conflictsKeepBothByDefault()
    {
        const Case c = makeCase(FormatId::Zip, {file(S("rapport.pdf"), "nouveau"), file(S("RAPPORT.pdf"), "casse")});
        QVERIFY(zwtest::writeFile(c.target + S("/rapport.pdf"), "ancien"));
        const ExtractReport r = extract(c, UnsafePolicy::Cancel);
        QVERIFY(r.status.isOk());
        QCOMPARE(zwtest::readFile(c.target + S("/rapport.pdf")), QByteArray("ancien"));
        QCOMPARE(zwtest::readFile(c.target + S("/rapport (2).pdf")), QByteArray("nouveau"));
#ifdef Q_OS_WIN
        // Windows ne distingue pas les majuscules : « RAPPORT.pdf » est le même nom.
        QCOMPARE(zwtest::readFile(c.target + S("/RAPPORT (3).pdf")), QByteArray("casse"));
        QCOMPARE(r.count(Outcome::KeptBoth), 2);
#endif
    }

    void conflictChoicesAndApplyToAll()
    {
        const Case c = makeCase(FormatId::Zip,
                                {file(S("a.txt"), "A2"), file(S("b.txt"), "B2"), file(S("c.txt"), "C2")});
        for (const char *n : {"/a.txt", "/b.txt", "/c.txt"})
            zwtest::writeFile(c.target + S(n), "old");
        int asked = 0;
        const ExtractReport r = extract(c, UnsafePolicy::Cancel, [&](const ConflictQuestion &q, bool *all) {
            ++asked;
            // D6 : les deux versions sont décrites.
            if (q.existing.size != 3 || q.incomingSize != 2)
                return ConflictChoice::Cancel;
            if (q.relativePath == QLatin1String("a.txt"))
                return ConflictChoice::Skip;
            *all = true;
            return ConflictChoice::Replace;
        });
        QVERIFY2(r.status.isOk(), qPrintable(r.status.message()));
        QCOMPARE(asked, 2);  // « appliquer à tous » : c.txt n'est pas redemandé
        QCOMPARE(zwtest::readFile(c.target + S("/a.txt")), QByteArray("old"));
        QCOMPARE(zwtest::readFile(c.target + S("/b.txt")), QByteArray("B2"));
        QCOMPARE(zwtest::readFile(c.target + S("/c.txt")), QByteArray("C2"));
        QCOMPARE(r.count(Outcome::Replaced), 2);
    }

    void conflictCancelStopsEverything()
    {
        const Case c = makeCase(FormatId::Zip, {file(S("a.txt")), file(S("z.txt"))});
        zwtest::writeFile(c.target + S("/a.txt"), "old");
        const ExtractReport r = extract(c, UnsafePolicy::Cancel,
                                        [](const ConflictQuestion &, bool *) { return ConflictChoice::Cancel; });
        QCOMPARE(r.status.code(), zw::ErrorCode::Cancelled);
        QCOMPARE(tree(c.target), QStringList{S("a.txt")});
    }

    // D14 et test d'acceptation 6 : une annulation ne laisse aucun fichier partiel.
    void cancellationLeavesNoPartialFile()
    {
        const Case c = makeCase(FormatId::Zip,
                                {file(S("petit.txt")), file(S("gros.bin"), zwtest::pseudoRandom(4 * 1024 * 1024))});
        zw::CancellationToken token;
        bool sawPartial = false;
        zw::ProgressReporter progress(
            [&](const zw::Progress &p) {
                if (p.currentName == QLatin1String("gros.bin") && p.bytesDone > 100000 && !token.isCancelled()) {
                    // Pendant l'écriture, seul un fichier temporaire existe, jamais « gros.bin ».
                    sawPartial = QDir(c.target).entryList({S("*.zwpart")}, QDir::Files | QDir::Hidden).size() == 1
                                 && !QFileInfo::exists(c.target + S("/gros.bin"));
                    token.cancel();
                }
            },
            0);
        ExtractOptions o;
        o.archivePath = c.archive;
        o.destination = c.target;
        const ExtractReport r = extractArchive(o, token, &progress);
        QCOMPARE(r.status.code(), zw::ErrorCode::Cancelled);
        QVERIFY(sawPartial);
        QCOMPARE(tree(c.target), QStringList{S("petit.txt")});  // complet, et rien d'autre
    }

    void corruptEntryIsReportedAndRemoved()
    {
        const Case c = makeCase(FormatId::Zip, {file(S("ok.txt"), "ok"), file(S("abime.txt"), "CONTENU-INTACT-ABCDEFGH")},
                                0);
        QByteArray bytes = zwtest::readFile(c.archive);
        const qsizetype at = bytes.indexOf("CONTENU-INTACT");
        QVERIFY(at > 0);
        bytes[at + 2] = '#';
        zwtest::writeFile(c.archive, bytes);
        const ExtractReport r = extract(c, UnsafePolicy::Cancel);
        QVERIFY(!r.status.isOk());
        QCOMPARE(r.count(Outcome::Failed), 1);
        QCOMPARE(tree(c.target), QStringList{S("ok.txt")});

        zw::CancellationToken token;
        const TestReport t = testArchive(c.archive, token);
        QCOMPARE(t.status.code(), zw::ErrorCode::ChecksumMismatch);
        QCOMPARE(t.failures.size(), 1);
        QCOMPARE(t.entriesChecked, 2);
    }

    void missingDestinationIsRefused()
    {
        const Case c = makeCase(FormatId::Zip, {file(S("a.txt"))});
        ExtractOptions o;
        o.archivePath = c.archive;
        o.destination = c.target + S("/absent");
        zw::CancellationToken token;
        QCOMPARE(extractArchive(o, token).status.code(), zw::ErrorCode::NotFound);
    }

    // ---- Création ----
    void createAndExtractRoundTrip_data()
    {
        QTest::addColumn<int>("format");
        QTest::newRow("zip") << int(FormatId::Zip);
        QTest::newRow("tar") << int(FormatId::Tar);
        QTest::newRow("tar.gz") << int(FormatId::TarGzip);
        QTest::newRow("tar.bz2") << int(FormatId::TarBzip2);
    }
    void createAndExtractRoundTrip()
    {
        QFETCH(int, format);
        const QString root = m_tmp.filePath(S("creation%1").arg(format));
        QDir().mkpath(root + S("/source/sous dossier/vide"));
        zwtest::writeFile(root + S("/source/a.txt"), "a");
        zwtest::writeFile(root + S("/source/sous dossier/b.bin"), zwtest::pseudoRandom(100000));
        CreateOptions o;
        o.inputs = {root + S("/source")};
        o.format = FormatId(format);
        o.outputPath = suggestArchiveName(o.inputs, S("arc"));
        QCOMPARE(QFileInfo(o.outputPath).fileName(), S("source.arc"));
        zw::CancellationToken token;
        const CreateReport cr = createArchive(o, token);
        QVERIFY2(cr.status.isOk(), qPrintable(cr.status.message()));
        QCOMPARE(cr.files, 2);
        QCOMPARE(cr.directories, 3);
        const TestReport t = testArchive(o.outputPath, token);
        QVERIFY2(t.status.isOk(), qPrintable(t.status.message()));

        QDir().mkpath(root + S("/sortie"));
        ExtractOptions e;
        e.archivePath = o.outputPath;
        e.destination = root + S("/sortie");
        const ExtractReport er = extractArchive(e, token);
        QVERIFY2(er.status.isOk(), qPrintable(er.status.message()));
        QCOMPARE(tree(root + S("/sortie/source")), tree(root + S("/source")));
        QCOMPARE(zwtest::readFile(root + S("/sortie/source/sous dossier/b.bin")), zwtest::pseudoRandom(100000));
        // La création ne laisse aucun fichier temporaire.
        QCOMPARE(QDir(root).entryList({S("*.zwpart")}, QDir::Files | QDir::Hidden), QStringList());
    }

    void createRefusesToOverwrite()
    {
        const QString root = m_tmp.filePath(S("ecrasement"));
        QDir().mkpath(root);
        zwtest::writeFile(root + S("/f.txt"), "f");
        zwtest::writeFile(root + S("/f.zip"), "existant");
        CreateOptions o;
        o.inputs = {root + S("/f.txt")};
        o.outputPath = root + S("/f.zip");
        zw::CancellationToken token;
        QCOMPARE(createArchive(o, token).status.code(), zw::ErrorCode::AlreadyExists);
        QCOMPARE(zwtest::readFile(root + S("/f.zip")), QByteArray("existant"));
    }

    // D11 : nom proposé pour une archive rapide.
    void quickArchiveNames()
    {
        const QString root = m_tmp.filePath(S("noms"));
        QDir().mkpath(root + S("/Photos"));
        zwtest::writeFile(root + S("/rapport.final.pdf"), "x");
        zwtest::writeFile(root + S("/b.txt"), "x");
        const auto name = [&](const QStringList &in) { return QFileInfo(suggestArchiveName(in, S("zip"))).fileName(); };
        QCOMPARE(name({root + S("/rapport.final.pdf")}), S("rapport.final.zip"));
        QCOMPARE(name({root + S("/Photos")}), S("Photos.zip"));
        QCOMPARE(name({root + S("/Photos"), root + S("/b.txt")}), S("noms.zip"));
        zwtest::writeFile(root + S("/Photos.zip"), "x");
        zwtest::writeFile(root + S("/Photos (2).zip"), "x");
        QCOMPARE(name({root + S("/Photos")}), S("Photos (3).zip"));
    }
};

QTEST_GUILESS_MAIN(TstSafeExtraction)
#include "tst_safe_extraction.moc"
