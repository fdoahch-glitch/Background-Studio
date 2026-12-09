# Architecture

## Camera capture foundation

Qt Multimedia provides cross-platform camera discovery, permissions, device selection, format selection and live preview. The camera's VideoOutput sink is attached to the C++ FramePipeline.

Camera -> Qt Multimedia -> QVideoSink -> FramePipeline -> frameReady(QVideoFrame) -> SegmentationService bounded queue -> inference worker -> maskReady(QImage).

FramePipeline counts valid frames, estimates observed FPS and records frame dimensions. SegmentationService uses a single-slot latest-frame queue. If inference falls behind, an older pending frame is replaced and counted; capture never waits for model inference and memory use remains bounded.

## Segmentation foundation

- Backend-neutral `SegmentationEngine` contract for loading and inference.
- Optional ONNX Runtime CPU adapter, enabled explicitly at CMake configuration.
- Local model validation; no model weights are bundled or downloaded.
- RGB preprocessing to a 256×256 NCHW tensor and grayscale mask conversion.
- Worker-thread inference with a single pending frame and stale-frame drop counter.
- QML controls for model path, loading, enable/disable, threshold and inference counters.

The ONNX adapter's expected tensor contract and limitations are documented in [SEGMENTATION.md](SEGMENTATION.md). The default build without ONNX Runtime remains functional as a camera studio and reports that segmentation is unavailable.

## Background compositor

The compositor receives the original camera frame and the latest segmentation mask through independent latest-value slots. A dedicated worker converts frames, refines the mask, applies alpha and composes the selected background. The slots are bounded: new frames and masks replace pending values rather than accumulating latency.

- Mask refinement: bounded box smoothing and feather control.
- Alpha output: RGBA foreground with transparent pixels outside the subject.
- Static background: local image loaded by the compositor and center-cropped to fill the camera frame.
- Video background: a Qt Multimedia QVideoSink supplies the latest decoded video frame.
- Blur background: bounded-radius CPU blur of the camera image.
- Qt Quick preview: custom painted item displays compositor output above the camera preview.
- Input guard: compositor rejects frames above 16 megapixels or 4096 pixels on either axis.

The compositor is CPU-based and its real-time performance depends on camera resolution, mask model, CPU and frame rate. A physical webcam and an ONNX model are required to validate the complete live path. No model weights are bundled.

## Device and format behavior

- Selects the operating-system default camera when available, otherwise the first available device.
- Refreshes the device list on camera hot-plug notifications.
- Lists supported resolutions and matches requested FPS to an available camera format.

## Engineering constraints

1. Never block the UI thread with capture, inference or encoding.
2. Keep frame queues bounded and apply explicit back-pressure.
3. Make pixel format, color space, stride and timestamps explicit at processing boundaries.
4. Keep inference providers replaceable.
5. Do not require a discrete GPU.
6. Keep platform-specific camera and virtual-camera code behind interfaces.
7. Add tests before changing established behavior.
8. Validate physical devices and model performance separately from CI compilation.
