// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Test de fumée : la fenêtre principale se charge sans aucune erreur ni avertissement QML.
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(ZipWonder_UiPlugin)

class TestQmlSmoke : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("ZipWonder-tests"));
        QCoreApplication::setApplicationName(QStringLiteral("tst_qml_smoke"));
        QQuickStyle::setStyle(QStringLiteral("Basic"));
    }

    void mainWindowLoadsCleanly()
    {
        QQmlApplicationEngine engine;
        QList<QQmlError> warnings;
        connect(&engine, &QQmlEngine::warnings, this,
                [&](const QList<QQmlError> &w) { warnings += w; });
        engine.loadFromModule("ZipWonder.Ui", "Main");

        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QTest::qWait(50);
        for (const QQmlError &e : std::as_const(warnings))
            qWarning() << e.toString();
        QVERIFY2(warnings.isEmpty(), "la fenêtre a produit des avertissements QML");
    }
};

QTEST_MAIN(TestQmlSmoke)
#include "tst_qml_smoke.moc"
