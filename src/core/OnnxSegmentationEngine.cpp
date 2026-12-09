#include "OnnxSegmentationEngine.h"

#include <onnxruntime_cxx_api.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <limits>
#include <mutex>
#include <string>
#include <vector>

namespace aibg::core {
namespace {
constexpr std::uint32_t kInputSize = 256;
constexpr std::uint64_t kMaxPixels = 16ULL * 1024ULL * 1024ULL;

class OnnxSegmentationEngine final : public ISegmentationEngine {
    Ort::Env env_{ORT_LOGGING_LEVEL_WARNING, "AIBackgroundStudioCore"};
    std::mutex mutex_;
    std::unique_ptr<Ort::Session> session_;
    std::string inputName_;
    std::string outputName_;

    static bool readRgb(const ConstImageView &image, std::uint32_t x,
                        std::uint32_t y, float *r, float *g, float *b)
    {
        if (!r || !g || !b)
            return false;
        const auto *pixel = image.data + static_cast<std::size_t>(y) * image.rowStrideBytes
                          + static_cast<std::size_t>(x) * bytesPerPixel(image.format);
        switch (image.format) {
        case PixelFormat::RGB8:  *r = pixel[0] / 255.0F; *g = pixel[1] / 255.0F; *b = pixel[2] / 255.0F; return true;
        case PixelFormat::BGR8:  *r = pixel[2] / 255.0F; *g = pixel[1] / 255.0F; *b = pixel[0] / 255.0F; return true;
        case PixelFormat::RGBA8: *r = pixel[0] / 255.0F; *g = pixel[1] / 255.0F; *b = pixel[2] / 255.0F; return true;
        case PixelFormat::BGRA8: *r = pixel[2] / 255.0F; *g = pixel[1] / 255.0F; *b = pixel[0] / 255.0F; return true;
        case PixelFormat::Gray8: return false;
        }
        return false;
    }

public:
    bool loadModel(std::string_view modelPath, std::string &error) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        session_.reset();
        inputName_.clear();
        outputName_.clear();
        if (modelPath.empty()) {
            error = "The ONNX model path is empty.";
            return false;
        }
        try {
            Ort::SessionOptions options;
            options.SetIntraOpNumThreads(2);
            options.SetInterOpNumThreads(1);
            options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);

            const auto path = std::filesystem::u8path(modelPath.begin(), modelPath.end());
#ifdef _WIN32
            session_ = std::make_unique<Ort::Session>(env_, path.c_str(), options);
#else
            const auto nativePath = path.string();
            session_ = std::make_unique<Ort::Session>(env_, nativePath.c_str(), options);
#endif
            if (session_->GetInputCount() != 1 || session_->GetOutputCount() < 1) {
                session_.reset();
                error = "The model must expose exactly one input and at least one output.";
                return false;
            }

            Ort::AllocatorWithDefaultOptions allocator;
            auto input = session_->GetInputNameAllocated(0, allocator);
            auto output = session_->GetOutputNameAllocated(0, allocator);
            inputName_ = input.get();
            outputName_ = output.get();
            error.clear();
            return true;
        } catch (const std::exception &exception) {
            session_.reset();
            error = exception.what();
            return false;
        }
    }

