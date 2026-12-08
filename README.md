# AI Background Studio

Free and open-source desktop software for real-time background removal, replacement, blur and camera production on Windows and Linux.

## Current implementation

The application includes native camera discovery and capture through Qt Multimedia:

- Detects available webcams and selects the operating system's default camera when available.
- Supports manual device selection and re-detection after hot-plug changes.
- Starts and stops camera capture.
- Displays the real camera stream in the studio preview.
- Lists supported capture resolutions and selects a camera format matching the requested frame rate where available.
- Tracks received frame count, estimated FPS and frame dimensions.
- Exposes each captured QVideoFrame through a signal for the upcoming segmentation pipeline.

Camera access depends on operating-system permissions, device drivers and the selected camera backend. A physical webcam is required to validate actual capture.

## Technology

- C++20
- Qt 6.5+ (Core, Gui, Qml, Quick, Multimedia)
- CMake 3.24+
- Qt Quick / QML

Planned integrations: ONNX Runtime, FFmpeg, OBS WebSocket, Windows virtual camera and Linux V4L2/PipeWire.

## Build

Install CMake 3.24+, a C++20 compiler and Qt 6.5+ with Core, Gui, Qml, Quick and Multimedia modules.

~~~bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build --build-config Release --output-on-failure
~~~

## Fixed six-part camera milestone

1. Automatic webcam detection.
2. Device selector.
3. Live capture.
4. Live preview.
5. Resolution and FPS controls.
6. Frame pipeline for the AI segmentation engine.

These are implemented as one integrated camera workflow, not as disconnected demo screens.

## Next product milestones

- Segmentation inference and model management.
- Mask refinement and background compositing.
- OBS output integration.
- Packaging, profiling and release hardening.

See docs/ARCHITECTURE.md.
