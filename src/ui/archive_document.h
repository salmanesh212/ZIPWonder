// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Une archive ouverte dans la fenêtre principale.
//
// open() lance l'analyse du moteur (inspectArchive) en arrière-plan : aucune écriture. Le résultat
// devient une arborescence de dossiers (FolderTreeModel), la liste du dossier courant
// (EntryTableModel) et les détails de l'élément sélectionné. Les entrées à risque sont regroupées
// dans la vue « À vérifier ».

#include "zw/formats/format.h"
#include "zw/security/extraction_plan.h"
#include "zw/services/job_runner.h"

#include <QAbstractListModel>
#include <QDateTime>
#include <QObject>
#include <QPointer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <memory>
#include <vector>

namespace zw::ui {

struct ArchiveNode
{
    QString name;
    bool isDir = false;
    qint64 size = 0;
    qint64 compressed = 0;
    QDateTime modified;
    int planIndex = -1;     // -1 : dossier déduit des chemins, absent de l'archive
    bool detached = false;  // entrée dangereuse ou ignorée : montrée à la racine sous son nom brut
    int id = -1;            // position dans l'index de recherche
    int files = 0;          // fichiers contenus (récursivement)
    bool expanded = false;
    ArchiveNode *parent = nullptr;
    std::vector<std::unique_ptr<ArchiveNode>> children;

    int depth() const;
    QString path() const;
};

class ArchiveDocument;

class FolderTreeModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    enum Role { NameRole = Qt::UserRole + 1, DepthRole, HasChildrenRole, ExpandedRole, CurrentRole };
    explicit FolderTreeModel(ArchiveDocument *doc);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void toggle(int row);
    Q_INVOKABLE void activate(int row);
    void rebuild();
    void refreshCurrent();

private:
    void append(ArchiveNode *node);
    ArchiveDocument *m_doc;
    std::vector<ArchiveNode *> m_rows;
};

class EntryTableModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        IsDirRole,
        SizeRole,
        CompressedRole,
        ModifiedRole,
        BadgeRole,
        RiskRole,  // 0 : rien, 1 : signalé (renommé, ignoré), 2 : dangereux
        StoredNameRole,
    };
    explicit EntryTableModel(ArchiveDocument *doc);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void showFolder(ArchiveNode *folder);
    void showFlagged(const std::vector<int> &planIndexes);
    void sort(const QString &key, bool ascending);
    ArchiveNode *nodeAt(int row) const;
    int planIndexAt(int row) const;
    int rowOfPlanIndex(int planIndex) const;
    int rowOfNode(const ArchiveNode *node) const;

private:
    struct Row
    {
        ArchiveNode *node = nullptr;  // vue dossier
        int planIndex = -1;           // vue « À vérifier »
    };
    QVariant field(const Row &r, int role) const;
    ArchiveDocument *m_doc;
    std::vector<Row> m_rows;
    QString m_sortKey = QStringLiteral("name");
    bool m_ascending = true;
};

class ArchiveDocument : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString state READ state NOTIFY stateChanged FINAL)  // empty, loading, ready, error
    Q_PROPERTY(QString path READ path NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString fileName READ fileName NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString location READ location NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString formatName READ formatName NOTIFY stateChanged FINAL)
    Q_PROPERTY(QStringList capabilities READ capabilities NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool canExtract READ canExtract NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool canTest READ canTest NOTIFY stateChanged FINAL)
    Q_PROPERTY(int entryCount READ entryCount NOTIFY stateChanged FINAL)
    Q_PROPERTY(int fileCount READ fileCount NOTIFY stateChanged FINAL)
    Q_PROPERTY(qint64 totalSize READ totalSize NOTIFY stateChanged FINAL)
    Q_PROPERTY(qint64 archiveSize READ archiveSize NOTIFY stateChanged FINAL)
    Q_PROPERTY(int unsafeCount READ unsafeCount NOTIFY stateChanged FINAL)
    Q_PROPERTY(int flaggedCount READ flaggedCount NOTIFY stateChanged FINAL)
    Q_PROPERTY(int skippedCount READ skippedCount NOTIFY stateChanged FINAL)
    Q_PROPERTY(int encryptedCount READ encryptedCount NOTIFY stateChanged FINAL)
    Q_PROPERTY(int safeFileCount READ safeFileCount NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString errorTitle READ errorTitle NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString errorAction READ errorAction NOTIFY stateChanged FINAL)
    Q_PROPERTY(zw::ui::FolderTreeModel *folders READ folders CONSTANT FINAL)
    Q_PROPERTY(QObject *entries READ entries CONSTANT FINAL)
    Q_PROPERTY(bool flaggedView READ flaggedView NOTIFY viewChanged FINAL)
    Q_PROPERTY(QString folderTitle READ folderTitle NOTIFY viewChanged FINAL)
    Q_PROPERTY(QStringList breadcrumb READ breadcrumb NOTIFY viewChanged FINAL)
    Q_PROPERTY(int folderItemCount READ folderItemCount NOTIFY viewChanged FINAL)
    Q_PROPERTY(int selectedRow READ selectedRow NOTIFY selectionChanged FINAL)
    Q_PROPERTY(QVariantMap details READ details NOTIFY selectionChanged FINAL)
    Q_PROPERTY(QString sortKey READ sortKey NOTIFY viewChanged FINAL)
    Q_PROPERTY(bool sortAscending READ sortAscending NOTIFY viewChanged FINAL)