    bool segment(const ConstImageView &frame, const SegmentationOptions &options,
                 const MutableImageView &mask, std::string &error) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!session_) {
            error = "The ONNX model has not been loaded.";
            return false;
        }
        if (!frame.valid() || !mask.valid() || mask.format != PixelFormat::Gray8 ||
            frame.width != mask.width || frame.height != mask.height ||
            frame.format == PixelFormat::Gray8 ||
            static_cast<std::uint64_t>(frame.width) * frame.height > kMaxPixels) {
            error = "Invalid frame or mask view.";
            return false;
        }

        try {
            const std::size_t plane = static_cast<std::size_t>(kInputSize) * kInputSize;
            std::vector<float> input(plane * 3);
            for (std::uint32_t y = 0; y < kInputSize; ++y) {
                const auto sourceY = std::min(frame.height - 1,
                    static_cast<std::uint32_t>((static_cast<std::uint64_t>(y) * frame.height) / kInputSize));
                for (std::uint32_t x = 0; x < kInputSize; ++x) {
                    const auto sourceX = std::min(frame.width - 1,
                        static_cast<std::uint32_t>((static_cast<std::uint64_t>(x) * frame.width) / kInputSize));
                    float r = 0.0F, g = 0.0F, b = 0.0F;
                    if (!readRgb(frame, sourceX, sourceY, &r, &g, &b)) {
                        error = "Unsupported input pixel format.";
                        return false;
                    }
                    const auto index = static_cast<std::size_t>(y) * kInputSize + x;
                    input[index] = r;
                    input[plane + index] = g;
                    input[2 * plane + index] = b;
                }
            }

            const std::array<std::int64_t, 4> dimensions{
                1, 3, static_cast<std::int64_t>(kInputSize),
                static_cast<std::int64_t>(kInputSize)
            };
            auto memory = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
            auto tensor = Ort::Value::CreateTensor<float>(
                memory, input.data(), input.size(), dimensions.data(), dimensions.size());
            const char *inputNames[] = {inputName_.c_str()};
            const char *outputNames[] = {outputName_.c_str()};
            auto outputs = session_->Run(Ort::RunOptions{nullptr}, inputNames, &tensor,
                                         1, outputNames, 1);
            if (outputs.empty() || !outputs.front().IsTensor()) {
                error = "The ONNX model returned no tensor mask.";
                return false;
            }

            auto info = outputs.front().GetTensorTypeAndShapeInfo();
            if (info.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
                error = "The ONNX mask output must contain float values.";
                return false;
            }
            const auto shape = info.GetShape();
            if (shape.size() < 2) {
                error = "The ONNX output does not contain image dimensions.";
                return false;
            }
            const auto outHeight = shape[shape.size() - 2];
            const auto outWidth = shape.back();
            if (outWidth <= 0 || outHeight <= 0 || outWidth > 8192 || outHeight > 8192 ||
                info.GetElementCount() < static_cast<std::size_t>(outWidth * outHeight)) {
                error = "The ONNX output mask dimensions are invalid.";
                return false;
            }

            const auto *values = outputs.front().GetTensorData<float>();
            const float threshold = std::clamp(options.threshold, 0.0F, 1.0F);
            for (std::uint32_t y = 0; y < mask.height; ++y) {
                auto *destination = mask.data + static_cast<std::size_t>(y) * mask.rowStrideBytes;
                const auto sourceY = std::min<std::uint32_t>(
                    static_cast<std::uint32_t>(outHeight - 1),
                    static_cast<std::uint32_t>((static_cast<std::uint64_t>(y) * outHeight) / mask.height));
                for (std::uint32_t x = 0; x < mask.width; ++x) {
                    const auto sourceX = std::min<std::uint32_t>(
                        static_cast<std::uint32_t>(outWidth - 1),
                        static_cast<std::uint32_t>((static_cast<std::uint64_t>(x) * outWidth) / mask.width));
                    float probability = values[static_cast<std::size_t>(sourceY) *
                                               static_cast<std::size_t>(outWidth) + sourceX];
                    if (!std::isfinite(probability))
                        probability = 0.0F;
                    if (probability < 0.0F || probability > 1.0F)
                        probability = 1.0F / (1.0F + std::exp(-std::clamp(probability, -16.0F, 16.0F)));
                    destination[x] = probability >= threshold ? 255 : 0;
                }
            }
            error.clear();
            return true;
        } catch (const std::exception &exception) {
            error = exception.what();
            return false;
        }
    }

    std::string_view backendName() const noexcept override
    {
        return "ONNX Runtime CPU";
    }
};
} // namespace

std::unique_ptr<ISegmentationEngine> createOnnxSegmentationEngine()
{
    return std::make_unique<OnnxSegmentationEngine>();
}

} // namespace aibg::core
