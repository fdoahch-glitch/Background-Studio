#include "OnnxSegmentationEngine.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

int main(int argc, char **argv)
{
    std::fprintf(stderr, "[onnx-person] entered main\n");
    std::fflush(stderr);
    if (argc != 2) {
        std::fprintf(stderr, "Expected one person ONNX model path; received %d arguments.\n", argc - 1);
        return 2;
    }
    std::fprintf(stderr, "[onnx-person] creating engine\n");
    std::fflush(stderr);
    auto engine = aibg::core::createOnnxSegmentationEngine();
    std::string error;
    std::fprintf(stderr, "[onnx-person] loading model: %s\n", argv[1]);
    std::fflush(stderr);
    if (!engine || !engine->loadModel(argv[1], error)) {
        std::fprintf(stderr, "Failed to load person model '%s': %s\n", argv[1], error.c_str());
        return 1;
    }
    std::fprintf(stderr, "[onnx-person] model loaded\n");
    std::fflush(stderr);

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
    const aibg::core::ConstImageView input{rgba.data(), width, height, width * 4U, aibg::core::PixelFormat::RGBA8};
    const aibg::core::MutableImageView output{mask.data(), width, height, width, aibg::core::PixelFormat::Gray8};
    std::fprintf(stderr, "[onnx-person] running inference\n");
    std::fflush(stderr);
    if (!engine->segment(input, aibg::core::SegmentationOptions{0.5F}, output, error)) {
        std::fprintf(stderr, "Person model inference failed: %s\n", error.c_str());
        return 1;
    }
    if (!std::all_of(mask.begin(), mask.end(), [](std::uint8_t value) { return value == 0 || value == 255; })) {
        std::fprintf(stderr, "Person model returned mask values outside the binary range.\n");
        return 1;
    }
    std::fprintf(stderr, "[onnx-person] passed\n");
    return 0;
}
