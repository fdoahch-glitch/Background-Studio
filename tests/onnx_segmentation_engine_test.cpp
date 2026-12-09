#include "OnnxSegmentationEngine.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <string>

int main(int argc, char **argv)
{
    assert(argc == 2);
    auto engine = aibg::core::createOnnxSegmentationEngine();
    std::string error;
    assert(engine);
    assert(engine->loadModel(argv[1], error) && error.empty());

    // Three black pixels and one white pixel. The fixture model averages RGB,
    // applies sigmoid, and the threshold distinguishes the white foreground.
    const std::array<std::uint8_t, 16> rgba{
        0, 0, 0, 255,
        0, 0, 0, 255,
        0, 0, 0, 255,
        255, 255, 255, 255
    };
    std::array<std::uint8_t, 4> mask{};
    const aibg::core::ConstImageView input{
        rgba.data(), 2, 2, 8, aibg::core::PixelFormat::RGBA8
    };
    const aibg::core::MutableImageView output{
        mask.data(), 2, 2, 2, aibg::core::PixelFormat::Gray8
    };
    const aibg::core::SegmentationOptions options{0.6F};
    assert(engine->segment(input, options, output, error) && error.empty());
    assert(mask[0] == 0);
    assert(mask[1] == 0);
    assert(mask[2] == 0);
    assert(mask[3] == 255);

    // The engine must reject invalid dimensions and leave an explanatory error.
    const aibg::core::ConstImageView invalid{};
    assert(!engine->segment(invalid, options, output, error));
    assert(!error.empty());
    return 0;
}