public:
    explicit ArchiveDocument(QObject *parent = nullptr);
    ~ArchiveDocument() override;

    Q_INVOKABLE void open(const QString &path);
    Q_INVOKABLE void close();
    Q_INVOKABLE void reload();
    Q_INVOKABLE void openRow(int row);       // ouvre un dossier de la liste
    Q_INVOKABLE void goUp();
    Q_INVOKABLE void goToCrumb(int level);   // 0 : racine
    Q_INVOKABLE void showFlagged();
    Q_INVOKABLE void select(int row);
    Q_INVOKABLE void sortBy(const QString &key);
    Q_INVOKABLE QVariantList search(const QString &text, int limit = 8) const;
    Q_INVOKABLE void reveal(int key);  // clé renvoyée par search()
    Q_INVOKABLE QVariantList unsafeEntries() const;
    // Nombre de fichiers de l'archive qui existent déjà dans destination (estimation des conflits).
    Q_INVOKABLE int countConflicts(const QString &destination) const;
    Q_INVOKABLE bool waitUntilLoaded(int timeoutMs = 30000);  // pour les tests

    QString state() const { return m_state; }
    QString path() const { return m_path; }
    QString fileName() const;
    QString location() const;
    QString formatName() const;
    QStringList capabilities() const;
    bool canExtract() const;
    bool canTest() const;
    int entryCount() const { return int(m_plan.entries.size()); }
    int fileCount() const { return m_fileCount; }
    qint64 totalSize() const { return m_plan.totalBytes; }
    qint64 archiveSize() const { return m_archiveSize; }
    int unsafeCount() const { return m_plan.count(zw::security::Verdict::Unsafe); }
    int skippedCount() const { return m_plan.count(zw::security::Verdict::Skipped); }
    int flaggedCount() const { return int(m_flagged.size()); }
    int encryptedCount() const { return m_encrypted; }
    int safeFileCount() const { return m_safeFiles; }
    QString errorTitle() const { return m_errorTitle; }
    QString errorAction() const { return m_errorAction; }
    FolderTreeModel *folders() { return &m_folders; }
    QObject *entries() { return &m_entries; }
    bool flaggedView() const { return m_flaggedView; }
    QString folderTitle() const;
    QStringList breadcrumb() const;
    int folderItemCount() const { return m_entries.rowCount(); }
    int selectedRow() const { return m_selectedRow; }
    QVariantMap details() const;
    QString sortKey() const { return m_sortKey; }
    bool sortAscending() const { return m_sortAscending; }

    const zw::security::ExtractionPlan &plan() const { return m_plan; }
    ArchiveNode *root() const { return m_root.get(); }
    ArchiveNode *currentFolder() const { return m_current; }
    void setCurrentFolder(ArchiveNode *node);

signals:
    void stateChanged();
    void viewChanged();
    void selectionChanged();
    void opened(const QString &path);

private:
    void applyResult();
    void buildTree();
    void setState(const QString &s);

    QString m_state = QStringLiteral("empty");
    QString m_path;
    zw::formats::FormatId m_format = zw::formats::FormatId::Unknown;
    zw::security::ExtractionPlan m_plan;
    std::unique_ptr<ArchiveNode> m_root;
    ArchiveNode *m_current = nullptr;
    std::vector<int> m_flagged;
    std::vector<ArchiveNode *> m_index;
    bool m_flaggedView = false;
    int m_fileCount = 0;
    int m_safeFiles = 0;
    int m_encrypted = 0;
    qint64 m_archiveSize = 0;
    int m_selectedRow = -1;
    QString m_errorTitle;
    QString m_errorAction;
    QString m_sortKey = QStringLiteral("name");
    bool m_sortAscending = true;
    FolderTreeModel m_folders;
    EntryTableModel m_entries;
    zw::services::JobRunner m_runner;
    struct Pending;
    std::shared_ptr<Pending> m_pending;
    int m_generation = 0;
};

} // namespace zw::ui
