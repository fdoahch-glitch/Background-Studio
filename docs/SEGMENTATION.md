# Segmentation engine

## Six stages delivered in this milestone

1. **Provider contract:** `SegmentationEngine` isolates model loading, inference and backend identity.
2. **ONNX Runtime CPU adapter:** optional C++ SDK integration. The default build remains buildable without ONNX Runtime and clearly reports that inference is unavailable.
3. **Model validation:** validates local file existence, readability, minimum size and `.onnx` extension. Model weights are not bundled or silently downloaded.
4. **Frame and mask processing:** converts Qt camera frames on the worker, resizes RGB to 256×256 NCHW in [0,1], and converts the first output tensor into a grayscale binary mask.
5. **Bounded asynchronous execution:** a single-slot latest-frame queue replaces stale frames under load; capture does not wait for inference and replaced frames are counted.
6. **Studio controls:** QML exposes local model path, load, enable/disable, threshold and processed/dropped counters. The mask is emitted through `maskReady(QImage)` for the compositor.

## ONNX model contract and limitations

The adapter expects one RGB NCHW input tensor shaped `[1,3,256,256]`, normalized to [0,1], and a first output tensor whose final two dimensions are mask height and width. Models with other layouts, normalization, multiple inputs or class-index outputs require a dedicated adapter. Output values in [0,1] are treated as probabilities; other values are treated as logits.

A valid extension does not prove model compatibility. Use weights whose license permits your intended distribution and verify their tensor contract before loading. No model weights are included.

## Build with ONNX Runtime

Install the ONNX Runtime C++ SDK, then configure:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt -DAI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME=ON -DONNXRUNTIME_ROOT=/path/to/onnxruntime
cmake --build build --config Release
ctest --test-dir build --build-config Release --output-on-failure
```

CMake searches for `onnxruntime_cxx_api.h` and the `onnxruntime` library below `ONNXRUNTIME_ROOT`. CPU is the baseline; DirectML is a separate future provider. Real-time performance is not claimed until measured on target hardware.

## Next milestone

Add temporal smoothing, edge refinement, alpha compositing, selectable background sources and profiling. The current output is a mask signal, not yet a replaced-background preview.
