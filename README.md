# AI Background Studio

Free and open-source desktop software for background removal, replacement, blur and camera production on Windows and Linux.

## Implemented

- Qt Multimedia webcam discovery, default-device selection, manual selection and hot-plug refresh.
- Live capture and preview, camera start/stop, resolution and FPS controls.
- Frame count, observed FPS and frame-size statistics.
- Backend-neutral segmentation interface and optional ONNX Runtime CPU adapter.
- Local ONNX model validation and RGB-to-tensor preprocessing.
- Bounded asynchronous inference queue that drops stale pending frames instead of building latency.
- Binary grayscale mask output signal, adjustable threshold and QML status/counters.
- Background compositor with edge smoothing, feathered alpha and transparent RGBA output.
- Static image, video-frame and blurred-camera background modes.
- Asynchronous compositor worker with latest-value frame/mask slots and a 16-megapixel safety limit.
- Qt Quick composited preview and background controls.

A physical webcam is needed to validate camera capture. No model weights are bundled. The segmentation adapter expects the tensor contract documented in [docs/SEGMENTATION.md](docs/SEGMENTATION.md).

## Technology

- C++20, Qt 6.6+ (Core, Gui, Qml, Quick, Multimedia), CMake 3.24+
- Qt Quick / QML
- Optional ONNX Runtime C++ SDK (CPU)

## Build without ONNX Runtime

Install Qt 6.6+ and CMake 3.24+:

~~~bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build --build-config Release --output-on-failure
~~~

## Build with ONNX Runtime

Install the ONNX Runtime C++ SDK and configure with `-DAI_BACKGROUND_STUDIO_WITH_ONNXRUNTIME=ON -DONNXRUNTIME_ROOT=/path/to/onnxruntime`. See [docs/SEGMENTATION.md](docs/SEGMENTATION.md).

## Milestones

**Camera foundation:** device detection, selector, live capture/preview, resolution/FPS, frame pipeline.

**Segmentation foundation:** provider interface, optional ONNX CPU backend, local model validation, preprocessing/mask conversion, bounded worker queue, studio controls.

**Next:** complete build/test verification on Windows and Linux, then proceed to OBS and virtual-camera output. The compositor is implemented, but live performance and hardware/model compatibility have not yet been measured.
