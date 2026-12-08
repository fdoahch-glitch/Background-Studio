# Architecture

## Implemented: camera capture foundation

Qt Multimedia provides the cross-platform camera backend. Qt Core's CameraPermission requests and tracks camera access on platforms that require runtime authorization. The QML studio owns device enumeration, selection, camera activation, format selection and live preview. The camera's VideoOutput sink is attached to the C++ FramePipeline.

### Capture data path

Camera device -> Qt Multimedia camera backend -> QVideoSink -> FramePipeline -> frameReady(QVideoFrame) -> future segmentation worker.

The FramePipeline counts frames, estimates observed FPS, records frame dimensions and emits each valid frame. The frame callback uses a direct connection so it does not enqueue an unbounded number of frames onto the UI event queue. Downstream consumers must hand work to a bounded worker queue and must not block the capture callback.

### Device and format behavior

- The default camera is selected automatically when the platform reports one.
- If no default is marked, the first available camera is selected.
- The device list is refreshed when Qt Multimedia reports camera hot-plug changes.
- The UI lists distinct resolutions exposed by the selected camera.
- The requested FPS is matched against the selected resolution's supported camera formats; when an exact FPS is unavailable, the closest supported format is chosen.

## Planned modules

- **Inference:** replaceable model interface, initially ONNX Runtime CPU.
- **Mask processing:** temporal smoothing, edge refinement and optional morphology.
- **Compositor:** alpha composition, background image/video, blur and color correction.
- **Renderer:** GPU path where available, CPU fallback.
- **Output:** preview, encoded files, virtual camera and OBS plugin/IPC integration.
- **Settings:** versioned local configuration and device profiles.

## Engineering constraints

1. Never block the UI thread with capture, inference or encoding.
2. Keep frame queues bounded and use explicit back-pressure in downstream workers.
3. Make pixel format, color space, stride and frame timestamps explicit.
4. Keep inference providers replaceable.
5. Do not require a discrete GPU.
6. Keep platform-specific camera and virtual-camera code behind interfaces.
7. Add tests before changing established behavior.
8. Treat real-device validation separately from CI compilation and unit tests.
