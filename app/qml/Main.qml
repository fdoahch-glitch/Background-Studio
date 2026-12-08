import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1440
    height: 900
    minimumWidth: 980
    minimumHeight: 640
    visible: true
    title: "AI Background Studio"
    color: "#101318"

    property color panelColor: "#191e26"
    property color borderColor: "#2b333f"
    property color mutedText: "#929dac"

    header: ToolBar {
        background: Rectangle {
            color: "#171c23"
            border.color: window.borderColor
        }
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 22
            anchors.rightMargin: 22
            spacing: 12
            Rectangle {
                width: 30; height: 30; radius: 9; color: "#263b5c"
                Text { anchors.centerIn: parent; text: "AI"; color: "#dce9ff"; font.bold: true }
            }
            Label {
                text: "BACKGROUND STUDIO"
                color: "#f2f5fa"; font.pixelSize: 14; font.bold: true; font.letterSpacing: 1.1
            }
            Label { text: "0.1.0 · PREVIEW"; color: window.mutedText; font.pixelSize: 11 }
            Item { Layout.fillWidth: true }
            Label { text: "LOCAL PROCESSING"; color: "#8fd6b0"; font.pixelSize: 10; font.bold: true }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 16

        Rectangle {
            Layout.preferredWidth: 220
            Layout.fillHeight: true
            radius: 12
            color: window.panelColor
            border.color: window.borderColor

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 8
                Label {
                    text: "STUDIO"; color: window.mutedText
                    font.pixelSize: 10; font.bold: true; Layout.bottomMargin: 8
                }
                Repeater {
                    model: [["⌂", "Inicio"], ["◉", "Cámara"], ["▧", "Fondos"],
                            ["✧", "Efectos"], ["◎", "Inteligencia artificial"], ["▣", "Salida y OBS"]]
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        height: 42
                        radius: 8
                        color: index === 0 ? "#26364d" : "transparent"
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            spacing: 11
                            Label {
                                text: modelData[0]
                                color: index === 0 ? "#a9cbff" : window.mutedText
                                font.pixelSize: 17
                            }
                            Label {
                                text: modelData[1]
                                color: index === 0 ? "#f1f6ff" : "#c0c8d3"
                                font.pixelSize: 12
                            }
                            Item { Layout.fillWidth: true }
                        }
                    }
                }
                Item { Layout.fillHeight: true }
                Rectangle {
                    Layout.fillWidth: true
                    radius: 8
                    color: "#202833"
                    border.color: window.borderColor
                    implicitHeight: 76
                    Column {
                        anchors.fill: parent; anchors.margins: 10; spacing: 5
                        Label { text: "MOTOR DE CAPTURA"; color: window.mutedText; font.pixelSize: 9; font.bold: true }
                        Label { text: "Pendiente de implementar"; color: "#e6c78c"; font.pixelSize: 11 }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 14
            RowLayout {
                Layout.fillWidth: true
                Label { text: "Estudio"; color: "#f2f5fa"; font.pixelSize: 23; font.bold: true }
                Item { Layout.fillWidth: true }
                Label { text: "SIN CÁMARA CONECTADA"; color: "#e6c78c"; font.pixelSize: 10; font.bold: true }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 14
                color: "#0b0e12"
                border.color: window.borderColor
                Column {
                    anchors.centerIn: parent
                    spacing: 12
                    Rectangle {
                        width: 64; height: 64; radius: 18; color: "#1b2737"
                        anchors.horizontalCenter: parent.horizontalCenter
                        Text { anchors.centerIn: parent; text: "◉"; color: "#9fc4ff"; font.pixelSize: 30 }
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "Vista previa"; color: "#e8edf5"; font.pixelSize: 19; font.bold: true
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: "La captura de cámara se incorporará en la siguiente etapa."
                        color: window.mutedText; font.pixelSize: 12
                    }
                }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 76
                radius: 12
                color: window.panelColor
                border.color: window.borderColor
                RowLayout {
                    anchors.fill: parent; anchors.margins: 14
                    Label { text: "Procesamiento IA"; color: "#e8edf5"; font.pixelSize: 12; font.bold: true }
                    Label { text: "No iniciado"; color: window.mutedText; font.pixelSize: 11 }
                    Item { Layout.fillWidth: true }
                    Label { text: "CPU · GPU opcional"; color: window.mutedText; font.pixelSize: 11 }
                }
            }
        }

        Rectangle {
            Layout.preferredWidth: 250
            Layout.fillHeight: true
            radius: 12
            color: window.panelColor
            border.color: window.borderColor
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12
                Label { text: "PROPIEDADES"; color: window.mutedText; font.pixelSize: 10; font.bold: true }
                Label { text: "Fondo"; color: "#f0f3f8"; font.pixelSize: 14; font.bold: true }
                Rectangle {
                    Layout.fillWidth: true; height: 88; radius: 8
                    color: "#202833"; border.color: window.borderColor
                    Label {
                        anchors.centerIn: parent
                        text: "Sin fondo seleccionado"; color: window.mutedText; font.pixelSize: 11
                    }
                }
                Label { text: "Efectos"; color: "#f0f3f8"; font.pixelSize: 14; font.bold: true }
                Repeater {
                    model: ["Eliminar fondo", "Desenfoque", "Refinar bordes", "Conservar cabello"]
                    delegate: CheckBox {
                        required property string modelData
                        text: modelData
                        enabled: false
                        opacity: 0.65
                    }
                }
                Item { Layout.fillHeight: true }
                Label {
                    Layout.fillWidth: true
                    text: "Los controles se habilitarán cuando estén implementados los motores de captura y composición."
                    color: window.mutedText; font.pixelSize: 10; wrapMode: Text.WordWrap
                }
            }
        }
    }
}
