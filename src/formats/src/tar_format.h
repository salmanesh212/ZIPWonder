// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#pragma once

#include "zw/compression/compression_device.h"
#include "zw/formats/format.h"

#include <optional>

namespace zw::formats {

// codec vide = TAR non compressé.
std::unique_ptr<ArchiveReader> makeTarReader(std::optional<zw::compression::Codec> codec);
std::unique_ptr<ArchiveWriter> makeTarWriter(std::optional<zw::compression::Codec> codec);

} // namespace zw::formats
