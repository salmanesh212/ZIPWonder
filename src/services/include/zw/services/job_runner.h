// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Exécute un travail sur un fil d'exécution séparé, pour que l'interface reste réactive.
// La progression est transmise au plus 30 fois par seconde. Annulation et pause passent par le jeton.

#include "zw/core/cancellation.h"
#include "zw/core/progress.h"

#include <QObject>
#include <QThread>

#include <functional>
#include <memory>

namespace zw::services {

class JobRunner : public QObject
{
    Q_OBJECT

public:
    using Work = std::function<void(const zw::CancellationToken &, zw::ProgressReporter &)>;

    explicit JobRunner(QObject *parent = nullptr);
    ~JobRunner() override;  // annule et attend la fin du travail en cours

    bool start(Work work);  // false si un travail tourne déjà
    void cancel();
    void setPaused(bool paused);
    bool isRunning() const;
    bool wait(int timeoutMs = -1);

signals:
    void progressChanged(const zw::Progress &progress);
    void finished();

private:
    QThread *m_thread = nullptr;
    std::shared_ptr<zw::CancellationToken> m_token;
};

} // namespace zw::services
