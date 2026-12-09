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

## Shared ONNX provider

When an ONNX Runtime SDK is available, both targets can link the same Qt-free engine:

```bash
cmake -S . -B build-obs \
  -DAI_BACKGROUND_STUDIO_BUILD_APP=OFF \
  -DAI_BACKGROUND_STUDIO_BUILD_OBS_PLUGIN=ON \
  -DAI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME=ON \
  -DONNXRUNTIME_ROOT="/path/to/onnxruntime-sdk"
```

## Current implementation boundary

The native module registers an OBS video filter and stores the ONNX model path and threshold. The shared ONNX Runtime engine is implemented and the desktop app has an adapter to it. The OBS filter can load the model when the shared provider is enabled, but it currently renders the original frame unchanged. Per-frame inference, mask transport and GPU background compositing remain under development. A successful module build alone is not considered proof of a working background-removal filter; final acceptance requires loading it in OBS Studio on Windows x64 and testing with a live camera source.
