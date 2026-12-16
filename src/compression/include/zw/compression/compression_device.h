// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

// Filtre de compression « au fil de l'eau » (sans tout charger en mémoire).
//
// Ouvert en lecture, il décompresse ce qu'il lit dans le périphérique sous-jacent.
// Ouvert en écriture, il compresse ce qu'on lui écrit. close() termine le flux compressé.
// Le périphérique sous-jacent doit déjà être ouvert ; il n'est pas fermé par ce filtre.

#include "zw/core/status.h"

#include <QIODevice>

#include <memory>

namespace zw::compression {

enum class Codec { Gzip, Bzip2 };

class CompressionDevice : public QIODevice
{
public:
    CompressionDevice(Codec codec, QIODevice *underlying);
    ~CompressionDevice() override;

    // Niveau de 1 (rapide) à 9 (plus petit). Avant open() en écriture.
    void setLevel(int level);

    bool open(OpenMode mode) override;
    void close() override;
    bool isSequential() const override { return true; }
    bool atEnd() const override;

    // Erreur rencontrée (archive abîmée, tronquée…), ou succès.
    zw::Status status() const;

protected:
    qint64 readData(char *data, qint64 maxSize) override;
    qint64 writeData(const char *data, qint64 size) override;

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};

} // namespace zw::compression
