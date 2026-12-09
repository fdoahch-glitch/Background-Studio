#include <obs-module.h>
#include <obs.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
#include "core/AlphaMatte.h"
#include "core/OnnxSegmentationEngine.h"
#endif

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("ai-background-studio", "en-US")

namespace {
constexpr const char *kFilterId = "ai_background_studio_filter";
constexpr std::uint64_t kMaxFramePixels = 16ULL * 1024ULL * 1024ULL;

struct FilterState {
    obs_source_t *context = nullptr;
    char *modelPath = nullptr;
    std::atomic<double> threshold{0.5};
    std::atomic<double> edgeSoftness{0.12};
    std::atomic<bool> warnedUnsupportedFormat{false};
    std::atomic<bool> warnedInferenceFailure{false};
#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
    std::unique_ptr<aibg::core::ISegmentationEngine> engine;
    std::atomic<bool> modelLoaded{false};
#endif
};

const char *filterName(void *)
{
    return obs_module_text("AIBackgroundStudioFilter");
}

char *resolveModelPath(const char *configuredPath)
{
    if (configuredPath && configuredPath[0])
        return bstrdup(configuredPath);

    // obs_module_file resolves files relative to this plugin's installed data
    // directory. The CI/release bundle includes this default Apache-2.0 model.
    return obs_module_file("models/selfie_multiclass_256x256.onnx");
}


void *filterCreate(obs_data_t *settings, obs_source_t *source)
{
    auto *state = new FilterState{};
    state->context = source;
    double threshold = obs_data_get_double(settings, "threshold");
    if (threshold <= 0.0 || threshold > 1.0)
        threshold = 0.5;
    state->threshold.store(threshold, std::memory_order_relaxed);
    double edgeSoftness = obs_data_get_double(settings, "edge_softness");
    if (edgeSoftness < 0.0 || edgeSoftness > 0.5)
        edgeSoftness = 0.12;
    state->edgeSoftness.store(edgeSoftness, std::memory_order_relaxed);

    const char *path = obs_data_get_string(settings, "model_path");
    state->modelPath = resolveModelPath(path);
#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
    state->engine = aibg::core::createOnnxSegmentationEngine();
    if (state->modelPath && state->modelPath[0]) {
        std::string error;
        const bool loaded = state->engine->loadModel(state->modelPath, error);
        state->modelLoaded.store(loaded, std::memory_order_release);
        if (!loaded)
            blog(LOG_WARNING, "[AI Background Studio] ONNX model load failed: %s", error.c_str());
        else
            blog(LOG_INFO, "[AI Background Studio] Bundled or selected ONNX model loaded.");
    } else {
        blog(LOG_WARNING, "[AI Background Studio] No ONNX model path configured and bundled model was not found.");
    }
#endif
    return state;
}

void filterUpdate(void *data, obs_data_t *settings)
{
    auto *state = static_cast<FilterState *>(data);
    if (!state)
        return;

    state->threshold.store(
        std::clamp(obs_data_get_double(settings, "threshold"), 0.05, 0.95),
        std::memory_order_relaxed);
    state->edgeSoftness.store(
        std::clamp(obs_data_get_double(settings, "edge_softness"), 0.0, 0.5),
        std::memory_order_relaxed);
    const char *path = obs_data_get_string(settings, "model_path");
    bfree(state->modelPath);
    state->modelPath = resolveModelPath(path);
#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
    state->modelLoaded.store(false, std::memory_order_release);
    if (state->engine) {
        std::string error;
        const char *resolvedPath = state->modelPath ? state->modelPath : "";
        const bool loaded = state->engine->loadModel(resolvedPath, error);
        state->modelLoaded.store(loaded, std::memory_order_release);
        if (!loaded && resolvedPath[0])
            blog(LOG_WARNING, "[AI Background Studio] ONNX model load failed: %s", error.c_str());
        else if (loaded)
            blog(LOG_INFO, "[AI Background Studio] ONNX model loaded; live frame inference enabled.");
    }
#endif
}

void filterDestroy(void *data)
{
    auto *state = static_cast<FilterState *>(data);
    if (!state)
        return;
    bfree(state->modelPath);
    delete state;
}

void filterDefaults(obs_data_t *settings)
{
    obs_data_set_default_double(settings, "threshold", 0.5);
    obs_data_set_default_double(settings, "edge_softness", 0.12);
    obs_data_set_default_string(settings, "model_path", "");
}

obs_properties_t *filterProperties(void *)
{
    obs_properties_t *properties = obs_properties_create();
    obs_properties_add_path(properties, "model_path",
        obs_module_text("ModelPath"), OBS_PATH_FILE,
        "ONNX models (*.onnx);;All files (*.*)", nullptr);
    obs_properties_add_float_slider(properties, "threshold",
        obs_module_text("Threshold"), 0.05, 0.95, 0.01);
    obs_properties_add_float_slider(properties, "edge_softness",
        obs_module_text("EdgeSoftness"), 0.0, 0.5, 0.01);
    obs_properties_add_text(properties, "engine_status",
        obs_module_text("EngineStatus"), OBS_TEXT_INFO);
    return properties;
}

// OBS calls filter_video for asynchronous video filters. Process only packed
// RGBA/BGRA frames: other camera formats are returned untouched rather than
// risking corruption. The segmentation mask is written to the frame alpha
// channel, so the OBS scene below the camera becomes the replacement backdrop.
obs_source_frame *filterVideo(void *data, obs_source_frame *frame)
{
    auto *state = static_cast<FilterState *>(data);
    if (!state || !frame || !frame->data[0])
        return frame;

#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
    if (!state->engine || !state->modelLoaded.load(std::memory_order_acquire))
        return frame;

    aibg::core::PixelFormat pixelFormat;
    switch (frame->format) {
    case VIDEO_FORMAT_RGBA:
        pixelFormat = aibg::core::PixelFormat::RGBA8;
        break;
    case VIDEO_FORMAT_BGRA:
        pixelFormat = aibg::core::PixelFormat::BGRA8;
        break;
    default:
        if (!state->warnedUnsupportedFormat.exchange(true, std::memory_order_relaxed))
            blog(LOG_WARNING, "[AI Background Studio] This source format is not supported yet; use RGBA or BGRA.");
        return frame;
    }

    if (frame->width == 0 || frame->height == 0 ||
        static_cast<std::uint64_t>(frame->width) * frame->height > kMaxFramePixels ||
        frame->linesize[0] < frame->width * 4U)
        return frame;

    try {
        const std::size_t pixelCount =
            static_cast<std::size_t>(frame->width) * frame->height;
        std::vector<std::uint8_t> mask(pixelCount);
        const aibg::core::ConstImageView input{
            frame->data[0], frame->width, frame->height, frame->linesize[0], pixelFormat
        };
        const aibg::core::MutableImageView output{
            mask.data(), frame->width, frame->height, frame->width,
            aibg::core::PixelFormat::Gray8
        };
        const aibg::core::SegmentationOptions options{
            static_cast<float>(state->threshold.load(std::memory_order_relaxed)),
            static_cast<float>(state->edgeSoftness.load(std::memory_order_relaxed))
        };
        std::string error;
        if (!state->engine->segment(input, options, output, error)) {
            if (!state->warnedInferenceFailure.exchange(true, std::memory_order_relaxed))
                blog(LOG_WARNING, "[AI Background Studio] Frame segmentation failed: %s", error.c_str());
            return frame;
        }
        state->warnedInferenceFailure.store(false, std::memory_order_relaxed);

        const aibg::core::MutableImageView colorView{
            frame->data[0], frame->width, frame->height, frame->linesize[0], pixelFormat
        };
        const aibg::core::ConstImageView maskView{
            mask.data(), frame->width, frame->height, frame->width,
            aibg::core::PixelFormat::Gray8
        };
        if (!aibg::core::applyAlphaMask(colorView, maskView) &&
            !state->warnedInferenceFailure.exchange(true, std::memory_order_relaxed))
            blog(LOG_WARNING, "[AI Background Studio] Could not apply segmentation alpha mask.");
    } catch (const std::exception &exception) {
        blog(LOG_WARNING, "[AI Background Studio] Could not process frame: %s", exception.what());
    }
#else
    (void)frame;
#endif
    return frame;
}

obs_source_info filterInfo = {};
} // namespace

bool obs_module_load(void)
{
    filterInfo.id = kFilterId;
    filterInfo.type = OBS_SOURCE_TYPE_FILTER;
    // Async camera frames are processed on OBS's raw-frame filter callback.
    filterInfo.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC;
    filterInfo.get_name = filterName;
    filterInfo.create = filterCreate;
    filterInfo.destroy = filterDestroy;
    filterInfo.update = filterUpdate;
    filterInfo.get_defaults = filterDefaults;
    filterInfo.get_properties = filterProperties;
    filterInfo.filter_video = filterVideo;

    obs_register_source(&filterInfo);
    blog(LOG_INFO, "[AI Background Studio] Native OBS video filter registered.");
    return true;
}
