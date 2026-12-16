// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Palette Signal exposée à QML sous le nom « Palette ».
//
// Les couleurs viennent de design/tokens/signal.colors.json, embarqué dans le programme :
// le design et le code partagent ainsi une seule source. En QML :
//   color: Palette.c["ink"]
// La palette suit le thème clair ou sombre du système, sauf si mode vaut "light" ou "dark".

#include <QColor>
#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace zw::ui {

struct TokenSet
{
    QHash<QString, QColor> light;
    QHash<QString, QColor> dark;
};

// Lit un fichier de tokens. Retourne false et remplit error si le fichier est invalide.
bool loadTokens(const QString &path, TokenSet &out, QString *error = nullptr);

// Rapport de contraste WCAG 2.1 entre deux couleurs (de 1 à 21).
double contrastRatio(const QColor &a, const QColor &b);

class Palette : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY changed FINAL)
    Q_PROPERTY(bool dark READ isDark NOTIFY changed FINAL)
    Q_PROPERTY(QVariantMap c READ colors NOTIFY changed FINAL)

public:
    static constexpr auto kTokensPath = ":/zipwonder/tokens/signal.colors.json";

    explicit Palette(QObject *parent = nullptr);

    QString mode() const { return m_mode; }
    void setMode(const QString &mode);
    bool isDark() const;
    QVariantMap colors() const;
    bool isValid() const { return m_valid; }

    Q_INVOKABLE QColor token(const QString &name) const;

signals:
    void changed();

private:
    TokenSet m_tokens;
    QString m_mode = QStringLiteral("system");
    bool m_valid = false;
};

} // namespace zw::ui
