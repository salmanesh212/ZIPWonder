// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "palette.h"

#include "zw/core/logging.h"

#include <QFile>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStyleHints>

#include <cmath>

namespace zw::ui {

namespace {

bool readScheme(const QJsonObject &object, QHash<QString, QColor> &out, QString *error)
{
    for (auto it = object.begin(); it != object.end(); ++it) {
        const QColor color = QColor::fromString(it.value().toString());
        if (!color.isValid()) {
            if (error)
                *error = QStringLiteral("couleur invalide pour le token « %1 »").arg(it.key());
            return false;
        }
        out.insert(it.key(), color);
    }
    return true;
}

double channel(double c)
{
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double luminance(const QColor &c)
{
    return 0.2126 * channel(c.redF()) + 0.7152 * channel(c.greenF()) + 0.0722 * channel(c.blueF());
}

} // namespace

bool loadTokens(const QString &path, TokenSet &out, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("impossible d'ouvrir %1").arg(path);
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (doc.isNull() || !doc.isObject()) {
        if (error)
            *error = parseError.errorString();
        return false;
    }
    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("light")).isObject() || !root.value(QStringLiteral("dark")).isObject()) {
        if (error)
            *error = QStringLiteral("les thèmes « light » et « dark » sont requis");
        return false;
    }
    TokenSet set;
    if (!readScheme(root.value(QStringLiteral("light")).toObject(), set.light, error)
        || !readScheme(root.value(QStringLiteral("dark")).toObject(), set.dark, error))
        return false;
    out = std::move(set);
    return true;
}

double contrastRatio(const QColor &a, const QColor &b)
{
    const double la = luminance(a);
    const double lb = luminance(b);
    const double hi = la > lb ? la : lb;
    const double lo = la > lb ? lb : la;
    return (hi + 0.05) / (lo + 0.05);
}

Palette::Palette(QObject *parent)
    : QObject(parent)
{
    QString error;
    m_valid = loadTokens(QString::fromLatin1(kTokensPath), m_tokens, &error);
    if (!m_valid)
        qCCritical(zw::log::lcUi) << "Tokens de couleur illisibles :" << error;
    if (auto *hints = QGuiApplication::styleHints()) {
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this] {
            if (m_mode == QLatin1String("system"))
                emit changed();
        });
    }
}

void Palette::setMode(const QString &mode)
{
    if (mode != QLatin1String("system") && mode != QLatin1String("light") && mode != QLatin1String("dark")) {
        qCWarning(zw::log::lcUi) << "Mode de thème inconnu :" << mode;
        return;
    }
    if (mode == m_mode)
        return;
    m_mode = mode;
    // Le choix est aussi transmis à Windows : sans cela, avec la barre de titre intégrée (M8), les
    // boutons réduire, agrandir et fermer resteraient noirs sur l'en-tête sombre, et inversement.
    if (auto *hints = QGuiApplication::styleHints()) {
        if (m_mode == QLatin1String("system"))
            hints->unsetColorScheme();
        else
            hints->setColorScheme(m_mode == QLatin1String("dark") ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    }
    emit changed();
}

bool Palette::isDark() const
{
    if (m_mode == QLatin1String("dark"))
        return true;
    if (m_mode == QLatin1String("light"))
        return false;
    const auto *hints = QGuiApplication::styleHints();
    return hints && hints->colorScheme() == Qt::ColorScheme::Dark;
}

QVariantMap Palette::colors() const
{
    QVariantMap map;
    const auto &scheme = isDark() ? m_tokens.dark : m_tokens.light;
    for (auto it = scheme.cbegin(); it != scheme.cend(); ++it)
        map.insert(it.key(), it.value());
    return map;
}

QColor Palette::token(const QString &name) const
{
    const auto &scheme = isDark() ? m_tokens.dark : m_tokens.light;
    const auto it = scheme.constFind(name);
    if (it == scheme.cend()) {
        qCWarning(zw::log::lcUi) << "Token de couleur inconnu :" << name;
        return {};
    }
    return it.value();
}

} // namespace zw::ui
