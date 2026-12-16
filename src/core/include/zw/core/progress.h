// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

#include <QElapsedTimer>
#include <QMetaType>
#include <QString>

#include <functional>

namespace zw {

struct Progress
{
    qint64 bytesDone = 0;
    qint64 bytesTotal = -1;  // -1 si inconnu
    int entriesDone = 0;
    int entriesTotal = -1;
    QString currentName;
};

// Transmet la progression sans inonder l'interface : au plus maxPerSecond envois par seconde,
// sauf pour les envois forcés (début, fin).
class ProgressReporter
{
public:
    using Callback = std::function<void(const Progress &)>;

    explicit ProgressReporter(Callback callback = {}, int maxPerSecond = 30);

    void update(const Progress &progress, bool force = false);
    const Progress &last() const { return m_last; }
    int deliveredCount() const { return m_delivered; }

private:
    Callback m_callback;
    qint64 m_minIntervalMs;
    QElapsedTimer m_timer;
    Progress m_last;
    int m_delivered = 0;
};

} // namespace zw

Q_DECLARE_METATYPE(zw::Progress)
