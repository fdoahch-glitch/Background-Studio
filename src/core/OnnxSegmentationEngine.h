#pragma once

#include "CoreFrame.h"

#include <memory>

namespace aibg::core {

// Available when AI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME is enabled.
std::unique_ptr<ISegmentationEngine> createOnnxSegmentationEngine();

} // namespace aibg::core
