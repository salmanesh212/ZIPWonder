// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Contrôleurs de l'interface (M7) : document d'archive, opérations, brouillon de création,
// formats proposés et mise en forme. Les archives de test sont créées dans un dossier temporaire.
#include "archive_document.h"
#include "create_draft.h"
#include "language.h"
#include "operation.h"
#include "ui_support.h"

#include "../support/archive_builder.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

using namespace zw::ui;
using zw::formats::FormatId;

class TestUiControllers : public QObject
{
    Q_OBJECT

    QTemporaryDir m_tmp;
    QString m_clean;
    QString m_trapped;

    QString path(const QString &name) const { return m_tmp.filePath(name); }

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("ZipWonder-tests"));
        QCoreApplication::setApplicationName(QStringLiteral("tst_ui_controllers"));
        Language::instance()->setCode(QStringLiteral("fr"));
        QVERIFY(m_tmp.isValid());
        m_clean = path(QStringLiteral("projet.zip"));
        QCOMPARE(zwtest::build(FormatId::Zip, m_clean,
                               {zwtest::dir(QStringLiteral("docs/")),
                                zwtest::file(QStringLiteral("docs/contrat.txt"), QByteArray(2000, 'a')),
                                zwtest::file(QStringLiteral("docs/annexes/plan.txt"), QByteArray(500, 'b')),
                                zwtest::file(QStringLiteral("images/logo.png"), zwtest::pseudoRandom(4096)),
                                zwtest::file(QStringLiteral("lisez-moi.txt"), QByteArrayLiteral("bonjour"))}),
                 QString());
        m_trapped = path(QStringLiteral("piege.zip"));
        QCOMPARE(zwtest::build(FormatId::Zip, m_trapped,
                               {zwtest::file(QStringLiteral("budget.xlsx"), QByteArrayLiteral("ok")),
                                zwtest::file(QStringLiteral("../../demarrage.bat"), QByteArrayLiteral("piege")),
                                zwtest::file(QStringLiteral("C:/Windows/hosts"), QByteArrayLiteral("piege"))}),
                 QString());
    }

    // ------------------------------------------------------------ ArchiveDocument

    void documentListsFoldersAndFiles()
    {
        ArchiveDocument doc;
        doc.open(m_clean);
        QCOMPARE(doc.state(), QStringLiteral("loading"));
        QVERIFY(doc.waitUntilLoaded());
        QCOMPARE(doc.state(), QStringLiteral("ready"));
        QCOMPARE(doc.fileCount(), 4);
        QCOMPARE(doc.unsafeCount(), 0);
        QCOMPARE(doc.flaggedCount(), 0);
        QCOMPARE(doc.formatName(), QStringLiteral("ZIP"));
        QVERIFY(doc.canExtract());
        QVERIFY(doc.canTest());
        QVERIFY(doc.capabilities().contains(QStringLiteral("extraire")));
        QCOMPARE(doc.totalSize(), qint64(2000 + 500 + 4096 + 7));

        // Racine : deux dossiers d'abord (docs, images), puis le fichier.
        auto *entries = qobject_cast<EntryTableModel *>(doc.entries());
        QCOMPARE(entries->rowCount(), 3);
        const auto name = [&](int r) { return entries->data(entries->index(r), EntryTableModel::NameRole).toString(); };
        QCOMPARE(name(0), QStringLiteral("docs"));
        QCOMPARE(name(1), QStringLiteral("images"));
        QCOMPARE(name(2), QStringLiteral("lisez-moi.txt"));
        QCOMPARE(entries->data(entries->index(0), EntryTableModel::SizeRole).toLongLong(), 2500);

        // Navigation : ouvrir « docs », puis remonter.
        doc.openRow(0);
        QCOMPARE(doc.breadcrumb(), (QStringList{QStringLiteral("projet"), QStringLiteral("docs")}));
        QCOMPARE(entries->rowCount(), 2);
        QCOMPARE(name(0), QStringLiteral("annexes"));
        doc.goUp();
        QCOMPARE(doc.breadcrumb(), QStringList{QStringLiteral("projet")});

        // Tri par taille décroissante : les dossiers restent en tête.
        doc.sortBy(QStringLiteral("size"));  // premier clic sur Taille : les plus gros d'abord
        QCOMPARE(doc.sortAscending(), false);
        QCOMPARE(name(0), QStringLiteral("images"));
        QCOMPARE(name(2), QStringLiteral("lisez-moi.txt"));

        // Recherche puis « révéler » : ouvre le dossier et sélectionne le fichier.
        const QVariantList hits = doc.search(QStringLiteral("PLAN"));
        QCOMPARE(hits.size(), 1);
        QCOMPARE(hits[0].toMap().value(QStringLiteral("folder")).toString(), QStringLiteral("docs/annexes"));
        doc.reveal(hits[0].toMap().value(QStringLiteral("key")).toInt());
        QCOMPARE(doc.breadcrumb().last(), QStringLiteral("annexes"));
        QCOMPARE(doc.details().value(QStringLiteral("name")).toString(), QStringLiteral("plan.txt"));
        QCOMPARE(doc.details().value(QStringLiteral("storedName")).toString(), QStringLiteral("docs/annexes/plan.txt"));
        QCOMPARE(doc.details().value(QStringLiteral("verdict")).toString(), QStringLiteral("safe"));
    }

    void documentFlagsUnsafeEntries()
    {
        ArchiveDocument doc;
        doc.open(m_trapped);
        QVERIFY(doc.waitUntilLoaded());
        QCOMPARE(doc.state(), QStringLiteral("ready"));
        QCOMPARE(doc.unsafeCount(), 2);
        QCOMPARE(doc.flaggedCount(), 2);
        QCOMPARE(doc.safeFileCount(), 1);
        QCOMPARE(doc.unsafeEntries().size(), 2);

        // Les entrées dangereuses sont montrées sous leur nom brut, avec une pastille, sans être
        // navigables ni rangées dans un dossier « .. ».
        auto *entries = qobject_cast<EntryTableModel *>(doc.entries());
        int risky = 0;
        for (int r = 0; r < entries->rowCount(); ++r) {
            const QModelIndex i = entries->index(r);
            QVERIFY(entries->data(i, EntryTableModel::NameRole).toString() != QStringLiteral(".."));
            if (entries->data(i, EntryTableModel::RiskRole).toInt() == 2) {
                ++risky;
                QVERIFY(!entries->data(i, EntryTableModel::BadgeRole).toString().isEmpty());
                QVERIFY(!entries->data(i, EntryTableModel::IsDirRole).toBool());
            }
        }
        QCOMPARE(risky, 2);

        doc.showFlagged();
        QVERIFY(doc.flaggedView());
        QCOMPARE(entries->rowCount(), 2);
        doc.select(0);
        QCOMPARE(doc.details().value(QStringLiteral("verdict")).toString(), QStringLiteral("unsafe"));
        QVERIFY(!doc.details().value(QStringLiteral("explanations")).toStringList().isEmpty());
    }

    void documentExplainsUnreadableFile()
    {
        const QString bad = path(QStringLiteral("abime.zip"));
        QVERIFY(zwtest::writeFile(bad, QByteArrayLiteral("PK\x03\x04 ceci n'est pas une archive complète")));
        ArchiveDocument doc;
        doc.open(bad);
        QVERIFY(doc.waitUntilLoaded());
        QCOMPARE(doc.state(), QStringLiteral("error"));
        QVERIFY(!doc.errorTitle().isEmpty());
        QVERIFY(!doc.errorAction().isEmpty());
    }

    // ------------------------------------------------------------ Operation

    void extractSafeOnlySkipsRiskyEntries()
    {
        const QString dest = path(QStringLiteral("sortie-sure"));
        QVERIFY(QDir().mkpath(dest));
        Operation op;
        QVERIFY(op.startExtract(m_trapped, dest, QStringLiteral("safeOnly"), 0, true));
        QVERIFY(op.busy());
        QVERIFY(op.waitUntilFinished());
        QCOMPARE(op.outcome(), QStringLiteral("success"));
        QVERIFY(QFileInfo::exists(dest + QStringLiteral("/budget.xlsx")));
        QVERIFY(!QFileInfo::exists(path(QStringLiteral("demarrage.bat"))));
        QVERIFY(!QFileInfo::exists(m_tmp.path() + QStringLiteral("/../demarrage.bat")));
        bool mentionsRisk = false;
        for (const QVariant &n : op.notes())
            mentionsRisk |= n.toMap().value(QStringLiteral("tone")).toString() == QStringLiteral("warn");
        QVERIFY(mentionsRisk);
        QCOMPARE(op.details().size(), 3);
    }

    void extractDefaultPolicyRefusesTrappedArchive()
    {
        const QString dest = path(QStringLiteral("sortie-refus"));
        QVERIFY(QDir().mkpath(dest));
        Operation op;
        QVERIFY(op.startExtract(m_trapped, dest, QStringLiteral("cancel"), 0, true));
        QVERIFY(op.waitUntilFinished());
        QVERIFY(op.outcome() == QStringLiteral("failed") || op.outcome() == QStringLiteral("cancelled"));
        // Dossier créé pour l'occasion et resté vide : il est retiré.
        QVERIFY(!QFileInfo::exists(dest));
    }

    void conflictIsAskedAndKeepBothWorks()
    {
        const QString dest = path(QStringLiteral("sortie-conflit"));
        QVERIFY(QDir().mkpath(dest));
        QVERIFY(zwtest::writeFile(dest + QStringLiteral("/lisez-moi.txt"), QByteArrayLiteral("ancien")));

        ArchiveDocument doc;
        doc.open(m_clean);
        QVERIFY(doc.waitUntilLoaded());
        QCOMPARE(doc.countConflicts(dest), 1);

        Operation op;
        int asked = 0;
        connect(&op, &Operation::stateChanged, this, [&] {
            if (op.state() == QStringLiteral("conflict")) {
                ++asked;
                QCOMPARE(op.conflict().value(QStringLiteral("name")).toString(), QStringLiteral("lisez-moi.txt"));
                QCOMPARE(op.conflict().value(QStringLiteral("keepBothName")).toString(), QStringLiteral("lisez-moi (2).txt"));
                QCOMPARE(op.conflict().value(QStringLiteral("expected")).toInt(), 1);
                op.answerConflict(QStringLiteral("keepBoth"), false);
            }
        });
        QVERIFY(op.startExtract(m_clean, dest, QStringLiteral("cancel"), 1));
        QVERIFY(op.waitUntilFinished());
        QCOMPARE(asked, 1);
        QCOMPARE(op.outcome(), QStringLiteral("success"));
        QCOMPARE(zwtest::readFile(dest + QStringLiteral("/lisez-moi.txt")), QByteArrayLiteral("ancien"));
        QCOMPARE(zwtest::readFile(dest + QStringLiteral("/lisez-moi (2).txt")), QByteArrayLiteral("bonjour"));
    }

    void cancelDuringConflictStopsCleanly()
    {
        const QString dest = path(QStringLiteral("sortie-arret"));
        QVERIFY(QDir().mkpath(dest));
        QVERIFY(zwtest::writeFile(dest + QStringLiteral("/lisez-moi.txt"), QByteArrayLiteral("ancien")));
        Operation op;
        connect(&op, &Operation::stateChanged, this, [&] {
            if (op.state() == QStringLiteral("conflict"))
                op.answerConflict(QStringLiteral("cancel"), false);
        });
        QVERIFY(op.startExtract(m_clean, dest, QStringLiteral("cancel"), 1));
        QVERIFY(op.waitUntilFinished());
        QCOMPARE(op.outcome(), QStringLiteral("cancelled"));
        QCOMPARE(zwtest::readFile(dest + QStringLiteral("/lisez-moi.txt")), QByteArrayLiteral("ancien"));
        // Aucun fichier temporaire laissé derrière.
        for (const QFileInfo &f : QDir(dest).entryInfoList(QDir::Files | QDir::Hidden | QDir::System))
            QVERIFY2(!f.fileName().startsWith(QLatin1Char('.')), qPrintable(f.fileName()));
    }

    void createThenVerify()
    {
        const QString src = path(QStringLiteral("a-compresser"));
        QVERIFY(QDir().mkpath(src + QStringLiteral("/sous")));
        QVERIFY(zwtest::writeFile(src + QStringLiteral("/un.txt"), QByteArray(10000, 'x')));
        QVERIFY(zwtest::writeFile(src + QStringLiteral("/sous/deux.txt"), QByteArrayLiteral("deux")));

        CreateDraft draft;
        draft.setInputs({src});
        QCOMPARE(draft.name(), QStringLiteral("a-compresser"));
        QCOMPARE(QDir::cleanPath(draft.folder()), QDir::cleanPath(m_tmp.path()));
        QCOMPARE(draft.extension(), QStringLiteral("zip"));
        QCOMPARE(draft.level(), 9);
        QVERIFY(draft.ready());
        QTRY_VERIFY(!draft.scanning());
        QCOMPARE(draft.fileCount(), 2);
        QCOMPARE(draft.totalSize(), qint64(10004));

        Operation op;
        QVERIFY(op.startCreate(draft.inputs(), draft.outputPath(), draft.formatKey(), draft.level()));
        QVERIFY(op.waitUntilFinished());
        QCOMPARE(op.outcome(), QStringLiteral("success"));
        QVERIFY(QFileInfo::exists(draft.outputPath()));
        QVERIFY(!draft.nameError().isEmpty());  // le nom est maintenant pris

        // Le résultat se rouvre et contient les deux fichiers.
        ArchiveDocument doc;
        doc.open(draft.outputPath());
        QVERIFY(doc.waitUntilLoaded());
        QCOMPARE(doc.fileCount(), 2);
    }

    void createRefusesUnsupportedFormat()
    {
        Operation op;
        QVERIFY(!op.startCreate({m_clean}, path(QStringLiteral("x.7z")), QStringLiteral("7z"), 5));
        QCOMPARE(op.state(), QStringLiteral("idle"));
    }

    void testOperationReportsIntactArchive()
    {
        Operation op;
        QVERIFY(op.startTest(m_clean, 6603));
        QVERIFY(op.waitUntilFinished());
        QCOMPARE(op.outcome(), QStringLiteral("success"));
    }

    // ------------------------------------------------------------ CreateDraft

    void draftObjectivesAndNames()
    {
        CreateDraft draft;
        draft.setInputs({m_clean, m_trapped});
        QCOMPARE(draft.contentKind(), QStringLiteral("many"));
        draft.setFormatKey(QStringLiteral("tar"));
        QCOMPARE(draft.extension(), QStringLiteral("tar"));
        QVERIFY(!draft.compresses());
        QCOMPARE(draft.level(), 0);
        draft.setObjective(QStringLiteral("share"));
        QCOMPARE(draft.formatKey(), QStringLiteral("zip"));  // partager force ZIP
        QCOMPARE(draft.level(), 6);
        draft.setObjective(QStringLiteral("fastest"));
        QCOMPARE(draft.level(), 1);
        draft.setFormatKey(QStringLiteral("7z"));  // non pris en charge : ignoré
        QCOMPARE(draft.formatKey(), QStringLiteral("zip"));
        draft.setName(QStringLiteral("mauvais:nom"));
        QVERIFY(!draft.nameError().isEmpty());
        QVERIFY(!draft.ready());
        draft.setName(QStringLiteral("   "));
        QVERIFY(!draft.nameError().isEmpty());
        draft.setName(QStringLiteral("bon nom"));
        QVERIFY(draft.nameError().isEmpty());
    }

    // ------------------------------------------------------------ formats et mise en forme

    void formatsOfferOnlyWhatExists()
    {
        Formats formats;
        QStringList keys;
        for (const QVariant &v : formats.creatable())
            keys << v.toMap().value(QStringLiteral("key")).toString();
        QVERIFY(keys.contains(QStringLiteral("zip")));
        QVERIFY(keys.contains(QStringLiteral("tar")));
        QVERIFY(!keys.contains(QStringLiteral("7z")));
        QCOMPARE(formats.classify(m_clean), QStringLiteral("supported"));
        // Un vrai en-tête 7z : reconnu, mais non pris en charge dans cette version.
        QVERIFY(zwtest::writeFile(path(QStringLiteral("x.7z")), QByteArray("7z\xBC\xAF\x27\x1C\x00\x04", 8)
                                                                    + QByteArray(64, '\0')));
        QCOMPARE(formats.classify(path(QStringLiteral("x.7z"))), QStringLiteral("unsupported"));
        QCOMPARE(formats.classify(path(QStringLiteral("notes.txt"))), QStringLiteral("unknown"));
        QVERIFY(!formats.supportedList().contains(QStringLiteral("7Z")));
    }

    void formattingIsLocalized()
    {
        QCOMPARE(Fmt::size(512), QStringLiteral("512 o"));
        QCOMPARE(Fmt::size(1024 * 1024 * 19 / 10), QStringLiteral("1,9 Mo"));
        QVERIFY(Fmt::percent(std::numeric_limits<double>::quiet_NaN()).isEmpty());
        QVERIFY(Fmt::speed(-1).isEmpty());
        QCOMPARE(Desktop::archiveBaseName(QStringLiteral("C:/x/photos.tar.gz")), QStringLiteral("photos"));
        QCOMPARE(Desktop::archiveBaseName(QStringLiteral("C:/x/v1.2.zip")), QStringLiteral("v1.2"));
        Language::instance()->setCode(QStringLiteral("en"));
        QCOMPARE(Fmt::size(1024 * 1024 * 19 / 10), QStringLiteral("1.9 MB"));
        Language::instance()->setCode(QStringLiteral("ar"));
        QVERIFY(Language::instance()->isRtl());
        QVERIFY(Fmt::number(1240).contains(QLatin1Char('1')));  // chiffres occidentaux
        Language::instance()->setCode(QStringLiteral("fr"));
    }
};

QTEST_MAIN(TestUiControllers)
#include "tst_ui_controllers.moc"
