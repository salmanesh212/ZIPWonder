// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/services/job_runner.h"

namespace zw::services {

JobRunner::JobRunner(QObject *parent)
    : QObject(parent)
{
    qRegisterMetaType<zw::Progress>();
}

JobRunner::~JobRunner()
{
    cancel();
    wait();
}

bool JobRunner::start(Work work)
{
    if (isRunning())
        return false;
    m_token = std::make_shared<zw::CancellationToken>();
    auto token = m_token;
    m_thread = QThread::create([this, work = std::move(work), token] {
        zw::ProgressReporter reporter([this](const zw::Progress &p) { emit progressChanged(p); });
        work(*token, reporter);
    });
    QThread *thread = m_thread;
    connect(thread, &QThread::finished, this, [this, thread] {
        if (m_thread == thread)
            m_thread = nullptr;
        thread->deleteLater();
        emit finished();
    });
    thread->start();
    return true;
}

void JobRunner::cancel()
{
    if (m_token)
        m_token->cancel();
}

void JobRunner::setPaused(bool paused)
{
    if (m_token)
        m_token->setPaused(paused);
}

bool JobRunner::isRunning() const
{
    return m_thread && m_thread->isRunning();
}

bool JobRunner::wait(int timeoutMs)
{
    if (!m_thread)
        return true;
    return timeoutMs < 0 ? m_thread->wait() : m_thread->wait(QDeadlineTimer(timeoutMs));
}

} // namespace zw::services
