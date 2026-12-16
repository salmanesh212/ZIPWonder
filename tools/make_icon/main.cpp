// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
//
// Fabrique l'icône Windows de ZipWonder (assets/icons/zipwonder.ico) depuis les logos SVG du design.
// Petites tailles (16 à 24 px) : variante dessinée pour 16 px ; au-delà : logo complet.
// Le fichier .ico contient une image PNG par taille (format accepté depuis Windows Vista).
//   zw_make_icon <mark-16.svg> <mark.svg> <sortie.ico>

#include <QBuffer>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QtEndian>

#include <cstdio>

namespace {

QByteArray renderPng(const QString &svg, int size)
{
    QSvgRenderer renderer(svg);
    if (!renderer.isValid())
        return {};
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    renderer.render(&painter, QRectF(0, 0, size, size));
    painter.end();
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    image.convertToFormat(QImage::Format_ARGB32).save(&buffer, "PNG");
    return png;
}

void put16(QByteArray &out, quint16 v)
{
    out.append(char(v & 0xFF)).append(char(v >> 8));
}

void put32(QByteArray &out, quint32 v)
{
    put16(out, quint16(v & 0xFFFF));
    put16(out, quint16(v >> 16));
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    const QStringList args = QCoreApplication::arguments();
    if (args.size() != 4) {
        std::fputs("usage : zw_make_icon <mark-16.svg> <mark.svg> <sortie.ico>\n", stderr);
        return 2;
    }
    const int sizes[] = {16, 20, 24, 32, 40, 48, 64, 128, 256};
    QList<QByteArray> images;
    for (const int s : sizes) {
        const QByteArray png = renderPng(s <= 24 ? args.at(1) : args.at(2), s);
        if (png.isEmpty()) {
            std::fputs("rendu SVG impossible\n", stderr);
            return 1;
        }
        images << png;
    }
    QByteArray ico;
    put16(ico, 0);  // réservé
    put16(ico, 1);  // type : icône
    put16(ico, quint16(images.size()));
    quint32 offset = 6 + 16 * quint32(images.size());
    for (qsizetype i = 0; i < images.size(); ++i) {
        const int s = sizes[i];
        ico.append(char(s >= 256 ? 0 : s)).append(char(s >= 256 ? 0 : s));  // 0 signifie 256
        ico.append(char(0)).append(char(0));                                 // palette, réservé
        put16(ico, 1);                                                       // plans
        put16(ico, 32);                                                      // bits par pixel
        put32(ico, quint32(images.at(i).size()));
        put32(ico, offset);
        offset += quint32(images.at(i).size());
    }
    for (const QByteArray &png : images)
        ico.append(png);
    QFile out(args.at(3));
    if (!out.open(QIODevice::WriteOnly) || out.write(ico) != ico.size()) {
        std::fputs("écriture impossible\n", stderr);
        return 1;
    }
    return 0;
}
