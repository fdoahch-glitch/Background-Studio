# Native OBS Studio plugin build

The repository keeps two separate products:

- `ai-background-studio`: standalone Qt desktop application.
- `ai-background-studio-obs`: native libobs video-filter module. It has no Qt/QML dependency.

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

## Shared ONNX provider (required for segmentation)

A build without ONNX Runtime still registers the OBS filter, but it deliberately passes frames through. To enable segmentation, obtain an ONNX Runtime SDK and configure both the plugin and shared provider:

```bash
cmake -S . -B build-obs \
  -DAI_BACKGROUND_STUDIO_BUILD_APP=OFF \
  -DAI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN=ON \
  -DAI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME=ON \
  -DONNXRUNTIME_ROOT="/path/to/onnxruntime-sdk"
```

The same Qt-free engine is linked into the desktop app and OBS module when both targets are enabled.

## Current OBS filter behavior and constraints

With ONNX Runtime enabled and a compatible model loaded, the filter now runs the shared segmentation engine from OBS's asynchronous raw-video filter callback. It writes the predicted person mask into the frame's alpha channel. The camera therefore becomes transparent outside the mask, allowing the scene/source placed underneath it in OBS to act as the replacement background.

Current constraints are explicit:

- The raw-frame path currently accepts packed `VIDEO_FORMAT_RGBA` and `VIDEO_FORMAT_BGRA` only. Other formats are passed through unchanged; configure the camera/source to output RGBA or BGRA where that option exists.
- It is an alpha cutout, not yet an in-filter custom image/video background compositor. Put the desired background on a scene layer below the camera.
- Inference currently runs synchronously for each eligible frame on the ONNX Runtime CPU provider at the engine's fixed 256×256 input size. No frame skipping, temporal mask smoothing, edge matting, or DirectML acceleration is implemented yet.
- The ONNX engine currently assumes an RGB NCHW float input and a float mask output whose last two dimensions are height and width. Models with different tensor layouts, normalization, or output conventions need an adapter before use.
- The callback is for asynchronous video sources (typical webcam/capture sources). Synchronous sources do not use this raw async frame callback.

A successful compile is not proof of correct visual output. Final acceptance still requires building the ONNX-enabled Windows x64 module against a compatible OBS SDK, loading it in OBS, and testing a live camera for transparency, latency, frame rate, and stability.
