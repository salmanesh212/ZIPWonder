// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// Captures d'écran de l'application réelle (pas de maquettes) : accueil, archive, dialogues,
// en thème clair et sombre, en français, anglais et arabe. Les archives d'exemple sont créées
// dans un dossier temporaire ; les images vont dans le dossier passé en argument.
//
//   zw_screens.exe <dossier de sortie> [fr|en|ar ...]
#include "archive_document.h"
#include "language.h"
#include "palette.h"

#include "../support/archive_builder.h"

#include <QDir>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(ZipWonder_UiPlugin)

using zw::formats::FormatId;

namespace {

QString g_out;
QQuickWindow *g_window = nullptr;
QObject *g_root = nullptr;

void settle(int ms = 450)
{
    QTest::qWait(ms);
}

void shot(const QString &name)
{
    settle();
    const QImage image = g_window->grabWindow();
    const QString file = QDir(g_out).filePath(name + QStringLiteral(".png"));
    if (!image.save(file))
        qWarning() << "Capture impossible :" << file;
    else
        qInfo().noquote() << "capture" << file;
}

QObject *find(const char *name)
{
    return g_root->findChild<QObject *>(QString::fromLatin1(name));
}

void call(QObject *o, const char *method, const QVariant &arg = {})
{
    if (arg.isValid())
        QMetaObject::invokeMethod(o, method, Q_ARG(QVariant, arg));
    else
        QMetaObject::invokeMethod(o, method);
}

void closePopups()
{
    for (const char *n : {"extractDialog", "unsafeDialog", "createDialog", "resultDialog", "commandPalette", "settings"})
        call(find(n), "close");
    settle(250);
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ZipWonder-screens"));
    QCoreApplication::setApplicationName(QStringLiteral("zw_screens"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    zw::ui::Language::loadFonts();

    const QStringList args = app.arguments();
    g_out = args.value(1, QStringLiteral("screenshots"));
    QDir().mkpath(g_out);
    QStringList languages = args.mid(2);
    if (languages.isEmpty())
        languages = {QStringLiteral("fr"), QStringLiteral("en"), QStringLiteral("ar")};

    // Archives d'exemple.
    QTemporaryDir tmp;
    const QString archive = tmp.filePath(QStringLiteral("projet-client.zip"));
    const QByteArray text = QByteArray("Contrat de prestation.\n").repeated(4000);
    QString error = zwtest::build(
        FormatId::Zip, archive,
        {zwtest::dir(QStringLiteral("contrats/")), zwtest::file(QStringLiteral("contrats/contrat-2026.pdf"), text),
         zwtest::file(QStringLiteral("contrats/avenant.pdf"), text.left(30000)),
         zwtest::file(QStringLiteral("images/facade.jpg"), zwtest::pseudoRandom(900000, 1)),
         zwtest::file(QStringLiteral("images/plan-masse.png"), zwtest::pseudoRandom(420000, 2)),
         zwtest::file(QStringLiteral("sources/devis.xlsx"), text.left(60000)),
         zwtest::file(QStringLiteral("budget.xlsx"), text.left(41000)),
         zwtest::file(QStringLiteral("lisez-moi.txt"), QByteArrayLiteral("Bonjour !")),
         zwtest::file(QStringLiteral("../../Users/Public/demarrage.bat"), QByteArrayLiteral("echo piege")),
         zwtest::file(QStringLiteral("C:/Windows/System32/drivers/etc/hosts"), QByteArrayLiteral("piege"))});
    const QString big = tmp.filePath(QStringLiteral("photos-2026.zip"));
    if (error.isEmpty())
        error = zwtest::build(FormatId::Zip, big,
                              {zwtest::file(QStringLiteral("photos/IMG_4821.jpg"), zwtest::pseudoRandom(160 << 20, 3)),
                               zwtest::file(QStringLiteral("budget.xlsx"), text.left(48000))},
                              1);
    const QString toCompress = tmp.filePath(QStringLiteral("Projet client"));
    QDir().mkpath(toCompress + QStringLiteral("/images"));
    zwtest::writeFile(toCompress + QStringLiteral("/devis.xlsx"), text);
    zwtest::writeFile(toCompress + QStringLiteral("/images/plan.png"), zwtest::pseudoRandom(200000, 4));
    if (!error.isEmpty()) {
        qCritical() << "Archives d'exemple :" << error;
        return 1;
    }

    // Archives récentes d'exemple (réglages propres à cet outil).
    QSettings settings;
    settings.clear();
    const QDateTime now = QDateTime::currentDateTime();
    settings.setValue(QStringLiteral("recent/archives"),
                      QVariantList{QVariantMap{{QStringLiteral("path"), archive}, {QStringLiteral("format"), QStringLiteral("ZIP")},
                                               {QStringLiteral("flagged"), 2}, {QStringLiteral("opened"), now.addDays(-1)}},
                                   QVariantMap{{QStringLiteral("path"), big}, {QStringLiteral("format"), QStringLiteral("ZIP")},
                                               {QStringLiteral("flagged"), 0}, {QStringLiteral("opened"), now.addDays(-6)}}});
    settings.sync();

    QQmlApplicationEngine engine;
    engine.loadFromModule("ZipWonder.Ui", "Main");
    if (engine.rootObjects().isEmpty())
        return 2;
    g_root = engine.rootObjects().first();
    g_window = qobject_cast<QQuickWindow *>(g_root);
    g_window->resize(1200, 760);
    if (!QTest::qWaitForWindowExposed(g_window))
        return 3;
    auto *palette = engine.singletonInstance<zw::ui::Palette *>("ZipWonder.Ui", "Palette");
    QObject *doc = find("doc");
    QObject *op = find("op");
    QObject *draft = find("draft");

    const QString destination = tmp.filePath(QStringLiteral("Documents"));
    QDir().mkpath(destination);

    for (const QString &theme : {QStringLiteral("light"), QStringLiteral("dark")}) {
        for (const QString &lang : languages) {
            palette->setMode(theme);
            zw::ui::Language::instance()->setCode(lang);
            const QString p = lang + QLatin1Char('-') + theme + QLatin1Char('-');
            closePopups();
            call(doc, "close");
            g_window->resize(1200, 760);
            shot(p + QStringLiteral("01-accueil"));

            // Archive avec deux entrées piégées, la seconde sélectionnée.
            call(g_root, "openPath", archive);
            QMetaObject::invokeMethod(doc, "waitUntilLoaded", Q_ARG(int, 10000));
            QMetaObject::invokeMethod(doc, "showFlagged");
            QMetaObject::invokeMethod(doc, "goToCrumb", Q_ARG(int, 0));
            int hosts = -1;
            auto *entries = doc->property("entries").value<QObject *>();
            auto *model = qobject_cast<QAbstractItemModel *>(entries);
            for (int r = 0; r < model->rowCount(); ++r)
                if (model->data(model->index(r, 0), zw::ui::EntryTableModel::StoredNameRole).toString().endsWith(QStringLiteral("hosts")))
                    hosts = r;
            QMetaObject::invokeMethod(doc, "select", Q_ARG(int, hosts));
            shot(p + QStringLiteral("02-archive"));

            // Extraction : destination, puis avertissement.
            QMetaObject::invokeMethod(g_root, "extract");
            shot(p + QStringLiteral("03-extraire"));
            call(find("extractDialog"), "close");
            QObject *unsafe = find("unsafeDialog");
            unsafe->setProperty("destination", destination + QStringLiteral("/projet-client"));
            call(unsafe, "open");
            shot(p + QStringLiteral("04-avertissement"));
            call(unsafe, "close");

            // Palette de commandes.
            call(find("commandPalette"), "open");
            settle(200);
            g_root->findChild<QObject *>(QStringLiteral("paletteInput"))->setProperty("text", QStringLiteral("bud"));
            shot(p + QStringLiteral("05-palette"));
            call(find("commandPalette"), "close");

            // Création d'archive.
            call(doc, "close");
            QMetaObject::invokeMethod(draft, "setInputs", Q_ARG(QVariantList, QVariantList{toCompress}));
            call(find("createDialog"), "open");
            settle(600);
            shot(p + QStringLiteral("06-compresser"));
            call(find("createDialog"), "close");

            // Progression (mise en pause pour une capture stable), conflit, puis résultat.
            const QString out = tmp.filePath(QStringLiteral("extraction-") + p);
            QDir(out).removeRecursively();
            QDir().mkpath(out);
            zwtest::writeFile(out + QStringLiteral("/budget.xlsx"), QByteArrayLiteral("version locale"));
            call(g_root, "openPath", big);
            QMetaObject::invokeMethod(doc, "waitUntilLoaded", Q_ARG(int, 10000));
            QMetaObject::invokeMethod(op, "startExtract", Q_ARG(QString, big), Q_ARG(QString, out),
                                      Q_ARG(QString, QStringLiteral("cancel")), Q_ARG(int, 1), Q_ARG(bool, false));
            for (int i = 0; i < 400 && op->property("fraction").toDouble() < 0.35
                            && op->property("state").toString() == QStringLiteral("running");
                 ++i)
                QTest::qWait(5);
            if (op->property("state").toString() == QStringLiteral("running"))
                QMetaObject::invokeMethod(op, "pause");
            shot(p + QStringLiteral("07-progression"));
            QMetaObject::invokeMethod(op, "resume");
            for (int i = 0; i < 600 && op->property("state").toString() != QStringLiteral("conflict")
                            && op->property("state").toString() != QStringLiteral("finished");
                 ++i)
                QTest::qWait(50);
            if (op->property("state").toString() == QStringLiteral("conflict")) {
                shot(p + QStringLiteral("08-conflit"));
                QMetaObject::invokeMethod(op, "answerConflict", Q_ARG(QString, QStringLiteral("keepBoth")), Q_ARG(bool, false));
            }
            QMetaObject::invokeMethod(op, "waitUntilFinished", Q_ARG(int, 60000));
            shot(p + QStringLiteral("09-resultat"));
            call(find("resultDialog"), "close");

            // Réglages.
            call(doc, "close");
            call(find("settings"), "open");
            shot(p + QStringLiteral("10-reglages"));
            call(find("settings"), "close");

            // Fenêtre étroite (redimensionnement).
            call(g_root, "openPath", archive);
            QMetaObject::invokeMethod(doc, "waitUntilLoaded", Q_ARG(int, 10000));
            g_window->resize(760, 620);
            shot(p + QStringLiteral("11-archive-etroite"));
            g_window->resize(1200, 760);
        }
    }
    settings.clear();
    return 0;
}
