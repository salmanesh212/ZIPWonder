// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "language.h"

#include "zw/core/logging.h"

#include <QCoreApplication>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlEngine>

namespace zw::ui {

namespace {
Language *g_instance = nullptr;
}

Language::Language(QObject *parent)
    : QObject(parent)
{
    m_code = systemDefault();
}

Language *Language::create(QQmlEngine *engine, QJSEngine *)
{
    Language *l = instance();
    l->m_engine = engine;
    QJSEngine::setObjectOwnership(l, QJSEngine::CppOwnership);
    return l;
}

Language *Language::instance()
{
    if (!g_instance)
        g_instance = new Language(QCoreApplication::instance());
    return g_instance;
}

QString Language::systemDefault()
{
    const QString name = QLocale::system().name().left(2);
    if (name == QLatin1String("fr") || name == QLatin1String("ar") || name == QLatin1String("en"))
        return name;
    return QStringLiteral("en");
}

void Language::loadFonts()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    for (const char *f : {"IBMPlexSans-Regular", "IBMPlexSans-Medium", "IBMPlexSans-SemiBold", "IBMPlexMono-Regular",
                          "IBMPlexMono-Medium", "IBMPlexSansArabic-Regular", "IBMPlexSansArabic-Medium",
                          "IBMPlexSansArabic-SemiBold"}) {
        if (QFontDatabase::addApplicationFont(QStringLiteral(":/zipwonder/fonts/%1.ttf").arg(QLatin1String(f))) < 0)
            qCWarning(zw::log::lcUi) << "Police non chargée :" << f;
    }
}

void Language::setCode(const QString &requested)
{
    QString code = requested.isEmpty() ? systemDefault() : requested;
    if (code != QLatin1String("fr") && code != QLatin1String("en") && code != QLatin1String("ar"))
        code = QStringLiteral("en");
    if (code == m_code && m_applied)
        return;
    m_applied = true;

    if (m_translator) {
        QCoreApplication::removeTranslator(m_translator.get());
        m_translator.reset();
    }
    if (code != QLatin1String("fr")) {
        auto t = std::make_unique<QTranslator>();
        if (t->load(QStringLiteral(":/i18n/zipwonder_%1.qm").arg(code))) {
            QCoreApplication::installTranslator(t.get());
            m_translator = std::move(t);
        } else {
            qCWarning(zw::log::lcUi) << "Traduction introuvable pour" << code;
        }
    } else {
        // Le français est la langue source ; seules ses formes du pluriel sont traduites.
        auto t = std::make_unique<QTranslator>();
        if (t->load(QStringLiteral(":/i18n/zipwonder_fr.qm"))) {
            QCoreApplication::installTranslator(t.get());
            m_translator = std::move(t);
        }
    }
    m_code = code;
    QGuiApplication::setLayoutDirection(isRtl() ? Qt::RightToLeft : Qt::LeftToRight);
    QFont font(sansFamily());
    QGuiApplication::setFont(font);
    if (m_engine)
        m_engine->retranslate();
    qCInfo(zw::log::lcUi) << "Langue de l'interface :" << code;
    emit changed();
}

QString Language::sansFamily() const
{
    // Plex Sans Arabic contient aussi l'alphabet latin, au même dessin.
    return isRtl() ? QStringLiteral("IBM Plex Sans Arabic") : QStringLiteral("IBM Plex Sans");
}

QString Language::monoFamily() const
{
    return QStringLiteral("IBM Plex Mono");
}

QVariantList Language::available() const
{
    // Chaque langue est présentée dans sa propre langue.
    return {QVariantMap{{QStringLiteral("code"), QStringLiteral("fr")}, {QStringLiteral("name"), QStringLiteral("Français")}},
            QVariantMap{{QStringLiteral("code"), QStringLiteral("en")}, {QStringLiteral("name"), QStringLiteral("English")}},
            QVariantMap{{QStringLiteral("code"), QStringLiteral("ar")},
                        {QStringLiteral("name"), QString::fromUtf8("العربية")}}};
}

QLocale Language::locale() const
{
    if (m_code == QLatin1String("fr"))
        return QLocale(QLocale::French, QLocale::France);
    if (m_code == QLatin1String("ar"))
        // Arabe, chiffres occidentaux (ceux des chemins et des tailles) : variante Maroc.
        return QLocale(QLocale::Arabic, QLocale::Morocco);
    return QLocale(QLocale::English, QLocale::UnitedStates);
}

} // namespace zw::ui
