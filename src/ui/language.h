// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Langue de l'interface : français (langue source), anglais, arabe (de droite à gauche).
// Changer de langue charge la traduction, inverse la mise en page pour l'arabe et retraduit
// tous les textes affichés, sans redémarrer.

#include <QLocale>
#include <QObject>
#include <QPointer>
#include <QTranslator>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <memory>

class QQmlEngine;
class QJSEngine;

namespace zw::ui {

class Language : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString code READ code WRITE setCode NOTIFY changed FINAL)
    Q_PROPERTY(bool rtl READ isRtl NOTIFY changed FINAL)
    Q_PROPERTY(QString sansFamily READ sansFamily NOTIFY changed FINAL)
    Q_PROPERTY(QString monoFamily READ monoFamily CONSTANT FINAL)
    Q_PROPERTY(QVariantList available READ available CONSTANT FINAL)

public:
    static Language *create(QQmlEngine *engine, QJSEngine *);
    static Language *instance();

    // Langue du système si elle fait partie des trois, sinon l'anglais.
    static QString systemDefault();
    // Charge les polices embarquées (IBM Plex). À appeler une fois au démarrage.
    static void loadFonts();

    QString code() const { return m_code; }
    void setCode(const QString &code);  // "" = langue du système
    bool isRtl() const { return m_code == QLatin1String("ar"); }
    QString sansFamily() const;
    QString monoFamily() const;
    QVariantList available() const;
    QLocale locale() const;

signals:
    void changed();

private:
    explicit Language(QObject *parent = nullptr);

    QString m_code = QStringLiteral("fr");
    bool m_applied = false;
    std::unique_ptr<QTranslator> m_translator;
    QPointer<QQmlEngine> m_engine;
};

} // namespace zw::ui
