# Native OBS Studio plugin build

The repository keeps two separate products:

- `ai-background-studio`: standalone Qt desktop application.
- `ai-background-studio-obs`: native libobs video-filter module. It has no Qt/QML dependency.

## Ready-to-install Windows x64 package

The successful GitHub Actions workflow publishes an artifact named `background-studio-obs-windows-x64`. Download it from the latest successful [Build and test workflow run](https://github.com/fdoahch-glitch/Background-Studio/actions). The archive contains the OBS module, ONNX Runtime CPU DLLs, English locale, and the bundled Apache-2.0 MediaPipe Selfie Multiclass model.

1. Create `%APPDATA%\\obs-studio\\plugins\\ai-background-studio`.
2. Extract the archive contents directly into that folder. The resulting layout must be:
   - `bin/64bit/ai-background-studio.dll`
   - `bin/64bit/onnxruntime.dll`
   - `bin/64bit/onnxruntime_providers_shared.dll`
   - `data/locale/en-US.ini`
   - `data/models/selfie_multiclass_256x256.onnx`
3. Restart OBS Studio.
4. Add a **Video Capture Device**, open its Filters, add **AI Background Studio (native filter)**, and leave the custom model path empty to use the bundled model. Adjust the threshold and edge softness. Put the replacement background source below the camera source in the scene.

The package is x64 and was compiled against the OBS SDK produced by the official plugin-template dependency build in CI. It is not yet validated against a physical webcam or every installed OBS release; test the camera format and live performance on the target OBS installation.

## Linux (Ubuntu 24.04)

Install the OBS development package and build tools:

```bash
sudo apt-get update
sudo apt-get install -y cmake ninja-build build-essential libobs-dev
cmake -S . -B build-obs -G Ninja \
  -DAI_BACKGROUND_STUDIO_BUILD_APP=OFF \
  -DAI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN=ON \
  -DBUILD_TESTING=ON
cmake --build build-obs --config Release
ctest --test-dir build-obs --output-on-failure
```

To install into the current user's OBS plugin directory:

```bash
cmake -S . -B build-obs -G Ninja \
  -DAI_BACKGROUND_STUDIO_BUILD_APP=OFF \
  -DAI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN=ON \
  -DOBS_PLUGIN_INSTALL_DIR="$HOME/.config/obs-studio/plugins/ai-background-studio"
cmake --build build-obs --config Release
cmake --install build-obs
```

## Windows x64

Use Visual Studio 2022 and the OBS/libobs SDK built for the same architecture and compatible OBS release as the target installation. OBS's official plugin-template build system downloads the matching OBS source and dependency bundles and builds the exported libobs SDK; point `OBS_SDK_ROOT` at that installed SDK prefix.

```powershell
cmake -S . -B build-obs -G "Visual Studio 17 2022" -A x64 `
  -DAI_BACKGROUND_STUDIO_BUILD_APP=OFF `
  -DAI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN=ON `
  -DOBS_SDK_ROOT="C:/path/to/obs-sdk" `
  -DOBS_PLUGIN_INSTALL_DIR="$env:APPDATA/obs-studio/plugins/ai-background-studio"
cmake --build build-obs --config Release
cmake --install build-obs --config Release
```

The module is installed under `bin/64bit` and its locale under `data/locale`.

## ONNX Runtime and a compatible person model

A build without ONNX Runtime still registers the OBS filter, but it deliberately passes frames through. To enable segmentation, obtain an ONNX Runtime SDK and configure both the plugin and shared provider:

```bash
cmake -S . -B build-obs \
  -DAI_BACKGROUND_STUDIO_BUILD_APP=OFF \
  -DAI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN=ON \
  -DAI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME=ON \
  -DONNXRUNTIME_ROOT="/path/to/onnxruntime-sdk"
```

A lightweight Apache-2.0 model that the adapter now supports is [MediaPipe Selfie Multiclass 256x256 converted to ONNX](https://huggingface.co/senty-au/selfie_multiclass_256x256-ONNX). Download its `onnx/model.onnx` file and select it in the filter's Model Path setting. The model expects RGB NHWC float input in [0,1] and returns six NHWC class logits; the adapter applies softmax and combines the five person classes (hair, skin, face, clothes, accessories) as the foreground matte.

```bash
curl -L --fail \
  "https://huggingface.co/senty-au/selfie_multiclass_256x256-ONNX/resolve/main/onnx/model.onnx?download=true" \
  -o selfie_multiclass_256x256.onnx
echo "35ec1ecd9ee7f85073c99c00020b7f6751b69506eeacf683bc8665f6117f85b0  selfie_multiclass_256x256.onnx" | sha256sum --check
```

The ONNX engine supports RGB NCHW and NHWC 256×256 float inputs, and single-channel probability/logit masks or multi-class NCHW/NHWC float outputs. The CI also generates a tiny deterministic fixture model to test exact pixel output and downloads the real MediaPipe-derived model to smoke-test actual model loading and inference. The fixture is only an adapter test, not a person detector.

The same Qt-free engine is linked into the desktop app and OBS module when both targets are enabled.

## Current OBS filter behavior and constraints

With ONNX Runtime enabled and a compatible model loaded, the filter runs the shared segmentation engine from OBS's asynchronous raw-video filter callback. It writes the predicted person mask into the frame's alpha channel. The camera therefore becomes transparent outside the mask, allowing the scene/source placed underneath it in OBS to act as the replacement background.

Current constraints are explicit:

- The raw-frame path currently accepts packed `VIDEO_FORMAT_RGBA` and `VIDEO_FORMAT_BGRA` only. Other formats are passed through unchanged; configure the camera/source to output RGBA or BGRA where that option exists.
- It is an alpha cutout, not yet an in-filter custom image/video background compositor. Put the desired background on a scene layer below the camera.
- Inference currently runs synchronously for each eligible frame on the ONNX Runtime CPU provider at the engine's fixed 256×256 input size. No frame skipping, temporal mask smoothing, or DirectML acceleration is implemented yet.
- Input preprocessing stretches the source frame to a square 256×256 image. Aspect-preserving crop/letterbox and model-specific normalization profiles are not yet configurable.
- The callback is for asynchronous video sources (typical webcam/capture sources). Synchronous sources do not use this raw async frame callback.

A successful compile and model smoke test are not proof of good live-camera quality. Final acceptance still requires building the ONNX-enabled Windows x64 module against a compatible OBS SDK, loading it in OBS, and testing a live camera for transparency, latency, frame rate, and stability.
