// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/core/logging.h"
#include "zw/core/version.h"
#include "language.h"
#include "launch_request.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(ZipWonder_UiPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    // Tests automatiques (tests/shell/tst_shell_com) : réglages, archives récentes et journaux à part,
    // pour ne jamais toucher au profil réel de l'utilisateur.
    const bool testProfile = qEnvironmentVariableIsSet("ZIPWONDER_TEST_PROFILE");
    QGuiApplication::setOrganizationName(testProfile ? QStringLiteral("ZipWonder-tests") : QStringLiteral("ZipWonder"));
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

    // Action demandée par la ligne de commande : double-clic sur une archive, ou menu contextuel de
    // l'Explorateur (« Compresser avec ZipWonder », « Extraire ici »…). Voir launch_request.h.
    const zw::ui::LaunchRequest request = zw::ui::parseLaunchRequest(QCoreApplication::arguments());
    if (!request.error.isEmpty())
        qCWarning(zw::log::lcApp) << "Ligne de commande :" << request.error;
    if (request.action != zw::ui::LaunchRequest::Action::None && !engine.rootObjects().isEmpty()) {
        // Les chemins ne sont pas journalisés : seulement l'action et le nombre d'éléments.
        qCInfo(zw::log::lcApp) << "Action" << request.actionName() << "sur" << request.paths.size() << "élément(s)";
        QMetaObject::invokeMethod(engine.rootObjects().first(), "runShellTask",
                                  Q_ARG(QVariant, request.actionName()), Q_ARG(QVariant, request.paths));
    }

    const int code = QGuiApplication::exec();
    qCInfo(zw::log::lcApp) << "Arrêt, code" << code;
    zw::log::shutdown();
    return code;
}
