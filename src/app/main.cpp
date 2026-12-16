// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/core/logging.h"
#include "zw/core/version.h"
#include "language.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QFileInfo>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(ZipWonder_UiPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setOrganizationName(QStringLiteral("ZipWonder"));
    QGuiApplication::setApplicationName(QStringLiteral("ZipWonder"));
    QGuiApplication::setApplicationVersion(QString::fromLatin1(zw::version::string));

    zw::log::Options logOptions;
    logOptions.directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
                           + QStringLiteral("/logs");
    if (!zw::log::install(logOptions))
        qCWarning(zw::log::lcApp) << "Journal fichier indisponible ; console seulement.";
    qCInfo(zw::log::lcApp) << "Démarrage de ZipWonder" << zw::version::string;

    // Style « Basic » : le plus neutre, entièrement redessiné par le style ZipWonder.
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    zw::ui::Language::loadFonts();

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("ZipWonder.Ui", "Main");

    // « ZipWonder archive.zip » : ouvre l'archive passée en argument (double-clic, Ouvrir avec).
    const QStringList args = QCoreApplication::arguments();
    if (args.size() > 1 && !engine.rootObjects().isEmpty()) {
        const QString path = QFileInfo(args.at(1)).absoluteFilePath();
        QMetaObject::invokeMethod(engine.rootObjects().first(), "openPath", Q_ARG(QVariant, path));
    }

    const int code = QGuiApplication::exec();
    qCInfo(zw::log::lcApp) << "Arrêt, code" << code;
    zw::log::shutdown();
    return code;
}
