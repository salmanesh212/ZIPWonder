// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

#include <QMutex>
#include <QWaitCondition>

#include <atomic>

namespace zw {

// Jeton partagé entre l'interface et un travail en arrière-plan : annuler, mettre en pause, reprendre.
class CancellationToken
{
public:
    void cancel();
    bool isCancelled() const { return m_cancelled.load(); }

    void setPaused(bool paused);
    bool isPaused() const { return m_paused.load(); }

    // Appelé régulièrement par le travail : bloque tant que la pause dure.
    // Retourne false si le travail doit s'arrêter (annulé).
    bool checkpoint() const;

private:
    std::atomic<bool> m_cancelled{false};
    std::atomic<bool> m_paused{false};
    mutable QMutex m_mutex;
    mutable QWaitCondition m_resumed;
};

} // namespace zw
