import QtQuick
import QtCore
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
import QtQuick.Dialogs
import AIBackgroundStudio 1.0

ApplicationWindow {
    id: window
    width: 1440
    height: 900
    minimumWidth: 1050
    minimumHeight: 680
    visible: true
    title: "AI Background Studio"
    color: "#101318"
    property color panelColor: "#191e26"
    property color borderColor: "#2b333f"
    property color mutedText: "#929dac"
    property bool cameraEnabled: true
    property bool permissionRequestPending: false
    property int selectedDeviceIndex: -1
    property var availableResolutions: []
    property var availableFrameRates: []
    property string cameraStatus: "Buscando cámaras..."
    property string cameraError: ""

    FileDialog {
        id: backgroundImageDialog
        title: "Seleccionar imagen de fondo"
        nameFilters: ["Imágenes (*.png *.jpg *.jpeg *.webp *.bmp)"]
        onAccepted: compositorService.setBackgroundImage(selectedFile.toLocalFile())
    }
    FileDialog {
        id: backgroundVideoDialog
        title: "Seleccionar vídeo de fondo"
        nameFilters: ["Vídeos (*.mp4 *.mov *.mkv *.webm *.avi)"]
        onAccepted: {
            backgroundPlayer.source = selectedFile
            backgroundPlayer.play()
            compositorService.setMode("video")
        }
    }
    MediaPlayer {
        id: backgroundPlayer
        loops: MediaPlayer.Infinite
        videoOutput: backgroundVideoOutput
        audioOutput: null
    }
    VideoOutput {
        id: backgroundVideoOutput
        width: 2
        height: 2
        visible: false
    }

    MediaDevices {
        id: mediaDevices
        onVideoInputsChanged: Qt.callLater(window.refreshCameras)
    }
    CameraPermission {
        id: cameraPermission
        onStatusChanged: {
            window.permissionRequestPending = false
            if (status === Qt.PermissionStatus.Granted) {
                window.cameraStatus = "Permiso concedido · cámara disponible"
                window.cameraEnabled = true
            } else if (status === Qt.PermissionStatus.Denied) {
                window.cameraStatus = "Permiso de cámara denegado"
                window.cameraError = "Autoriza el acceso a la cámara en la configuración de privacidad del sistema."
            }
        }
    }
    Camera {
        id: camera
        cameraDevice: window.selectedDeviceIndex >= 0 && window.selectedDeviceIndex < mediaDevices.videoInputs.length
                      ? mediaDevices.videoInputs[window.selectedDeviceIndex] : mediaDevices.defaultVideoInput
        active: window.cameraEnabled && window.selectedDeviceIndex >= 0 && cameraPermission.status === Qt.PermissionStatus.Granted
        onActiveChanged: {
            if (active) { window.cameraStatus = "Cámara iniciando..."; window.cameraError = "" }
            else if (window.selectedDeviceIndex >= 0 && window.cameraEnabled) window.cameraStatus = "Cámara detenida"
        }
        onErrorOccurred: function(error, errorString) {
            if (error !== Camera.NoError) { window.cameraError = errorString; window.cameraStatus = "Error de cámara" }
        }
        onCameraDeviceChanged: Qt.callLater(window.refreshFormats)
    }
    CaptureSession { camera: camera; videoOutput: videoOutput }

    function refreshCameras() {
        const inputs = mediaDevices.videoInputs
        if (!inputs || inputs.length === 0) {
            selectedDeviceIndex = -1; cameraEnabled = false
            cameraStatus = "No se detectaron cámaras"; cameraError = ""; deviceSelector.currentIndex = -1
            availableResolutions = []
            availableFrameRates = []
            return
        }
        if (cameraPermission.status === Qt.PermissionStatus.Undetermined && !permissionRequestPending) {
            permissionRequestPending = true
            cameraPermission.request()
        }
        let nextIndex = -1
        for (let i = 0; i < inputs.length; ++i) {
            if (inputs[i].isDefault) { nextIndex = i; break }
        }
        if (nextIndex < 0) nextIndex = 0
        selectedDeviceIndex = nextIndex
        deviceSelector.currentIndex = nextIndex
        cameraEnabled = true
        cameraStatus = "Cámara detectada · iniciando"
        cameraError = ""
        refreshFormats()
    }
    function refreshFormats() {
        const inputs = mediaDevices.videoInputs
        if (selectedDeviceIndex < 0 || selectedDeviceIndex >= inputs.length) { availableResolutions = []; return }
        const formats = inputs[selectedDeviceIndex].videoFormats
        const unique = []
        for (let i = 0; i < formats.length; ++i) {
            const size = formats[i].resolution
            const key = size.width + "x" + size.height
            if (size.width > 0 && size.height > 0 && unique.indexOf(key) < 0) unique.push(key)
        }
        availableResolutions = unique
        if (unique.length > 0) {
            const current = camera.cameraFormat.resolution
            const currentKey = current.width + "x" + current.height
            const found = unique.indexOf(currentKey)
            resolutionSelector.currentIndex = found >= 0 ? found : 0
            refreshFrameRates()
        } else {
            availableFrameRates = []
        }
    }
    function refreshFrameRates() {
        if (selectedDeviceIndex < 0 || resolutionSelector.currentIndex < 0) {
            availableFrameRates = []
            return
        }
        const parts = availableResolutions[resolutionSelector.currentIndex].split("x")
        const targetWidth = Number(parts[0]), targetHeight = Number(parts[1])
        const formats = mediaDevices.videoInputs[selectedDeviceIndex].videoFormats
        const supported = []
        for (let i = 0; i < formats.length; ++i) {
            const format = formats[i], size = format.resolution
            if (size.width !== targetWidth || size.height !== targetHeight) continue
            const actualRate = String(Math.round(format.maxFrameRate))
            if (Number(actualRate) > 0 && supported.indexOf(actualRate) < 0)
                supported.push(actualRate)
        }
        supported.sort((a, b) => Number(a) - Number(b))
        availableFrameRates = supported
        let preferred = supported.indexOf("30")
        if (preferred < 0) preferred = supported.length > 0 ? 0 : -1
        fpsSelector.currentIndex = preferred
        applyCameraFormat()
    }
    function applyCameraFormat() {
        if (selectedDeviceIndex < 0 || selectedDeviceIndex >= mediaDevices.videoInputs.length) return
        if (resolutionSelector.currentIndex < 0 || resolutionSelector.currentIndex >= availableResolutions.length) return
        const parts = availableResolutions[resolutionSelector.currentIndex].split("x")
        const targetWidth = Number(parts[0]), targetHeight = Number(parts[1])
        const targetFps = Number(fpsSelector.currentText)
        const formats = mediaDevices.videoInputs[selectedDeviceIndex].videoFormats
        let selectedFormat = null, bestScore = Number.MAX_VALUE
        for (let i = 0; i < formats.length; ++i) {
            const candidate = formats[i], size = candidate.resolution
            if (size.width !== targetWidth || size.height !== targetHeight) continue
            const maxRate = candidate.maxFrameRate
            const score = Math.abs(targetFps - maxRate)
            if (score < bestScore) { bestScore = score; selectedFormat = candidate }
        }
        if (selectedFormat !== null) camera.cameraFormat = selectedFormat
    }
    function chooseDevice(index) {
        if (index < 0 || index >= mediaDevices.videoInputs.length) return
        selectedDeviceIndex = index
        cameraError = ""; cameraStatus = "Cambiando cámara..."; cameraEnabled = true
        refreshFormats()
    }

    header: ToolBar {
        background: Rectangle { color: "#171c23"; border.color: window.borderColor }
        RowLayout {
            anchors.fill: parent; anchors.leftMargin: 22; anchors.rightMargin: 22; spacing: 12
            Rectangle { width: 30; height: 30; radius: 9; color: "#263b5c"; Text { anchors.centerIn: parent; text: "AI"; color: "#dce9ff"; font.bold: true } }
            Label { text: "BACKGROUND STUDIO"; color: "#f2f5fa"; font.pixelSize: 14; font.bold: true; font.letterSpacing: 1.1 }
            Label { text: "CAPTURA 0.2"; color: window.mutedText; font.pixelSize: 11 }
            Item { Layout.fillWidth: true }
            Rectangle {
                radius: 10; color: framePipeline.connected ? "#18372c" : "#292f39"
                implicitWidth: stateLabel.implicitWidth + 20; implicitHeight: 28
                Label { id: stateLabel; anchors.centerIn: parent; text: framePipeline.connected ? "FLUJO DE VIDEO CONECTADO" : "INICIANDO FLUJO"; color: framePipeline.connected ? "#8fd6b0" : "#bdc7d4"; font.pixelSize: 9; font.bold: true }
            }
        }
    }
    RowLayout {
        anchors.fill: parent; anchors.margins: 18; spacing: 16
        Rectangle {
            Layout.preferredWidth: 220; Layout.fillHeight: true; radius: 12; color: window.panelColor; border.color: window.borderColor
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 14; spacing: 8
                Label { text: "STUDIO"; color: window.mutedText; font.pixelSize: 10; font.bold: true; Layout.bottomMargin: 8 }
                Repeater {
                    model: [["⌂", "Inicio"], ["◉", "Cámara"], ["▧", "Fondos"], ["✧", "Efectos"], ["◎", "Inteligencia artificial"], ["▣", "Salida y OBS"]]
                    delegate: Rectangle {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true; height: 42; radius: 8; color: index === 1 ? "#26364d" : "transparent"
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 10; spacing: 11
                            Label { text: modelData[0]; color: index === 1 ? "#a9cbff" : window.mutedText; font.pixelSize: 17 }
                            Label { text: modelData[1]; color: index === 1 ? "#f1f6ff" : "#c0c8d3"; font.pixelSize: 12 }
                            Item { Layout.fillWidth: true }
                        }
                    }
                }
                Item { Layout.fillHeight: true }
                Rectangle {
                    Layout.fillWidth: true; radius: 8; color: "#202833"; border.color: window.borderColor; implicitHeight: 82
                    Column {
                        anchors.fill: parent; anchors.margins: 10; spacing: 5
                        Label { text: "ESTADO DE CÁMARA"; color: window.mutedText; font.pixelSize: 9; font.bold: true }
                        Label { text: window.cameraStatus; color: window.cameraError.length ? "#ef9a9a" : "#8fd6b0"; font.pixelSize: 11; wrapMode: Text.WordWrap }
                    }
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 14
            RowLayout {
                Layout.fillWidth: true
                Label { text: "Estudio de cámara"; color: "#f2f5fa"; font.pixelSize: 23; font.bold: true }
                Item { Layout.fillWidth: true }
                Label { text: mediaDevices.videoInputs.length + " dispositivo(s)"; color: window.mutedText; font.pixelSize: 11 }
            }
            Rectangle {
                Layout.fillWidth: true; Layout.fillHeight: true; radius: 14; color: "#080a0e"; border.color: window.borderColor; clip: true
                VideoOutput { id: videoOutput; anchors.fill: parent; fillMode: VideoOutput.PreserveAspectFit }
                CompositedPreview {
                    id: compositePreview
                    anchors.fill: parent
                    visible: compositorService.hasComposite
                }
                Rectangle {
                    anchors.centerIn: parent; width: placeholderColumn.implicitWidth + 48; height: placeholderColumn.implicitHeight + 40
                    radius: 12; color: "#d90b0e12"
                    visible: !camera.active || framePipeline.frameCount === 0
                    Column {
                        id: placeholderColumn; anchors.centerIn: parent; spacing: 10
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: mediaDevices.videoInputs.length === 0 ? "◉" : "◌"; color: "#9fc4ff"; font.pixelSize: 34 }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: mediaDevices.videoInputs.length === 0 ? "No se encontró una webcam" : "Conectando con la cámara..."; color: "#e8edf5"; font.pixelSize: 16; font.bold: true }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: window.cameraError.length ? window.cameraError : "La imagen aparecerá aquí cuando el dispositivo esté activo."; color: window.mutedText; font.pixelSize: 11; wrapMode: Text.WordWrap }
                    }
                }
                Rectangle {
                    anchors.left: parent.left; anchors.top: parent.top; anchors.margins: 14; radius: 7
                    color: "#b0101318"; width: liveLabel.implicitWidth + 18; height: 27
                    visible: camera.active && framePipeline.frameCount > 0
                    Row {
                        anchors.centerIn: parent; spacing: 6
                        Rectangle { width: 7; height: 7; radius: 4; color: "#ef6262"; anchors.verticalCenter: parent.verticalCenter }
                        Label { id: liveLabel; text: "EN VIVO"; color: "white"; font.pixelSize: 9; font.bold: true }
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true; Layout.preferredHeight: 70; radius: 12; color: window.panelColor; border.color: window.borderColor
                RowLayout {
                    anchors.fill: parent; anchors.margins: 14; spacing: 18
                    Column { spacing: 3; Label { text: "FOTOGRAMAS"; color: window.mutedText; font.pixelSize: 9; font.bold: true } Label { text: framePipeline.frameCount.toString(); color: "#e8edf5"; font.pixelSize: 14; font.bold: true } }
                    Column { spacing: 3; Label { text: "FPS REAL"; color: window.mutedText; font.pixelSize: 9; font.bold: true } Label { text: framePipeline.fpsEstimate.toFixed(1); color: "#e8edf5"; font.pixelSize: 14; font.bold: true } }
                    Column { spacing: 3; Label { text: "TAMAÑO DEL FRAME"; color: window.mutedText; font.pixelSize: 9; font.bold: true } Label { text: framePipeline.frameSize; color: "#e8edf5"; font.pixelSize: 14; font.bold: true } }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: camera.active ? "Detener cámara" : "Iniciar cámara"
                        onClicked: {
                            if (cameraPermission.status !== Qt.PermissionStatus.Granted) {
                                if (!window.permissionRequestPending) {
                                    window.permissionRequestPending = true
                                    cameraPermission.request()
                                }
                                return
                            }
                            window.cameraEnabled = !window.cameraEnabled
                            window.cameraStatus = window.cameraEnabled ? "Cámara iniciando..." : "Cámara detenida"
                        }
                    }
                }
            }
        }
        Rectangle {
            Layout.preferredWidth: 260; Layout.fillHeight: true; radius: 12; color: window.panelColor; border.color: window.borderColor
            ScrollView {
                anchors.fill: parent
                clip: true
                padding: 14
                ScrollBar.vertical.policy: ScrollBar.AsNeeded
                ColumnLayout {
                    width: parent.width
                    spacing: 12
                Label { text: "DISPOSITIVO Y CAPTURA"; color: window.mutedText; font.pixelSize: 10; font.bold: true }
                Label { text: "Cámara conectada"; color: "#f0f3f8"; font.pixelSize: 13; font.bold: true }
                ComboBox {
                    id: deviceSelector; Layout.fillWidth: true; model: mediaDevices.videoInputs; textRole: "description"
                    enabled: mediaDevices.videoInputs.length > 0
                    onActivated: window.chooseDevice(currentIndex)
                }
                Label {
                    Layout.fillWidth: true
                    text: mediaDevices.videoInputs.length === 0 ? "Conecta una webcam USB o habilita la cámara integrada." : "La cámara predeterminada se selecciona automáticamente."
                    color: window.mutedText; font.pixelSize: 10; wrapMode: Text.WordWrap
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: window.borderColor }
                Label { text: "Resolución"; color: "#f0f3f8"; font.pixelSize: 13; font.bold: true }
                ComboBox { id: resolutionSelector; Layout.fillWidth: true; model: window.availableResolutions; enabled: window.availableResolutions.length > 0; onActivated: window.refreshFrameRates() }
                Label { text: "Frecuencia de captura"; color: "#f0f3f8"; font.pixelSize: 13; font.bold: true }
                ComboBox { id: fpsSelector; Layout.fillWidth: true; model: window.availableFrameRates; enabled: window.availableFrameRates.length > 0; onActivated: window.applyCameraFormat() }
                Rectangle { Layout.fillWidth: true; height: 1; color: window.borderColor }
                Label { text: "ESTADO DEL MOTOR"; color: window.mutedText; font.pixelSize: 10; font.bold: true }
                Label { text: framePipeline.connected ? "Entrada de fotogramas conectada" : "Esperando entrada de vídeo"; color: framePipeline.connected ? "#8fd6b0" : "#e6c78c"; font.pixelSize: 11; wrapMode: Text.WordWrap }
                Label {
                    Layout.fillWidth: true
                    text: "El flujo de frames alimenta la cola limitada del motor IA; la captura continúa aunque la inferencia vaya más lenta."
                    color: window.mutedText; font.pixelSize: 10; wrapMode: Text.WordWrap
                }
                Rectangle { Layout.fillWidth: true; height: 1; color: window.borderColor }
                Label { text: "SEGMENTACIÓN IA"; color: window.mutedText; font.pixelSize: 10; font.bold: true }
                Label { text: "Motor: " + segmentationService.backend; color: "#c0c8d3"; font.pixelSize: 10 }
                TextField { id: modelPathField; Layout.fillWidth: true; placeholderText: "Ruta local del modelo .onnx"; selectByMouse: true; font.pixelSize: 10 }
                Button { Layout.fillWidth: true; text: "Cargar modelo ONNX"; onClicked: segmentationService.loadModel(modelPathField.text) }
                Button {
                    Layout.fillWidth: true
                    text: segmentationService.enabled ? "Detener segmentación" : "Activar segmentación"
                    enabled: segmentationService.status.indexOf("Modelo listo") === 0 || segmentationService.enabled
                    onClicked: segmentationService.setEnabled(!segmentationService.enabled)
                }
                Label {
                    Layout.fillWidth: true; text: segmentationService.status
                    color: segmentationService.status.indexOf("Error") >= 0 || segmentationService.status.indexOf("No se pudo") >= 0 ? "#ef9a9a" : "#9fc4ff"
                    font.pixelSize: 10; wrapMode: Text.WordWrap
                }
                Label { text: "Máscaras: " + segmentationService.processedFrames + " · descartados: " + segmentationService.droppedFrames; color: window.mutedText; font.pixelSize: 9 }
                Label { text: "Umbral de máscara"; color: "#f0f3f8"; font.pixelSize: 11 }
                Slider { Layout.fillWidth: true; from: 0.1; to: 0.9; value: 0.5; onMoved: segmentationService.setThreshold(value) }
                Rectangle { Layout.fillWidth: true; height: 1; color: window.borderColor }
                Label { text: "COMPOSITOR DE FONDO"; color: window.mutedText; font.pixelSize: 10; font.bold: true }
                ComboBox {
                    id: backgroundModeSelector
                    Layout.fillWidth: true
                    model: ["Transparente", "Imagen", "Vídeo", "Desenfoque"]
                    onActivated: {
                        const modes = ["transparent", "image", "video", "blur"]
                        compositorService.setMode(modes[currentIndex])
                        compositorService.clearComposite()
                    }
                }
                Button {
                    Layout.fillWidth: true
                    text: "Elegir imagen de fondo"
                    enabled: backgroundModeSelector.currentIndex === 1
                    onClicked: backgroundImageDialog.open()
                }
                Button {
                    Layout.fillWidth: true
                    text: backgroundPlayer.playbackState === MediaPlayer.PlayingState ? "Cambiar vídeo de fondo" : "Elegir vídeo de fondo"
                    enabled: backgroundModeSelector.currentIndex === 2
                    onClicked: backgroundVideoDialog.open()
                }
                Label { text: "Suavizado de borde"; color: "#f0f3f8"; font.pixelSize: 11 }
                Slider { Layout.fillWidth: true; from: 0; to: 12; value: 2; onMoved: compositorService.setEdgeRadius(Math.round(value)) }
                Label { text: "Feather"; color: "#f0f3f8"; font.pixelSize: 11 }
                Slider { Layout.fillWidth: true; from: 0; to: 0.5; value: 0.12; onMoved: compositorService.setFeather(value) }
                Label { text: "Desenfoque"; color: "#f0f3f8"; font.pixelSize: 11 }
                Slider { Layout.fillWidth: true; from: 0; to: 32; value: 14; onMoved: compositorService.setBlurRadius(Math.round(value)) }
                Label { Layout.fillWidth: true; text: compositorService.status; color: "#9fc4ff"; font.pixelSize: 9; wrapMode: Text.WordWrap }
                Item { Layout.fillHeight: true }
                Button { Layout.fillWidth: true; text: "Volver a detectar cámaras"; onClicked: window.refreshCameras() }
                }
            }
        }
    }
    Connections {
        target: framePipeline
        function onStatsChanged() {
            if (framePipeline.frameCount > 0)
                window.cameraStatus = "Capturando vídeo"
        }
    }

    Connections {
        target: compositorService
        function onCompositeReady(image) { compositePreview.setImage(image) }
    }

    Component.onCompleted: {
        refreshCameras()
        framePipeline.attachVideoSink(videoOutput.videoSink)
        compositorService.attachBackgroundVideoSink(backgroundVideoOutput.videoSink)
    }
}
