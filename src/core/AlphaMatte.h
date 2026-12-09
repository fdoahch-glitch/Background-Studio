#pragma once

#include "CoreFrame.h"

#include <cstddef>
#include <cstdint>

namespace aibg::core {

// Applies a grayscale foreground matte to the alpha byte of a packed RGBA/BGRA
// frame. Color channels and row padding are preserved.
inline bool applyAlphaMask(const MutableImageView &colorFrame,
                           const ConstImageView &grayscaleMask) noexcept
{
    if (!colorFrame.valid() || !grayscaleMask.valid() ||
        (colorFrame.format != PixelFormat::RGBA8 &&
         colorFrame.format != PixelFormat::BGRA8) ||
        grayscaleMask.format != PixelFormat::Gray8 ||
        colorFrame.width != grayscaleMask.width ||
        colorFrame.height != grayscaleMask.height)
        return false;

    for (std::uint32_t y = 0; y < colorFrame.height; ++y) {
        auto *colorRow = colorFrame.data +
            static_cast<std::size_t>(y) * colorFrame.rowStrideBytes;
        const auto *maskRow = grayscaleMask.data +
            static_cast<std::size_t>(y) * grayscaleMask.rowStrideBytes;
        for (std::uint32_t x = 0; x < colorFrame.width; ++x)
            colorRow[static_cast<std::size_t>(x) * 4U + 3U] = maskRow[x];
    }
    return true;
}

} // namespace aibg::core
