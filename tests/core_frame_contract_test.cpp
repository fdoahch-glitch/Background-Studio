#include "CoreFrame.h"

#include <array>
#include <cassert>
#include <cstdint>

int main()
{
    std::array<std::uint8_t, 64> pixels{};
    const aibg::core::ConstImageView rgba{
        pixels.data(), 4, 4, 16, aibg::core::PixelFormat::RGBA8
    };
    assert(rgba.valid());

    const aibg::core::ConstImageView padded{
        pixels.data(), 3, 4, 16, aibg::core::PixelFormat::RGB8
    };
    assert(padded.valid());

    const aibg::core::ConstImageView shortStride{
        pixels.data(), 4, 4, 15, aibg::core::PixelFormat::RGBA8
    };
    assert(!shortStride.valid());

    const aibg::core::ConstImageView nullData{
        nullptr, 4, 4, 16, aibg::core::PixelFormat::RGBA8
    };
    assert(!nullData.valid());

    const aibg::core::ConstImageView oversized{
        pixels.data(), 8193, 1, 8193 * 4, aibg::core::PixelFormat::RGBA8
    };
    assert(!oversized.valid());

    const aibg::core::MutableImageView mask{
        pixels.data(), 4, 4, 4, aibg::core::PixelFormat::Gray8
    };
    assert(mask.valid());
    return 0;
}
