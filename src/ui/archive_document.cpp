// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "archive_document.h"

#include "language.h"
#include "ui_support.h"
#include "zw/core/logging.h"
#include "zw/formats/registry.h"
#include "zw/services/operations.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QThread>

#include <algorithm>
#include <functional>

namespace zw::ui {

using zw::security::Verdict;

// ---------------------------------------------------------------- ArchiveNode

int ArchiveNode::depth() const
{
    int d = 0;
    for (const ArchiveNode *p = parent; p && p->parent; p = p->parent)
        ++d;
    return d;
}

QString ArchiveNode::path() const
{
    QStringList parts;
    for (const ArchiveNode *p = this; p && p->parent; p = p->parent)
        parts.prepend(p->name);
    return parts.join(QLatin1Char('/'));
}

// ---------------------------------------------------------------- FolderTreeModel

FolderTreeModel::FolderTreeModel(ArchiveDocument *doc)
    : QAbstractListModel(doc)
    , m_doc(doc)
{
}

int FolderTreeModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

static bool hasSubfolders(const ArchiveNode *n)
{
    return std::any_of(n->children.begin(), n->children.end(),
                       [](const auto &c) { return c->isDir && !c->detached; });
}

QVariant FolderTreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= int(m_rows.size()))
        return {};
    const ArchiveNode *n = m_rows[size_t(index.row())];
    switch (role) {
    case NameRole:
        return n->parent ? n->name : Desktop::archiveBaseName(m_doc->path());
    case DepthRole:
        return n->parent ? n->depth() + 1 : 0;
    case HasChildrenRole:
        return hasSubfolders(n);
    case ExpandedRole:
        return n->expanded;
    case CurrentRole:
        return !m_doc->flaggedView() && m_doc->currentFolder() == n;
    }
    return {};
}

QHash<int, QByteArray> FolderTreeModel::roleNames() const
{
    return {{NameRole, "name"},
            {DepthRole, "depth"},
            {HasChildrenRole, "hasChildren"},
            {ExpandedRole, "expanded"},
            {CurrentRole, "current"}};
}

void FolderTreeModel::append(ArchiveNode *node)
{
    m_rows.push_back(node);
    if (!node->expanded)
        return;
    std::vector<ArchiveNode *> dirs;
    for (const auto &c : node->children)
        if (c->isDir && !c->detached)
            dirs.push_back(c.get());
    std::sort(dirs.begin(), dirs.end(),
              [](const ArchiveNode *a, const ArchiveNode *b) { return a->name.localeAwareCompare(b->name) < 0; });
    for (ArchiveNode *d : dirs)
        append(d);
}

void FolderTreeModel::rebuild()
{
    beginResetModel();
    m_rows.clear();
    if (m_doc->root())
        append(m_doc->root());
    endResetModel();
}

void FolderTreeModel::refreshCurrent()
{
    if (!m_rows.empty())
        emit dataChanged(index(0), index(int(m_rows.size()) - 1), {CurrentRole});
}

void FolderTreeModel::toggle(int row)
{
    if (row < 0 || row >= int(m_rows.size()))
        return;
    ArchiveNode *n = m_rows[size_t(row)];
    n->expanded = !n->expanded;
    rebuild();
}

void FolderTreeModel::activate(int row)
{
    if (row < 0 || row >= int(m_rows.size()))
        return;
    m_doc->setCurrentFolder(m_rows[size_t(row)]);
}

// ---------------------------------------------------------------- EntryTableModel

EntryTableModel::EntryTableModel(ArchiveDocument *doc)
    : QAbstractListModel(doc)
    , m_doc(doc)
{
}

int EntryTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant EntryTableModel::field(const Row &r, int role) const
{
    const auto &plan = m_doc->plan();
    const ArchiveNode *n = r.node;
    const int pi = n ? n->planIndex : r.planIndex;
    const zw::security::PlannedEntry *p = pi >= 0 && pi < plan.entries.size() ? &plan.entries[pi] : nullptr;
    switch (role) {
    case NameRole:
        if (n)
            return n->name;
        // Vue « À vérifier » : le nom complet tel qu'enregistré, pour voir où il mène.
        return p ? p->entry.name : QString();
    case StoredNameRole:
        return p ? p->entry.name : QString();
    case IsDirRole:
        return n ? n->isDir && !n->detached : (p && p->entry.type == zw::EntryType::Directory);
    case SizeRole:
        return n ? n->size : (p ? p->entry.size : -1);
    case CompressedRole:
        return n ? (n->compressed > 0 || !n->isDir ? n->compressed : -1) : (p ? p->entry.compressedSize : -1);
    case ModifiedRole:
        return n ? n->modified : (p ? p->entry.modified : QDateTime());
    case BadgeRole:
        return p ? Texts::badge(*p) : QString();
    case RiskRole:
        if (!p)
            return 0;
        if (p->verdict == Verdict::Unsafe)
            return 2;
        return (p->verdict == Verdict::Safe && !p->entry.encrypted) ? 0 : 1;
    }
    return {};
}

QVariant EntryTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= int(m_rows.size()))
        return {};
    return field(m_rows[size_t(index.row())], role);
}

QHash<int, QByteArray> EntryTableModel::roleNames() const
{
    return {{NameRole, "name"},         {IsDirRole, "isDir"}, {SizeRole, "size"},   {CompressedRole, "compressed"},
            {ModifiedRole, "modified"}, {BadgeRole, "badge"}, {RiskRole, "risk"}, {StoredNameRole, "storedName"}};
}

void EntryTableModel::showFolder(ArchiveNode *folder)
{
    beginResetModel();
    m_rows.clear();
    if (folder)
        for (const auto &c : folder->children)
            m_rows.push_back({c.get(), -1});
    endResetModel();
    sort(m_sortKey, m_ascending);
}

void EntryTableModel::showFlagged(const std::vector<int> &planIndexes)
{
    beginResetModel();
    m_rows.clear();
    for (int i : planIndexes)
        m_rows.push_back({nullptr, i});
    endResetModel();
    sort(m_sortKey, m_ascending);
}

void EntryTableModel::sort(const QString &key, bool ascending)
{
    m_sortKey = key;
    m_ascending = ascending;
    const auto value = [this](const Row &r, int role) { return field(r, role); };
    beginResetModel();
    std::stable_sort(m_rows.begin(), m_rows.end(), [&](const Row &a, const Row &b) {
        // Dossiers d'abord, entrées dangereuses ensuite, dans tous les tris.
        const bool da = value(a, IsDirRole).toBool();
        const bool db = value(b, IsDirRole).toBool();
        if (da != db)
            return da;
        int c = 0;
        if (key == QLatin1String("size")) {
            const qint64 x = value(a, SizeRole).toLongLong(), y = value(b, SizeRole).toLongLong();
            c = x < y ? -1 : (x > y ? 1 : 0);
        } else if (key == QLatin1String("modified")) {
            const QDateTime x = value(a, ModifiedRole).toDateTime(), y = value(b, ModifiedRole).toDateTime();
            c = x < y ? -1 : (x > y ? 1 : 0);
        }
        if (c == 0)
            c = value(a, NameRole).toString().localeAwareCompare(value(b, NameRole).toString());
        return ascending ? c < 0 : c > 0;
    });
    endResetModel();
}

ArchiveNode *EntryTableModel::nodeAt(int row) const
{
    return row >= 0 && row < int(m_rows.size()) ? m_rows[size_t(row)].node : nullptr;
}

int EntryTableModel::planIndexAt(int row) const
{
    if (row < 0 || row >= int(m_rows.size()))
        return -1;
    const Row &r = m_rows[size_t(row)];
    return r.node ? r.node->planIndex : r.planIndex;
}

int EntryTableModel::rowOfPlanIndex(int planIndex) const
{
    for (size_t i = 0; i < m_rows.size(); ++i)
        if ((m_rows[i].node ? m_rows[i].node->planIndex : m_rows[i].planIndex) == planIndex)
            return int(i);
    return -1;
}

