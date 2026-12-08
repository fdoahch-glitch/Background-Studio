# Architecture

## Current scaffold

The first milestone is a native Qt 6 / QML desktop shell built with CMake and C++20. It deliberately contains no fake camera feed or placeholder AI output.

## Planned modules

- **Capture:** camera enumeration and frame acquisition.
  - Windows: Media Foundation / Qt Multimedia backend.
  - Linux: V4L2 and PipeWire, selected according to Qt/platform support.
- **Inference:** replaceable model interface, initially ONNX Runtime CPU.
- **Mask processing:** temporal smoothing, edge refinement and optional morphology.
- **Compositor:** alpha composition, background image/video, blur and color correction.
- **Renderer:** GPU path where available, CPU fallback.
- **Output:** preview, encoded files, virtual camera and OBS plugin/IPC integration.
- **Settings:** versioned local configuration and device profiles.

## Data flow

Camera frames -> normalized frame format -> inference -> segmentation mask -> mask refinement -> compositor -> preview/output.

## Engineering constraints

1. Never block the UI thread with capture, inference or encoding.
2. Use bounded frame queues and explicit back-pressure.
3. Make pixel format, color space, stride and frame timestamps explicit.
4. Keep inference providers replaceable.
5. Do not require a discrete GPU.
6. Keep platform-specific camera and virtual-camera code behind interfaces.
7. Add tests before changing established behavior.

## Initial milestones

- M0: repository scaffold and CI.
- M1: camera discovery and live preview.
- M2: ONNX inference abstraction and segmentation.
- M3: background compositor and effects.
- M4: OBS output and virtual camera.
- M5: packaging, profiling and release validation.
