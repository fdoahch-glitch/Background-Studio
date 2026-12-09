#include <obs-module.h>
#include <obs.h>

#include <algorithm>
#include <memory>
#include <string>

#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
#include "core/OnnxSegmentationEngine.h"
#endif

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("ai-background-studio", "en-US")

namespace {
constexpr const char *kFilterId = "ai_background_studio_filter";

struct FilterState {
    obs_source_t *context = nullptr;
    char *modelPath = nullptr;
    double threshold = 0.5;
#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
    std::unique_ptr<aibg::core::ISegmentationEngine> engine;
    bool modelLoaded = false;
#endif
};

const char *filterName(void *)
{
    return obs_module_text("AIBackgroundStudioFilter");
}

void *filterCreate(obs_data_t *settings, obs_source_t *source)
{
    auto *state = new FilterState{};
    state->context = source;
    state->threshold = obs_data_get_double(settings, "threshold");
    if (state->threshold <= 0.0 || state->threshold > 1.0)
        state->threshold = 0.5;
    const char *path = obs_data_get_string(settings, "model_path");
    state->modelPath = bstrdup(path ? path : "");
#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
    state->engine = aibg::core::createOnnxSegmentationEngine();
    if (path && path[0]) {
        std::string error;
        state->modelLoaded = state->engine->loadModel(path, error);
        if (!state->modelLoaded)
            blog(LOG_WARNING, "[AI Background Studio] ONNX model load failed: %s", error.c_str());
    }
#endif
    return state;
}

void filterUpdate(void *data, obs_data_t *settings)
{
    auto *state = static_cast<FilterState *>(data);
    if (!state)
        return;

    state->threshold = std::clamp(obs_data_get_double(settings, "threshold"), 0.05, 0.95);
    const char *path = obs_data_get_string(settings, "model_path");
    bfree(state->modelPath);
    state->modelPath = bstrdup(path ? path : "");
#ifdef AI_BACKGROUND_STUDIO_WITH_CORE_ONNX
    state->modelLoaded = false;
    if (state->engine) {
        std::string error;
        state->modelLoaded = state->engine->loadModel(path ? path : "", error);
        if (path && path[0] && !state->modelLoaded)
            blog(LOG_WARNING, "[AI Background Studio] ONNX model load failed: %s", error.c_str());
        else if (state->modelLoaded)
            blog(LOG_INFO, "[AI Background Studio] ONNX model loaded; inference backend ready.");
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
    obs_properties_add_text(properties, "engine_status",
        obs_module_text("EngineStatus"), OBS_TEXT_INFO);
    return properties;
}

void filterRender(void *data, gs_effect_t *)
{
    auto *state = static_cast<FilterState *>(data);
    if (!state || !state->context) {
        return;
    }

    // Native OBS filter lifecycle and rendering path are active. The filter
    // intentionally passes the frame through until the shared segmentation
    // engine and GPU compositing shader are connected in the next milestone.
    if (!obs_source_process_filter_begin(state->context, GS_RGBA,
                                         OBS_ALLOW_DIRECT_RENDERING))
        return;

    gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
    obs_source_process_filter_end(state->context, effect, 0, 0);
}

obs_source_info filterInfo = {};
} // namespace

bool obs_module_load(void)
{
    filterInfo.id = kFilterId;
    filterInfo.type = OBS_SOURCE_TYPE_FILTER;
    filterInfo.output_flags = OBS_SOURCE_VIDEO;
    filterInfo.get_name = filterName;
    filterInfo.create = filterCreate;
    filterInfo.destroy = filterDestroy;
    filterInfo.update = filterUpdate;
    filterInfo.get_defaults = filterDefaults;
    filterInfo.get_properties = filterProperties;
    filterInfo.video_render = filterRender;

    obs_register_source(&filterInfo);
    blog(LOG_INFO, "[AI Background Studio] Native OBS video filter registered.");
    return true;
}
