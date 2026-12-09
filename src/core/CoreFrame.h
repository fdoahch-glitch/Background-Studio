#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace aibg::core {

enum class PixelFormat : std::uint8_t {
    Gray8,
    RGB8,
    BGR8,
    RGBA8,
    BGRA8
};

constexpr std::size_t bytesPerPixel(PixelFormat format) noexcept
{
    switch (format) {
    case PixelFormat::Gray8: return 1;
    case PixelFormat::RGB8:
    case PixelFormat::BGR8: return 3;
    case PixelFormat::RGBA8:
    case PixelFormat::BGRA8: return 4;
    }
    return 0;
}

// Non-owning CPU image view. The producer owns the memory for the duration of
// the call; rowStrideBytes may include padding and must never be assumed tight.
struct ConstImageView {
    const std::uint8_t *data = nullptr;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::size_t rowStrideBytes = 0;
    PixelFormat format = PixelFormat::RGBA8;

    [[nodiscard]] bool valid() const noexcept
    {
        constexpr std::uint32_t maxDimension = 8192;
        if (!data || width == 0 || height == 0 ||
            width > maxDimension || height > maxDimension)
            return false;
        const auto pixelSize = bytesPerPixel(format);
        if (pixelSize == 0 || width > static_cast<std::size_t>(-1) / pixelSize)
            return false;
        return rowStrideBytes >= static_cast<std::size_t>(width) * pixelSize;
    }
};

struct MutableImageView {
    std::uint8_t *data = nullptr;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::size_t rowStrideBytes = 0;
    PixelFormat format = PixelFormat::Gray8;

    [[nodiscard]] bool valid() const noexcept
    {
        return ConstImageView{data, width, height, rowStrideBytes, format}.valid();
    }
};

struct SegmentationOptions {
    float threshold = 0.5F;
    float edgeSoftness = 0.0F;
};

// Deliberately standard-C++ only: no Qt, QML, OBS or graphics API types cross
// this boundary. The host adapts its frame into ConstImageView and owns output
// storage supplied as MutableImageView. Implementations are compiled into the
// host target rather than exposed as a cross-runtime C++ ABI.
class ISegmentationEngine {
public:
    virtual ~ISegmentationEngine() = default;

    virtual bool loadModel(std::string_view modelPath, std::string &error) = 0;
    virtual bool segment(const ConstImageView &frame,
                        const SegmentationOptions &options,
                        const MutableImageView &grayscaleMask,
                        std::string &error) = 0;
    [[nodiscard]] virtual std::string_view backendName() const noexcept = 0;
};

} // namespace aibg::core
