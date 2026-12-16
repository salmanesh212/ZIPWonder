// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Outils communs de l'interface :
// - Fmt : tailles, dates et nombres, dans la langue choisie ;
// - Formats : formats réellement disponibles (lus dans le registre, test d'acceptation 10) ;
// - Desktop : chemins, ouverture d'un dossier dans l'explorateur ;
// - Texts : textes traduits pour les erreurs et les constatations de sécurité.

#include "zw/core/status.h"
#include "zw/formats/format.h"
#include "zw/security/extraction_plan.h"

#include <QDateTime>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace zw::ui {

class Fmt : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Fmt(QObject *parent = nullptr);

    Q_INVOKABLE static QString size(qint64 bytes);                // « 1,9 Go »
    Q_INVOKABLE static QString number(qint64 n);                  // « 1 240 »
    Q_INVOKABLE static QString date(const QDateTime &t);          // « 3 déc. 2026 »
    Q_INVOKABLE static QString dateTime(const QDateTime &t);      // « 3 déc. 2026, 14:02 »
    Q_INVOKABLE static QString relativeDay(const QDateTime &t);   // « hier », « 9 déc. »
    Q_INVOKABLE static QString duration(double seconds);          // « environ 12 s »
    Q_INVOKABLE static QString speed(double bytesPerSecond);      // « 148 Mo/s »
    Q_INVOKABLE static QString percent(double ratio);             // « 48 % »
    // Isole un chemin (toujours de gauche à droite) à l'intérieur d'un texte arabe.
    Q_INVOKABLE static QString isolate(const QString &text);
};

class Formats : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString supportedList READ supportedList NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList creatable READ creatable NOTIFY changed FINAL)
    Q_PROPERTY(QStringList openFilters READ openFilters NOTIFY changed FINAL)

public:
    explicit Formats(QObject *parent = nullptr);

    QString supportedList() const;  // « ZIP, TAR, TAR.GZ et TAR.BZ2 »
    QVariantList creatable() const; // [{key, label, extension, description, compresses}]
    QStringList openFilters() const;
    // « supported » (ouvrable), « unsupported » (reconnu mais non pris en charge) ou « unknown ».
    Q_INVOKABLE QString classify(const QString &path) const;
    static QString displayName(zw::formats::FormatId id);

signals:
    void changed();  // langue changée
};

class Desktop : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit Desktop(QObject *parent = nullptr);

    Q_INVOKABLE static QString toLocal(const QVariant &urlOrPath);
    Q_INVOKABLE static QUrl toUrl(const QString &path);
    Q_INVOKABLE static QString displayPath(const QString &path);  // « Documents\Projet client »
    Q_INVOKABLE static QString folderName(const QString &path);   // nom du dossier qui contient path
    Q_INVOKABLE static QString fileName(const QString &path);
    Q_INVOKABLE static QString parentFolder(const QString &path);
    Q_INVOKABLE static QString documentsFolder();
    Q_INVOKABLE static bool exists(const QString &path);
    Q_INVOKABLE static bool isDirectory(const QString &path);
    Q_INVOKABLE static void openFolder(const QString &path);
    Q_INVOKABLE static void revealFile(const QString &path);
    // Premier nom libre « base », « base (2) »… dans folder.
    Q_INVOKABLE static bool makeFolder(const QString &path);
    // Nom d'archive sans ses extensions : « photos.tar.gz » → « photos ».
    Q_INVOKABLE static QString archiveBaseName(const QString &path);
    Q_INVOKABLE static QString freeFolderName(const QString &folder, const QString &base);
};

class Texts : public QObject
{
    Q_OBJECT

public:
    struct Message
    {
        QString title;   // ce qui s'est passé
        QString action;  // ce que vous pouvez faire
    };
    static Message forError(const zw::Status &status, zw::formats::FormatId format = zw::formats::FormatId::Unknown);
    static QString badge(const zw::security::PlannedEntry &entry);
    static QString shortReason(const zw::security::PlannedEntry &entry);
    static QStringList explanations(const zw::security::PlannedEntry &entry);
    static QString kindName(zw::EntryType type);
};

} // namespace zw::ui
