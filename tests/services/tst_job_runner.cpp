// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/services/job_runner.h"

#include <QSignalSpy>
#include <QTest>

#include <atomic>

using zw::services::JobRunner;

class TstJobRunner : public QObject
{
    Q_OBJECT

private slots:
    void runsOffTheMainThreadAndReportsProgress()
    {
        JobRunner runner;
        QSignalSpy progress(&runner, &JobRunner::progressChanged);
        QSignalSpy finished(&runner, &JobRunner::finished);
        std::atomic<bool> otherThread{false};
        QThread *const mainThread = QThread::currentThread();
        QVERIFY(runner.start([&](const zw::CancellationToken &, zw::ProgressReporter &r) {
            otherThread = QThread::currentThread() != mainThread;
            for (int i = 0; i <= 100; ++i) {
                zw::Progress p;
                p.bytesDone = i;
                p.bytesTotal = 100;
                r.update(p, i == 0 || i == 100);
                QThread::msleep(2);
            }
        }));
        // Un seul travail à la fois.
        QVERIFY(!runner.start([](const zw::CancellationToken &, zw::ProgressReporter &) {}));
        QVERIFY(finished.wait(10000));
        QVERIFY(otherThread);
        // Limité à 30 envois par seconde : bien moins que les 101 mises à jour.
        QVERIFY2(progress.size() >= 2 && progress.size() < 60, qPrintable(QString::number(progress.size())));
        QCOMPARE(progress.last().at(0).value<zw::Progress>().bytesDone, 100);
    }

    void cancelStopsTheWork()
    {
        JobRunner runner;
        QSignalSpy finished(&runner, &JobRunner::finished);
        std::atomic<int> loops{0};
        runner.start([&](const zw::CancellationToken &t, zw::ProgressReporter &) {
            while (t.checkpoint()) {
                ++loops;
                QThread::msleep(1);
            }
        });
        QTest::qWait(50);
        runner.cancel();
        QVERIFY(finished.wait(5000));
        QVERIFY(loops > 0);
    }

    void pauseHoldsTheWork()
    {
        JobRunner runner;
        QSignalSpy finished(&runner, &JobRunner::finished);
        std::atomic<int> loops{0};
        runner.start([&](const zw::CancellationToken &t, zw::ProgressReporter &) {
            while (t.checkpoint()) {
                ++loops;
                QThread::msleep(1);
            }
        });
        QTest::qWait(30);
        runner.setPaused(true);
        QTest::qWait(30);
        const int frozen = loops;
        QTest::qWait(150);
        QVERIFY(loops - frozen <= 1);  // aucun progrès pendant la pause
        runner.setPaused(false);
        QTRY_VERIFY(loops > frozen + 5);
        runner.setPaused(true);
        runner.cancel();  // l'annulation débloque aussi une pause
        QVERIFY(finished.wait(5000));
    }

    void destructorCancelsAndWaits()
    {
        std::atomic<bool> ended{false};
        {
            JobRunner runner;
            runner.start([&](const zw::CancellationToken &t, zw::ProgressReporter &) {
                while (t.checkpoint())
                    QThread::msleep(1);
                ended = true;
            });
            QTest::qWait(20);
        }
        QVERIFY(ended);
    }
};

QTEST_MAIN(TstJobRunner)
#include "tst_job_runner.moc"
