// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "create_draft.h"

#include "ui_support.h"
#include "zw/formats/registry.h"
#include "zw/services/operations.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QPointer>
#include <QSettings>
#include <QThread>

namespace zw::ui {

CreateDraft::CreateDraft(QObject *parent)
    : QObject(parent)
{
}

CreateDraft::~CreateDraft()
{
    ++*m_scanGeneration;  // un inventaire en cours n'écrira plus rien
}

void CreateDraft::clear()
{
    m_inputs.clear();
    m_name.clear();
    m_folder.clear();
    m_files = 0;
    m_bytes = 0;
    ++*m_scanGeneration;
    m_scanning = false;
    emit inputsChanged();
    emit summaryChanged();
    emit changed();
}

void CreateDraft::setInputs(const QVariantList &urlsOrPaths)
{
    m_inputs.clear();
    addInputs(urlsOrPaths);
}

void CreateDraft::addInputs(const QVariantList &urlsOrPaths)
{
    const bool first = m_inputs.isEmpty();
    for (const QVariant &v : urlsOrPaths) {
        const QString p = Desktop::toLocal(v);
        if (!p.isEmpty() && QFileInfo::exists(p) && !m_inputs.contains(p, Qt::CaseInsensitive))
            m_inputs << p;
    }
    if (first || m_name.isEmpty())
        suggest();
    emit inputsChanged();
    emit changed();
    scan();
}

void CreateDraft::suggest()
{
    if (m_inputs.isEmpty())
        return;
    // D11 : un fichier → son nom, un dossier → son nom, plusieurs → le dossier parent.
    const QString suggested = zw::services::suggestArchiveName(m_inputs, extension());
    m_folder = QFileInfo(suggested).absolutePath();
    const QString file = QFileInfo(suggested).fileName();
    m_name = file.left(file.size() - extension().size() - 1);
}

void CreateDraft::scan()
{
    const int generation = ++*m_scanGeneration;
    auto counter = m_scanGeneration;
    m_scanning = true;
    emit summaryChanged();
    QPointer<CreateDraft> self(this);
    const QStringList inputs = m_inputs;
    QThread *t = QThread::create([self, counter, generation, inputs] {
        int files = 0;
        qint64 bytes = 0;
        for (const QString &in : inputs) {
            const QFileInfo fi(in);
            if (fi.isSymLink() || fi.isJunction())
                continue;
            if (!fi.isDir()) {
                ++files;
                bytes += fi.size();
                continue;
            }
            QDirIterator it(in, QDir::Files | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                            QDirIterator::Subdirectories);
            while (it.hasNext() && counter->load() == generation) {
                const QFileInfo f = it.nextFileInfo();
                if (f.isSymLink() || f.isShortcut())
                    continue;
                ++files;
                bytes += f.size();
            }
        }
        QMetaObject::invokeMethod(qApp, [self, counter, generation, files, bytes] {
            if (!self || counter->load() != generation)
                return;
            self->m_files = files;
            self->m_bytes = bytes;
            self->m_scanning = false;
            emit self->summaryChanged();
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}

QString CreateDraft::contentTitle() const
{
    if (m_inputs.isEmpty())
        return {};
    if (m_inputs.size() == 1)
        return QFileInfo(m_inputs.first()).fileName();
    return tr("%n élément(s)", nullptr, int(m_inputs.size()));
}

QString CreateDraft::contentKind() const
{
    if (m_inputs.size() != 1)
        return QStringLiteral("many");
    return QFileInfo(m_inputs.first()).isDir() ? QStringLiteral("folder") : QStringLiteral("file");
}

void CreateDraft::setName(const QString &n)
{
    if (n == m_name)
        return;
    m_name = n;
    emit changed();
}

void CreateDraft::setFolder(const QString &f)
{
    const QString local = Desktop::toLocal(f);
    if (local == m_folder)
        return;
    m_folder = local;
    emit changed();
}

void CreateDraft::setFormatKey(const QString &k)
{
    const auto *info = zw::formats::FormatRegistry::findByKey(k);
    if (!info || !info->can(zw::formats::Capability::Create) || k == m_formatKey)
        return;
    m_formatKey = k;
    if (m_objective == QLatin1String("share") && k != QLatin1String("zip"))
        m_objective = QStringLiteral("smallest");
    emit changed();
}

void CreateDraft::setObjective(const QString &o)
{
    if (o == m_objective)
        return;
    m_objective = o;
    if (o == QLatin1String("share"))
        m_formatKey = QStringLiteral("zip");  // le format que tout le monde sait ouvrir
    emit changed();
}

int CreateDraft::level() const
{
    if (!compresses())
        return 0;
    if (m_objective == QLatin1String("fastest"))
        return 1;
    if (m_objective == QLatin1String("share"))
        return 6;
    return 9;
}

QString CreateDraft::extension() const
{
    const auto *info = zw::formats::FormatRegistry::findByKey(m_formatKey);
    return info ? info->extensions.value(0) : QStringLiteral("zip");
}

bool CreateDraft::compresses() const
{
    return m_formatKey != QLatin1String("tar");
}

QString CreateDraft::outputPath() const
{
    if (m_folder.isEmpty() || m_name.trimmed().isEmpty())
        return {};
    return QDir(m_folder).filePath(m_name.trimmed() + QLatin1Char('.') + extension());
}

QString CreateDraft::nameError() const
{
    const QString n = m_name.trimmed();
    if (n.isEmpty())
        return tr("Donnez un nom à l'archive.");
    static const QString forbidden = QStringLiteral("<>:\"/\\|?*");
    for (const QChar c : n)
        if (forbidden.contains(c) || c.unicode() < 0x20)
            return tr("Un nom de fichier ne peut pas contenir %1").arg(QStringLiteral("< > : \" / \\ | ? *"));
    if (n.endsWith(QLatin1Char('.')))
        return tr("Un nom de fichier ne peut pas finir par un point.");
    if (QFileInfo::exists(outputPath()))
        return tr("Une archive porte déjà ce nom dans ce dossier.");
    return {};
}

// ---------------------------------------------------------------- RecentArchives

RecentArchives::RecentArchives(QObject *parent)
    : QObject(parent)
{
    QSettings s;
    m_items = s.value(QStringLiteral("recent/archives")).toList();
}

QVariantList RecentArchives::items() const
{
    QVariantList out;
    for (const QVariant &v : m_items) {
        QVariantMap m = v.toMap();
        const QString path = m.value(QStringLiteral("path")).toString();
        m[QStringLiteral("name")] = QFileInfo(path).fileName();
        m[QStringLiteral("location")] = Desktop::folderName(path);
        m[QStringLiteral("exists")] = QFileInfo::exists(path);
        out << m;
    }
    return out;
}

void RecentArchives::add(const QString &path, const QString &format, int flagged)
{
    remove(path);
    m_items.prepend(QVariantMap{{QStringLiteral("path"), path},
                                {QStringLiteral("format"), format},
                                {QStringLiteral("flagged"), flagged},
                                {QStringLiteral("opened"), QDateTime::currentDateTime()}});
    while (m_items.size() > 8)
        m_items.removeLast();
    QSettings().setValue(QStringLiteral("recent/archives"), m_items);
    emit changed();
}

void RecentArchives::remove(const QString &path)
{
    for (qsizetype i = m_items.size() - 1; i >= 0; --i)
        if (m_items[i].toMap().value(QStringLiteral("path")).toString().compare(path, Qt::CaseInsensitive) == 0)
            m_items.removeAt(i);
    QSettings().setValue(QStringLiteral("recent/archives"), m_items);
    emit changed();
}

void RecentArchives::clear()
{
    m_items.clear();
    QSettings().remove(QStringLiteral("recent/archives"));
    emit changed();
}

} // namespace zw::ui
