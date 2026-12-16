// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/core/progress.h"

namespace zw {

ProgressReporter::ProgressReporter(Callback callback, int maxPerSecond)
    : m_callback(std::move(callback))
    , m_minIntervalMs(maxPerSecond > 0 ? 1000 / maxPerSecond : 0)
{
}

void ProgressReporter::update(const Progress &progress, bool force)
{
    m_last = progress;
    if (!m_callback)
        return;
    if (!force && m_timer.isValid() && m_timer.elapsed() < m_minIntervalMs)
        return;
    m_timer.start();
    ++m_delivered;
    m_callback(progress);
}

} // namespace zw
