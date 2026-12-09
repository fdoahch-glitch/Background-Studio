#include "OnnxSegmentationEngine.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>

int main(int argc, char **argv)
{
    std::fprintf(stderr, "[onnx-fixture] entered main\n");
    std::fflush(stderr);
    if (argc != 2) {
        std::fprintf(stderr, "Expected one ONNX model path; received %d arguments.\n", argc - 1);
        return 2;
    }
    std::fprintf(stderr, "[onnx-fixture] creating engine\n");
    std::fflush(stderr);
    auto engine = aibg::core::createOnnxSegmentationEngine();
    std::string error;
    std::fprintf(stderr, "[onnx-fixture] loading model: %s\n", argv[1]);
    std::fflush(stderr);
    if (!engine || !engine->loadModel(argv[1], error)) {
        std::fprintf(stderr, "Failed to load fixture model '%s': %s\n", argv[1], error.c_str());
        return 1;
    }
    std::fprintf(stderr, "[onnx-fixture] model loaded\n");
    std::fflush(stderr);

    const std::array<std::uint8_t, 16> rgba{
        0, 0, 0, 255, 0, 0, 0, 255,
        0, 0, 0, 255, 255, 255, 255, 255
    };
    std::array<std::uint8_t, 4> mask{};
    const aibg::core::ConstImageView input{rgba.data(), 2, 2, 8, aibg::core::PixelFormat::RGBA8};
    const aibg::core::MutableImageView output{mask.data(), 2, 2, 2, aibg::core::PixelFormat::Gray8};
    std::fprintf(stderr, "[onnx-fixture] running hard-mask inference\n");
    std::fflush(stderr);
    if (!engine->segment(input, aibg::core::SegmentationOptions{0.6F}, output, error)) {
        std::fprintf(stderr, "Fixture inference failed: %s\n", error.c_str());
        return 1;
    }
    assert(mask[0] == 0 && mask[1] == 0 && mask[2] == 0 && mask[3] == 255);

    // The synthetic model produces sigmoid(0)=0.5 for black pixels. With
    // softness 0.3 and threshold 0.6, those pixels are intentionally feathered.
    if (!engine->segment(input, aibg::core::SegmentationOptions{0.6F, 0.3F}, output, error)) {
        std::fprintf(stderr, "Soft-matte inference failed: %s\n", error.c_str());
        return 1;
    }
    assert(mask[0] > 0 && mask[0] < 255);
    assert(mask[1] > 0 && mask[1] < 255);
    assert(mask[2] > 0 && mask[2] < 255);
    assert(mask[3] > 0 && mask[3] < 255);

    const aibg::core::ConstImageView invalid{};
    if (engine->segment(invalid, aibg::core::SegmentationOptions{0.6F}, output, error) || error.empty()) {
        std::fprintf(stderr, "Invalid frame was not rejected.\n");
        return 1;
    }
    std::fprintf(stderr, "[onnx-fixture] passed\n");
    return 0;
}
