// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Brouillon d'archive à créer : contenu, nom, dossier, format et objectif. Le nom proposé suit la
// décision D11 de la SPEC. Seuls les formats qui savent réellement créer sont proposés.

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <atomic>
#include <memory>

namespace zw::ui {

class CreateDraft : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QStringList inputs READ inputs NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QString contentTitle READ contentTitle NOTIFY inputsChanged FINAL)
    Q_PROPERTY(QString contentKind READ contentKind NOTIFY inputsChanged FINAL)
    Q_PROPERTY(bool scanning READ scanning NOTIFY summaryChanged FINAL)
    Q_PROPERTY(int fileCount READ fileCount NOTIFY summaryChanged FINAL)
    Q_PROPERTY(qint64 totalSize READ totalSize NOTIFY summaryChanged FINAL)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY changed FINAL)
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY changed FINAL)
    Q_PROPERTY(QString formatKey READ formatKey WRITE setFormatKey NOTIFY changed FINAL)
    Q_PROPERTY(QString objective READ objective WRITE setObjective NOTIFY changed FINAL)  // smallest, fastest, share
    Q_PROPERTY(int level READ level NOTIFY changed FINAL)
    Q_PROPERTY(QString extension READ extension NOTIFY changed FINAL)
    Q_PROPERTY(bool compresses READ compresses NOTIFY changed FINAL)
    Q_PROPERTY(QString outputPath READ outputPath NOTIFY changed FINAL)
    Q_PROPERTY(QString nameError READ nameError NOTIFY changed FINAL)
    Q_PROPERTY(bool ready READ ready NOTIFY changed FINAL)

public:
    explicit CreateDraft(QObject *parent = nullptr);
    ~CreateDraft() override;

    Q_INVOKABLE void setInputs(const QVariantList &urlsOrPaths);
    Q_INVOKABLE void addInputs(const QVariantList &urlsOrPaths);
    Q_INVOKABLE void clear();

    QStringList inputs() const { return m_inputs; }
    QString contentTitle() const;
    QString contentKind() const;
    bool scanning() const { return m_scanning; }
    int fileCount() const { return m_files; }
    qint64 totalSize() const { return m_bytes; }
    QString name() const { return m_name; }
    void setName(const QString &n);
    QString folder() const { return m_folder; }
    void setFolder(const QString &f);
    QString formatKey() const { return m_formatKey; }
    void setFormatKey(const QString &k);
    QString objective() const { return m_objective; }
    void setObjective(const QString &o);
    int level() const;
    QString extension() const;
    bool compresses() const;
    QString outputPath() const;
    QString nameError() const;
    bool ready() const { return !m_inputs.isEmpty() && nameError().isEmpty() && !m_folder.isEmpty(); }

signals:
    void inputsChanged();
    void summaryChanged();
    void changed();

private:
    void suggest();
    void scan();

    QStringList m_inputs;
    QString m_name;
    QString m_folder;
    QString m_formatKey = QStringLiteral("zip");
    QString m_objective = QStringLiteral("smallest");
    bool m_scanning = false;
    int m_files = 0;
    qint64 m_bytes = 0;
    std::shared_ptr<std::atomic<int>> m_scanGeneration = std::make_shared<std::atomic<int>>(0);
};

class RecentArchives : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QVariantList items READ items NOTIFY changed FINAL)

public:
    explicit RecentArchives(QObject *parent = nullptr);

    QVariantList items() const;
    Q_INVOKABLE void add(const QString &path, const QString &format, int flagged);
    Q_INVOKABLE void remove(const QString &path);
    Q_INVOKABLE void clear();

signals:
    void changed();

private:
    QVariantList m_items;
};

} // namespace zw::ui