int EntryTableModel::rowOfNode(const ArchiveNode *node) const
{
    for (size_t i = 0; i < m_rows.size(); ++i)
        if (m_rows[i].node == node)
            return int(i);
    return -1;
}

// ---------------------------------------------------------------- ArchiveDocument

struct ArchiveDocument::Pending
{
    zw::services::InspectResult result;
    qint64 archiveSize = 0;
    int generation = 0;
};

ArchiveDocument::ArchiveDocument(QObject *parent)
    : QObject(parent)
    , m_folders(this)
    , m_entries(this)
{
    connect(&m_runner, &zw::services::JobRunner::finished, this, &ArchiveDocument::applyResult);
    // Changement de langue : les textes calculés ici (capacités, titres, détails) sont relus.
    connect(Language::instance(), &Language::changed, this, [this] {
        emit stateChanged();
        emit viewChanged();
        emit selectionChanged();
    });
}

ArchiveDocument::~ArchiveDocument()
{
    m_runner.cancel();
    m_runner.wait();
}

void ArchiveDocument::setState(const QString &s)
{
    m_state = s;
    emit stateChanged();
}

void ArchiveDocument::open(const QString &path)
{
    if (m_runner.isRunning()) {
        m_runner.cancel();
        m_runner.wait();
    }
    m_path = QDir::cleanPath(path);
    m_errorTitle.clear();
    m_errorAction.clear();
    m_plan = {};
    m_index.clear();
    m_root.reset();
    m_current = nullptr;
    m_flagged.clear();
    m_flaggedView = false;
    m_selectedRow = -1;
    m_folders.rebuild();
    m_entries.showFolder(nullptr);
    setState(QStringLiteral("loading"));
    emit viewChanged();
    emit selectionChanged();

    auto pending = std::make_shared<Pending>();
    pending->generation = ++m_generation;
    m_pending = pending;
    const QString archive = m_path;
    qCInfo(zw::log::lcUi) << "Ouverture d'une archive";
    m_runner.start([pending, archive](const zw::CancellationToken &token, zw::ProgressReporter &) {
        pending->archiveSize = QFileInfo(archive).size();
        pending->result = zw::services::inspectArchive(archive, token);
    });
}

void ArchiveDocument::reload()
{
    if (!m_path.isEmpty())
        open(m_path);
}

void ArchiveDocument::close()
{
    m_runner.cancel();
    m_runner.wait();
    ++m_generation;
    m_path.clear();
    m_plan = {};
    m_index.clear();
    m_root.reset();
    m_current = nullptr;
    m_flagged.clear();
    m_selectedRow = -1;
    m_folders.rebuild();
    m_entries.showFolder(nullptr);
    setState(QStringLiteral("empty"));
    emit viewChanged();
    emit selectionChanged();
}

bool ArchiveDocument::waitUntilLoaded(int timeoutMs)
{
    QElapsedTimer t;
    t.start();
    while (m_state == QLatin1String("loading") && t.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(2);
    }
    return m_state != QLatin1String("loading");
}

void ArchiveDocument::applyResult()
{
    if (!m_pending || m_pending->generation != m_generation)
        return;
    auto pending = std::move(m_pending);
    m_format = pending->result.format;
    m_archiveSize = pending->archiveSize;
    if (!pending->result.status) {
        if (pending->result.status.code() == zw::ErrorCode::Cancelled)
            return;
        const Texts::Message m = Texts::forError(pending->result.status, m_format);
        m_errorTitle = m.title;
        m_errorAction = m.action;
        qCWarning(zw::log::lcUi) << "Ouverture impossible :" << int(pending->result.status.code());
        setState(QStringLiteral("error"));
        return;
    }
    m_plan = std::move(pending->result.plan);
    buildTree();
    m_current = m_root.get();
    m_root->expanded = true;
    m_folders.rebuild();
    m_entries.sort(m_sortKey, m_sortAscending);
    m_entries.showFolder(m_current);
    setState(QStringLiteral("ready"));
    emit viewChanged();
    emit opened(m_path);
}

