# AI Background Studio

Free and open-source desktop software for real-time background removal, replacement, blur and camera production on Windows and Linux.

## Status

Initial foundation scaffold. The repository was empty during its first audit. This commit establishes the Qt 6 / CMake application shell and cross-platform CI. Camera capture, AI segmentation, compositing and OBS output are not implemented yet.

## Principles

- Windows and Linux support.
- Local-first processing; no cloud account required for core features.
- CPU fallback; GPU acceleration is optional.
- Replaceable AI models and inference providers.
- Incremental, tested changes; preserve working features.
- Document licenses for models, assets and dependencies.

## Technology

- C++20
- Qt 6.5+ (Core, Gui, Qml, Quick)
- CMake 3.24+
- Qt Quick / QML

Planned integrations: ONNX Runtime, FFmpeg, OBS WebSocket, Windows virtual camera and Linux V4L2/PipeWire.

## Build

Install CMake 3.24+, a C++20 compiler and Qt 6.5+ with Core, Gui, Qml and Quick.

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt
cmake --build build --config Release
```

## Roadmap

1. Desktop shell and CI.
2. Camera discovery and live preview.
3. Segmentation inference abstraction and CPU model.
4. Mask refinement and background compositing.
5. OBS output integration.
6. Packaging, profiling and release hardening.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Licensing

The project intends to use GPL-3.0-or-later. A complete license file will be added before the first public binary release. Until then, do not assume this initial scaffold grants redistribution rights beyond applicable copyright law.
