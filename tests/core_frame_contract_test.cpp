#include "AlphaMatte.h"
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

    // RGBA alpha compositing preserves RGB and respects padded row strides.
    std::array<std::uint8_t, 24> rgbaPixels{
        10, 20, 30, 0, 40, 50, 60, 0, 99, 99, 99, 99,
        70, 80, 90, 0, 100, 110, 120, 0, 88, 88, 88, 88
    };
    std::array<std::uint8_t, 4> matte{255, 0, 64, 192};
    const aibg::core::MutableImageView colorView{
        rgbaPixels.data(), 2, 2, 12, aibg::core::PixelFormat::RGBA8
    };
    const aibg::core::ConstImageView matteView{
        matte.data(), 2, 2, 2, aibg::core::PixelFormat::Gray8
    };
    assert(aibg::core::applyAlphaMask(colorView, matteView));
    assert(rgbaPixels[0] == 10 && rgbaPixels[1] == 20 && rgbaPixels[2] == 30);
    assert(rgbaPixels[3] == 255 && rgbaPixels[7] == 0);
    assert(rgbaPixels[12] == 70 && rgbaPixels[13] == 80 && rgbaPixels[14] == 90);
    assert(rgbaPixels[15] == 64 && rgbaPixels[19] == 192);
    assert(rgbaPixels[8] == 99 && rgbaPixels[20] == 88); // padding untouched

    // BGRA uses the same alpha-byte offset and rejects mismatched dimensions.
    std::array<std::uint8_t, 8> bgraPixels{1, 2, 3, 4, 5, 6, 7, 8};
    const aibg::core::MutableImageView bgraView{
        bgraPixels.data(), 2, 1, 8, aibg::core::PixelFormat::BGRA8
    };
    const aibg::core::ConstImageView bgraMatte{
        matte.data(), 2, 1, 2, aibg::core::PixelFormat::Gray8
    };
    assert(aibg::core::applyAlphaMask(bgraView, bgraMatte));
    assert(bgraPixels[3] == 255 && bgraPixels[7] == 0);

    const aibg::core::ConstImageView wrongSize{
        matte.data(), 1, 1, 1, aibg::core::PixelFormat::Gray8
    };
    assert(!aibg::core::applyAlphaMask(bgraView, wrongSize));
    return 0;
}