void ArchiveDocument::buildTree()
{
    m_root = std::make_unique<ArchiveNode>();
    m_root->isDir = true;
    m_fileCount = 0;
    m_safeFiles = 0;
    m_encrypted = 0;
    m_flagged.clear();

    const auto child = [](ArchiveNode *parent, const QString &name, bool dir) -> ArchiveNode * {
        for (const auto &c : parent->children)
            if (c->isDir == dir && !c->detached && c->name == name)
                return c.get();
        auto n = std::make_unique<ArchiveNode>();
        n->name = name;
        n->isDir = dir;
        n->parent = parent;
        parent->children.push_back(std::move(n));
        return parent->children.back().get();
    };

    for (int i = 0; i < m_plan.entries.size(); ++i) {
        const auto &p = m_plan.entries[i];
        const bool isDir = p.entry.type == zw::EntryType::Directory;
        if (!isDir)
            ++m_fileCount;
        if (p.entry.encrypted)
            ++m_encrypted;
        if (p.verdict != Verdict::Safe || p.entry.encrypted)
            m_flagged.push_back(i);
        if (!isDir && (p.verdict == Verdict::Safe || p.verdict == Verdict::Renamed) && !p.entry.encrypted)
            ++m_safeFiles;

        if (p.verdict == Verdict::Unsafe || p.verdict == Verdict::Skipped || p.components.isEmpty()) {
            if (p.components.isEmpty() && isDir && p.verdict != Verdict::Unsafe)
                continue;  // « ./ » : le dossier racine lui-même
            // Montré à la racine sous son nom brut, avec sa pastille ; jamais navigable.
            auto n = std::make_unique<ArchiveNode>();
            n->name = p.entry.name;
            n->isDir = isDir;
            n->planIndex = i;
            n->detached = true;
            n->parent = m_root.get();
            n->size = isDir ? 0 : qMax<qint64>(p.entry.size, 0);
            n->compressed = p.entry.compressedSize;
            n->modified = p.entry.modified;
            m_root->children.push_back(std::move(n));
            continue;
        }
        ArchiveNode *dir = m_root.get();
        for (qsizetype c = 0; c + 1 < p.components.size(); ++c)
            dir = child(dir, p.components[c], true);
        ArchiveNode *leaf = child(dir, p.components.last(), isDir);
        leaf->planIndex = i;
        leaf->modified = p.entry.modified;
        if (!isDir) {
            leaf->size = qMax<qint64>(p.entry.size, 0);
            leaf->compressed = p.entry.compressedSize;
        }
    }

    // Totaux des dossiers.
    std::function<void(ArchiveNode *)> total = [&](ArchiveNode *n) {
        if (!n->isDir || n->detached)
            return;
        n->size = 0;
        n->compressed = 0;
        n->files = 0;
        bool compressedKnown = true;
        for (const auto &c : n->children) {
            total(c.get());
            n->size += c->size;
            if (c->compressed < 0)
                compressedKnown = false;
            else
                n->compressed += c->compressed;
            n->files += c->isDir && !c->detached ? c->files : 1;
            if (!n->modified.isValid() || (c->modified.isValid() && c->modified > n->modified && n->planIndex < 0))
                n->modified = c->modified;
        }
        if (!compressedKnown)
            n->compressed = -1;
    };
    total(m_root.get());

    m_index.clear();
    std::function<void(ArchiveNode *)> index = [&](ArchiveNode *n) {
        n->id = int(m_index.size());
        m_index.push_back(n);
        for (const auto &c : n->children)
            index(c.get());
    };
    index(m_root.get());
}

void ArchiveDocument::setCurrentFolder(ArchiveNode *node)
{
    if (!node || !node->isDir || node->detached)
        return;
    m_current = node;
    m_flaggedView = false;
    for (ArchiveNode *p = node->parent; p; p = p->parent)
        p->expanded = true;
    m_selectedRow = -1;
    m_entries.showFolder(node);
    m_folders.rebuild();
    emit viewChanged();
    emit selectionChanged();
}

void ArchiveDocument::openRow(int row)
{
    if (ArchiveNode *n = m_entries.nodeAt(row); n && n->isDir && !n->detached) {
        n->expanded = true;
        setCurrentFolder(n);
    }
}

