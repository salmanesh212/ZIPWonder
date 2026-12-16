// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Robustesse : des archives valides sont abîmées au hasard (de façon reproductible) puis relues.
// Le résultat peut être une erreur, mais jamais un plantage, un blocage ou une écriture hors du dossier.
// À lancer aussi avec AddressSanitizer (préréglage msvc-asan) pour détecter les accès mémoire invalides.
#include "../support/archive_builder.h"
#include "zw/services/operations.h"

#include <QDirIterator>
#include <QTemporaryDir>
#include <QTest>

using namespace zw::formats;

class TstRobustness : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

private slots:
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    void mutatedArchivesNeverCrash_data()
    {
        QTest::addColumn<int>("format");
        QTest::newRow("zip") << int(FormatId::Zip);
        QTest::newRow("tar") << int(FormatId::Tar);
        QTest::newRow("tar.gz") << int(FormatId::TarGzip);
        QTest::newRow("tar.bz2") << int(FormatId::TarBzip2);
    }

    void mutatedArchivesNeverCrash()
    {
        QFETCH(int, format);
        const QString original = m_dir.filePath(QStringLiteral("orig-%1").arg(format));
        const QList<zwtest::Spec> specs = {zwtest::dir(QStringLiteral("d")),
                                           zwtest::file(QStringLiteral("d/a.txt"), QByteArray("abc").repeated(300)),
                                           zwtest::file(QString(150, QLatin1Char('n')), zwtest::pseudoRandom(3000)),
                                           zwtest::file(QStringLiteral("é.bin"), zwtest::pseudoRandom(20000, 9))};
        QCOMPARE(zwtest::build(FormatId(format), original, specs), QString());
        const QByteArray pristine = zwtest::readFile(original);

        quint32 seed = 1234u + static_cast<quint32>(format);
        const auto next = [&seed] {
            seed = seed * 1664525u + 1013904223u;
            return seed >> 8;
        };
        const int iterations = 250;
        int refused = 0;
        for (int i = 0; i < iterations; ++i) {
            QByteArray bytes = pristine;
            switch (i % 3) {
            case 0:  // quelques octets remplacés
                for (int k = 0; k < 1 + int(next() % 8); ++k)
                    bytes[qsizetype(next() % quint32(bytes.size()))] = char(next() & 0xFF);
                break;
            case 1:  // fichier coupé
                bytes.truncate(qsizetype(next() % quint32(bytes.size())));
                break;
            default:  // un bloc recopié ailleurs
            {
                const qsizetype from = qsizetype(next() % quint32(bytes.size()));
                const qsizetype to = qsizetype(next() % quint32(bytes.size()));
                const qsizetype len = qMin<qsizetype>(qsizetype(next() % 600), bytes.size() - qMax(from, to));
                if (len > 0)
                    bytes.replace(to, len, bytes.mid(from, len));
            }
            }
            const QString mutated = m_dir.filePath(QStringLiteral("m-%1-%2").arg(format).arg(i));
            QVERIFY(zwtest::writeFile(mutated, bytes));

            QList<zwtest::Listed> listed;
            const zw::Status s = zwtest::readAll(FormatRegistry::detect(mutated), mutated, listed);
            bool ok = s.isOk();
            for (const auto &l : listed)
                ok = ok && l.dataStatus.isOk();
            refused += ok ? 0 : 1;

            // Une extraction complète doit aussi rester sûre, quoi que contienne l'archive abîmée.
            if (i % 10 == 0) {
                const QString target = m_dir.filePath(QStringLiteral("x-%1-%2/cible").arg(format).arg(i));
                QDir().mkpath(target);
                zw::services::ExtractOptions o;
                o.archivePath = mutated;
                o.destination = target;
                o.unsafePolicy = zw::services::UnsafePolicy::KeepInside;
                zw::CancellationToken token;
                (void)zw::services::extractArchive(o, token);
                QCOMPARE(QDir(target + QStringLiteral("/..")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot),
                         QStringList{QStringLiteral("cible")});
                QDirIterator it(target, {QStringLiteral("*.zwpart")}, QDir::Files | QDir::Hidden,
                                QDirIterator::Subdirectories);
                QVERIFY2(!it.hasNext(), "fichier temporaire oublié");
            }
            QFile::remove(mutated);
        }
        qInfo("%d archives abîmées sur %d ont été refusées ou signalées", refused, iterations);
        if (FormatId(format) == FormatId::Tar) {
            // TAR simple ne protège que ses en-têtes : un octet changé dans un contenu est indétectable
            // par nature. Seule l'absence de plantage est exigée ici.
            return;
        }
        // ZIP (CRC par fichier), gzip et bzip2 (CRC du flux) : presque tous les dégâts sont détectés.
        QVERIFY2(refused >= iterations * 95 / 100, qPrintable(QString::number(refused)));
    }
};

QTEST_GUILESS_MAIN(TstRobustness)
#include "tst_robustness.moc"
