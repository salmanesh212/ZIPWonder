// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/core/cancellation.h"

#include <QMutexLocker>

namespace zw {

void CancellationToken::cancel()
{
    QMutexLocker lock(&m_mutex);
    m_cancelled.store(true);
    m_resumed.wakeAll();
}

void CancellationToken::setPaused(bool paused)
{
    QMutexLocker lock(&m_mutex);
    m_paused.store(paused);
    if (!paused)
        m_resumed.wakeAll();
}

bool CancellationToken::checkpoint() const
{
    if (m_paused.load()) {
        QMutexLocker lock(&m_mutex);
        while (m_paused.load() && !m_cancelled.load())
            m_resumed.wait(&m_mutex);
    }
    return !m_cancelled.load();
}

} // namespace zw
