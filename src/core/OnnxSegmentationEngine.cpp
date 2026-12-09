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
    bool inputNhwc_ = false;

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
        inputNhwc_ = false;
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

            // Keep the owning TypeInfo alive: TensorTypeAndShapeInfo is a view
            // into it. Chaining from the temporary invalidates that view and can
            // produce bogus element types on Linux or access violations on Windows.
            const auto inputTypeInfo = session_->GetInputTypeInfo(0);
            const auto inputInfo = inputTypeInfo.GetTensorTypeAndShapeInfo();
            if (inputInfo.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
                session_.reset();
                error = "The ONNX image input must contain float values.";
                return false;
            }
            const auto inputShape = inputInfo.GetShape();
            if (inputShape.size() != 4 || (inputShape[0] > 0 && inputShape[0] != 1)) {
                session_.reset();
                error = "The ONNX image input must be a rank-4 tensor with batch size one.";
                return false;
            }

            const bool isNchw = inputShape[1] == 3 &&
                (inputShape[2] == 256 || inputShape[2] == -1) &&
                (inputShape[3] == 256 || inputShape[3] == -1);
            const bool isNhwc = inputShape[3] == 3 &&
                (inputShape[1] == 256 || inputShape[1] == -1) &&
                (inputShape[2] == 256 || inputShape[2] == -1);
            if (!isNchw && !isNhwc) {
                session_.reset();
                error = "The ONNX input must be RGB NCHW or NHWC at 256x256 (or dynamic spatial dimensions).";
                return false;
            }
            inputNhwc_ = isNhwc;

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
                    const auto pixelIndex = static_cast<std::size_t>(y) * kInputSize + x;
                    if (inputNhwc_) {
                        const auto index = pixelIndex * 3;
                        input[index] = r;
                        input[index + 1] = g;
                        input[index + 2] = b;
                    } else {
                        input[pixelIndex] = r;
                        input[plane + pixelIndex] = g;
                        input[2 * plane + pixelIndex] = b;
                    }
                }
            }

            const std::array<std::int64_t, 4> nchwDimensions{
                1, 3, static_cast<std::int64_t>(kInputSize), static_cast<std::int64_t>(kInputSize)
            };
            const std::array<std::int64_t, 4> nhwcDimensions{
                1, static_cast<std::int64_t>(kInputSize), static_cast<std::int64_t>(kInputSize), 3
            };
            const auto &dimensions = inputNhwc_ ? nhwcDimensions : nchwDimensions;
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

            const auto info = outputs.front().GetTensorTypeAndShapeInfo();
            if (info.GetElementType() != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
                error = "The ONNX mask output must contain float values.";
                return false;
            }
            const auto shape = info.GetShape();
            std::int64_t outHeight = 0;
            std::int64_t outWidth = 0;
            std::int64_t channels = 1;
            bool outputNhwc = false;
            if (shape.size() == 4 && shape[0] == 1) {
                const bool nchw = shape[1] > 0 && shape[1] <= 32 &&
                    shape[2] > 0 && shape[3] > 0;
                const bool nhwc = shape[3] > 0 && shape[3] <= 32 &&
                    shape[1] > 0 && shape[2] > 0;
                if (nhwc && (!nchw || shape[3] > 1)) {
                    outputNhwc = true;
                    outHeight = shape[1];
                    outWidth = shape[2];
                    channels = shape[3];
                } else if (nchw) {
                    outHeight = shape[2];
                    outWidth = shape[3];
                    channels = shape[1];
                }
            } else if (shape.size() == 3 && shape[0] == 1) {
                outHeight = shape[1];
                outWidth = shape[2];
            }
            if (outWidth <= 0 || outHeight <= 0 || channels <= 0 ||
                outWidth > 8192 || outHeight > 8192 || channels > 32 ||
                info.GetElementCount() < static_cast<std::size_t>(outWidth) *
                    static_cast<std::size_t>(outHeight) * static_cast<std::size_t>(channels)) {
                error = "The ONNX output must be a [1,H,W], [1,1,H,W], [1,H,W,1], or multi-class [1,C,H,W]/[1,H,W,C] float mask.";
                return false;
            }

            const auto *values = outputs.front().GetTensorData<float>();
            const float threshold = std::clamp(options.threshold, 0.0F, 1.0F);
            const float edgeSoftness = std::clamp(options.edgeSoftness, 0.0F, 1.0F);
            const float lowerEdge = std::max(0.0F, threshold - edgeSoftness * 0.5F);
            const float upperEdge = std::min(1.0F, threshold + edgeSoftness * 0.5F);
            const auto outputPlane = static_cast<std::size_t>(outHeight) *
                                     static_cast<std::size_t>(outWidth);
            for (std::uint32_t y = 0; y < mask.height; ++y) {
                auto *destination = mask.data + static_cast<std::size_t>(y) * mask.rowStrideBytes;
                const auto sourceY = std::min<std::uint32_t>(
                    static_cast<std::uint32_t>(outHeight - 1),
                    static_cast<std::uint32_t>((static_cast<std::uint64_t>(y) * outHeight) / mask.height));
                for (std::uint32_t x = 0; x < mask.width; ++x) {
                    const auto sourceX = std::min<std::uint32_t>(
                        static_cast<std::uint32_t>(outWidth - 1),
                        static_cast<std::uint32_t>((static_cast<std::uint64_t>(x) * outWidth) / mask.width));
                    const auto pixelIndex = static_cast<std::size_t>(sourceY) *
                                            static_cast<std::size_t>(outWidth) + sourceX;
                    float probability = 0.0F;
                    if (channels == 1) {
                        const float raw = values[pixelIndex];
                        probability = std::isfinite(raw) ? raw : 0.0F;
                        if (probability < 0.0F || probability > 1.0F)
                            probability = 1.0F / (1.0F + std::exp(-std::clamp(probability, -16.0F, 16.0F)));
                    } else {
                        float maxLogit = -std::numeric_limits<float>::infinity();
                        for (std::int64_t channel = 0; channel < channels; ++channel) {
                            const auto index = outputNhwc
                                ? pixelIndex * static_cast<std::size_t>(channels) + static_cast<std::size_t>(channel)
                                : static_cast<std::size_t>(channel) * outputPlane + pixelIndex;
                            if (std::isfinite(values[index]))
                                maxLogit = std::max(maxLogit, values[index]);
                        }
                        if (!std::isfinite(maxLogit)) {
                            probability = 0.0F;
                        } else {
                            double sum = 0.0;
                            double background = 0.0;
                            for (std::int64_t channel = 0; channel < channels; ++channel) {
                                const auto index = outputNhwc
                                    ? pixelIndex * static_cast<std::size_t>(channels) + static_cast<std::size_t>(channel)
                                    : static_cast<std::size_t>(channel) * outputPlane + pixelIndex;
                                const float value = std::isfinite(values[index]) ? values[index] : maxLogit;
                                const double score = std::exp(static_cast<double>(value - maxLogit));
                                sum += score;
                                if (channel == 0)
                                    background = score;
                            }
                            probability = sum > 0.0
                                ? static_cast<float>(1.0 - background / sum) : 0.0F;
                        }
                    }
                    float alpha = 0.0F;
                    if (edgeSoftness <= 0.0001F) {
                        alpha = probability >= threshold ? 1.0F : 0.0F;
                    } else if (probability >= upperEdge) {
                        alpha = 1.0F;
                    } else if (probability > lowerEdge) {
                        const float t = (probability - lowerEdge) /
                                        std::max(upperEdge - lowerEdge, 0.0001F);
                        alpha = t * t * (3.0F - 2.0F * t);
                    }
                    destination[x] = static_cast<std::uint8_t>(
                        std::clamp(std::lround(alpha * 255.0F), 0L, 255L));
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