void ArchiveDocument::goUp()
{
    if (m_flaggedView) {
        setCurrentFolder(m_root.get());
        return;
    }
    if (m_current && m_current->parent)
        setCurrentFolder(m_current->parent);
}

void ArchiveDocument::goToCrumb(int level)
{
    ArchiveNode *n = m_current;
    std::vector<ArchiveNode *> chain;
    for (; n; n = n->parent)
        chain.insert(chain.begin(), n);
    if (level >= 0 && level < int(chain.size()))
        setCurrentFolder(chain[size_t(level)]);
}

void ArchiveDocument::showFlagged()
{
    if (!m_root)
        return;
    m_flaggedView = true;
    m_selectedRow = -1;
    m_entries.showFlagged(m_flagged);
    m_folders.refreshCurrent();
    emit viewChanged();
    emit selectionChanged();
}

void ArchiveDocument::select(int row)
{
    m_selectedRow = row >= 0 && row < m_entries.rowCount() ? row : -1;
    emit selectionChanged();
}

void ArchiveDocument::sortBy(const QString &key)
{
    if (key == m_sortKey)
        m_sortAscending = !m_sortAscending;
    else {
        m_sortKey = key;
        m_sortAscending = key == QLatin1String("name");
    }
    const ArchiveNode *selectedNode = m_entries.nodeAt(m_selectedRow);
    const int flaggedPi = m_selectedRow >= 0 ? m_entries.planIndexAt(m_selectedRow) : -1;
    m_entries.sort(m_sortKey, m_sortAscending);
    if (m_selectedRow >= 0)
        m_selectedRow = selectedNode ? m_entries.rowOfNode(selectedNode) : m_entries.rowOfPlanIndex(flaggedPi);
    emit viewChanged();
    emit selectionChanged();
}

QString ArchiveDocument::fileName() const
{
    return QFileInfo(m_path).fileName();
}

QString ArchiveDocument::location() const
{
    return Desktop::folderName(m_path);
}

QString ArchiveDocument::formatName() const
{
    return Formats::displayName(m_format);
}

QStringList ArchiveDocument::capabilities() const
{
    if (m_format == zw::formats::FormatId::Unknown)
        return {};
    const auto &info = zw::formats::FormatRegistry::info(m_format);
    QStringList out;
    if (info.can(zw::formats::Capability::List))
        out << tr("lire");
    if (info.can(zw::formats::Capability::Extract))
        out << tr("extraire");
    if (info.can(zw::formats::Capability::Test))
        out << tr("tester");
    if (info.can(zw::formats::Capability::Create))
        out << tr("créer");
    return out;
}

bool ArchiveDocument::canExtract() const
{
    return m_state == QLatin1String("ready")
           && zw::formats::FormatRegistry::info(m_format).can(zw::formats::Capability::Extract);
}

bool ArchiveDocument::canTest() const
{
    return m_state == QLatin1String("ready")
           && zw::formats::FormatRegistry::info(m_format).can(zw::formats::Capability::Test);
}

QString ArchiveDocument::folderTitle() const
{
    if (m_flaggedView)
        return tr("À vérifier");
    if (!m_current || !m_current->parent)
        return Desktop::archiveBaseName(m_path);
    return m_current->name;
}

QStringList ArchiveDocument::breadcrumb() const
{
    QStringList out;
    for (const ArchiveNode *n = m_current; n; n = n->parent)
        out.prepend(n->parent ? n->name : Desktop::archiveBaseName(m_path));
    if (m_flaggedView)
        return {Desktop::archiveBaseName(m_path), tr("À vérifier")};
    return out;
}

