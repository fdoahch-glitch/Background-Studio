#include "OnnxSegmentationEngine.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

int main(int argc, char **argv)
{
    assert(argc == 2);
    auto engine = aibg::core::createOnnxSegmentationEngine();
    std::string error;
    assert(engine && engine->loadModel(argv[1], error));

    constexpr std::uint32_t width = 256;
    constexpr std::uint32_t height = 256;
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(width) * height * 4);
    std::vector<std::uint8_t> mask(static_cast<std::size_t>(width) * height);
    for (std::uint32_t y = 0; y < height; ++y) {
        for (std::uint32_t x = 0; x < width; ++x) {
            const auto index = (static_cast<std::size_t>(y) * width + x) * 4;
            rgba[index] = static_cast<std::uint8_t>(x);
            rgba[index + 1] = static_cast<std::uint8_t>(y);
            rgba[index + 2] = 96;
            rgba[index + 3] = 255;
        }
    }

    const aibg::core::ConstImageView input{
        rgba.data(), width, height, width * 4U, aibg::core::PixelFormat::RGBA8
    };
    const aibg::core::MutableImageView output{
        mask.data(), width, height, width, aibg::core::PixelFormat::Gray8
    };
    assert(engine->segment(input, aibg::core::SegmentationOptions{0.5F}, output, error));
    assert(error.empty());
    assert(std::all_of(mask.begin(), mask.end(),
        [](std::uint8_t value) { return value == 0 || value == 255; }));
    return 0;
}
