// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "zw/core/logging.h"

#include <QDir>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>

#include <cstdio>
#include <memory>

namespace zw::log {

Q_LOGGING_CATEGORY(lcApp, "zw.app", QtInfoMsg)
Q_LOGGING_CATEGORY(lcCore, "zw.core", QtInfoMsg)
Q_LOGGING_CATEGORY(lcFormats, "zw.formats", QtInfoMsg)
Q_LOGGING_CATEGORY(lcSecurity, "zw.security", QtInfoMsg)
Q_LOGGING_CATEGORY(lcUi, "zw.ui", QtInfoMsg)

namespace {

struct Sink
{
    QMutex mutex;
    Options options;
    QFile file;
    QtMessageHandler previous = nullptr;
};

std::unique_ptr<Sink> g_sink;

QString pathFor(const Options &o, int index)
{
    const QString name = index == 0 ? o.baseName + QStringLiteral(".log")
                                    : QStringLiteral("%1.%2.log").arg(o.baseName).arg(index);
    return QDir(o.directory).filePath(name);
}

// Décale zipwonder.log -> zipwonder.1.log -> zipwonder.2.log… et supprime le plus ancien.
void rotateLocked(Sink &s)
{
    s.file.close();
    QFile::remove(pathFor(s.options, s.options.keepFiles));
    for (int i = s.options.keepFiles - 1; i >= 0; --i) {
        const QString from = pathFor(s.options, i);
        if (QFile::exists(from))
            QFile::rename(from, pathFor(s.options, i + 1));
    }
    s.file.setFileName(pathFor(s.options, 0));
    if (!s.file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        std::fprintf(stderr, "zipwonder: rotation du journal impossible, console seulement\n");
}

void handler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    const QString line = qFormatLogMessage(type, context, message);
    Sink *s = g_sink.get();
    if (!s) {
        std::fprintf(stderr, "%s\n", line.toLocal8Bit().constData());
        return;
    }
    QMutexLocker lock(&s->mutex);
    if (s->options.echoToConsole) {
        std::fprintf(stderr, "%s\n", line.toLocal8Bit().constData());
        std::fflush(stderr);
    }
    if (s->file.isOpen()) {
        const QByteArray bytes = line.toUtf8() + '\n';
        if (s->file.size() + bytes.size() > s->options.maxFileBytes && s->options.keepFiles > 0)
            rotateLocked(*s);
        if (s->file.isOpen()) {
            s->file.write(bytes);
            s->file.flush();
        }
    }
}

} // namespace

bool install(const Options &options)
{
    shutdown();
    qSetMessagePattern(QStringLiteral(
        "%{time yyyy-MM-ddTHH:mm:ss.zzz} %{if-debug}DBG%{endif}%{if-info}INF%{endif}"
        "%{if-warning}WRN%{endif}%{if-critical}CRI%{endif}%{if-fatal}FTL%{endif} "
        "[%{category}] %{message}"));

    auto sink = std::make_unique<Sink>();
    sink->options = options;
    bool ok = true;
    if (!options.directory.isEmpty()) {
        ok = QDir().mkpath(options.directory);
        if (ok) {
            sink->file.setFileName(pathFor(options, 0));
            ok = sink->file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
        }
    }
    g_sink = std::move(sink);
    g_sink->previous = qInstallMessageHandler(handler);
    return ok;
}

void shutdown()
{
    if (!g_sink)
        return;
    qInstallMessageHandler(g_sink->previous);
    {
        QMutexLocker lock(&g_sink->mutex);
        g_sink->file.close();
    }
    g_sink.reset();
}

QString currentFilePath()
{
    if (!g_sink)
        return {};
    QMutexLocker lock(&g_sink->mutex);
    return g_sink->file.isOpen() ? g_sink->file.fileName() : QString();
}

} // namespace zw::log