QVariantMap ArchiveDocument::details() const
{
    if (m_selectedRow < 0)
        return {};
    const ArchiveNode *n = m_entries.nodeAt(m_selectedRow);
    const int pi = m_entries.planIndexAt(m_selectedRow);
    QVariantMap d;
    const QModelIndex idx = m_entries.index(m_selectedRow);
    d[QStringLiteral("name")] = m_entries.data(idx, EntryTableModel::NameRole);
    d[QStringLiteral("isDir")] = m_entries.data(idx, EntryTableModel::IsDirRole);
    d[QStringLiteral("size")] = m_entries.data(idx, EntryTableModel::SizeRole);
    d[QStringLiteral("compressed")] = m_entries.data(idx, EntryTableModel::CompressedRole);
    d[QStringLiteral("modified")] = m_entries.data(idx, EntryTableModel::ModifiedRole);
    d[QStringLiteral("badge")] = m_entries.data(idx, EntryTableModel::BadgeRole);
    d[QStringLiteral("risk")] = m_entries.data(idx, EntryTableModel::RiskRole);
    if (n && n->isDir && !n->detached)
        d[QStringLiteral("files")] = n->files;
    if (pi >= 0 && pi < m_plan.entries.size()) {
        const auto &p = m_plan.entries[pi];
        d[QStringLiteral("storedName")] = p.entry.name;
        d[QStringLiteral("kind")] = Texts::kindName(p.entry.type);
        d[QStringLiteral("explanations")] = Texts::explanations(p);
        d[QStringLiteral("encrypted")] = p.entry.encrypted;
        if (!p.entry.linkTarget.isEmpty())
            d[QStringLiteral("linkTarget")] = p.entry.linkTarget;
        if (p.verdict == Verdict::Renamed || p.verdict == Verdict::Unsafe)
            d[QStringLiteral("finalPath")] = p.relativePath();
        d[QStringLiteral("verdict")] = p.verdict == Verdict::Safe      ? QStringLiteral("safe")
                                       : p.verdict == Verdict::Renamed ? QStringLiteral("renamed")
                                       : p.verdict == Verdict::Unsafe  ? QStringLiteral("unsafe")
                                                                       : QStringLiteral("skipped");
    } else {
        d[QStringLiteral("kind")] = Texts::kindName(zw::EntryType::Directory);
        d[QStringLiteral("verdict")] = QStringLiteral("safe");
    }
    return d;
}

QVariantList ArchiveDocument::search(const QString &text, int limit) const
{
    QVariantList out;
    const QString needle = text.trimmed();
    if (!m_root || needle.isEmpty())
        return out;
    std::function<void(const ArchiveNode *)> walk = [&](const ArchiveNode *n) {
        for (const auto &c : n->children) {
            if (out.size() >= limit)
                return;
            if (c->name.contains(needle, Qt::CaseInsensitive)) {
                out << QVariantMap{{QStringLiteral("name"), c->name},
                                   {QStringLiteral("folder"), c->parent && c->parent->parent ? c->parent->path()
                                                                                             : QString()},
                                   {QStringLiteral("isDir"), c->isDir},
                                   {QStringLiteral("key"), c->id}};
            }
            if (c->isDir && !c->detached)
                walk(c.get());
        }
    };
    walk(m_root.get());
    return out;
}

void ArchiveDocument::reveal(int key)
{
    if (key < 0 || key >= int(m_index.size()))
        return;
    ArchiveNode *n = m_index[size_t(key)];
    if (n->isDir && !n->detached) {
        setCurrentFolder(n);
        return;
    }
    setCurrentFolder(n->parent);
    select(m_entries.rowOfNode(n));
}

QVariantList ArchiveDocument::unsafeEntries() const
{
    QVariantList out;
    for (const auto &p : m_plan.entries)
        if (p.verdict == Verdict::Unsafe)
            out << QVariantMap{{QStringLiteral("name"), p.entry.name},
                               {QStringLiteral("reason"), Texts::shortReason(p)},
                               {QStringLiteral("target"), p.relativePath()}};
    return out;
}

int ArchiveDocument::countConflicts(const QString &destination) const
{
    int n = 0;
    const QDir dir(destination);
    for (const auto &p : m_plan.entries)
        if (p.entry.type == zw::EntryType::File && (p.verdict == Verdict::Safe || p.verdict == Verdict::Renamed)
            && QFileInfo::exists(dir.filePath(p.relativePath())))
            ++n;
    return n;
}

} // namespace zw::ui
