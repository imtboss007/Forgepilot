import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import ForgePilot.App

ApplicationWindow {
    id: window
    visible: true
    width: 1480
    height: 940
    minimumWidth: 360
    minimumHeight: 620
    title: "ForgePilot — Manufacturing Workspace"
    color: "#0a1118"

    property bool compact: width < 1180
    property bool narrow: width < 820
    property string currentSection: "Workspace"

    StepImportController { id: stepImport }

    FileDialog {
        id: stepFileDialog
        title: "Import a STEP model"
        fileMode: FileDialog.OpenFile
        nameFilters: ["STEP models (*.step *.stp)", "All files (*)"]
        onAccepted: stepImport.importStep(selectedFile)
    }

    component MetricCard: Rectangle {
        required property string label
        required property string value
        required property string detail
        required property color accent

        Layout.fillWidth: true
        Layout.preferredHeight: 88
        radius: 12
        color: "#111b26"
        border.color: "#263544"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 13
            spacing: 4
            Text {
                text: label
                color: "#8ea2b5"
                font.pixelSize: 9
                font.weight: Font.DemiBold
                font.letterSpacing: 1.1
            }
            Text {
                text: value
                color: accent
                font.pixelSize: 19
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Text {
                text: detail
                color: "#71869a"
                font.pixelSize: 9
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }
    }

    component WorkspaceViewport: Rectangle {
        property bool small: false

        Layout.fillWidth: true
        Layout.fillHeight: !small
        Layout.preferredHeight: small ? 320 : -1
        Layout.minimumHeight: small ? 280 : 350
        radius: 14
        color: "#0d1721"
        border.color: "#263746"
        clip: true

        Canvas {
            anchors.fill: parent
            opacity: 0.46
            onPaint: {
                const ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                ctx.strokeStyle = "#1d2c39"
                ctx.lineWidth = 1
                const step = 32
                for (let x = 0; x < width; x += step) {
                    ctx.beginPath()
                    ctx.moveTo(x, 0)
                    ctx.lineTo(x, height)
                    ctx.stroke()
                }
                for (let y = 0; y < height; y += step) {
                    ctx.beginPath()
                    ctx.moveTo(0, y)
                    ctx.lineTo(width, y)
                    ctx.stroke()
                }
                ctx.strokeStyle = "#2e4a57"
                ctx.beginPath()
                ctx.moveTo(width / 2, 0)
                ctx.lineTo(width / 2, height)
                ctx.moveTo(0, height / 2)
                ctx.lineTo(width, height / 2)
                ctx.stroke()
            }
            Component.onCompleted: requestPaint()
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 10

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: "MODEL VIEWPORT"
                    color: "#91a6b8"
                    font.pixelSize: 9
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1.2
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    radius: 5
                    color: "#152b31"
                    border.color: "#28535a"
                    implicitWidth: 86
                    implicitHeight: 23
                    Text {
                        anchors.centerIn: parent
                        text: "STEP / XCAF"
                        color: "#63cfc5"
                        font.pixelSize: 9
                        font.weight: Font.DemiBold
                    }
                }
            }

            Item { Layout.fillHeight: true }

            ColumnLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 8
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    width: 52
                    height: 52
                    radius: 14
                    color: "#172a36"
                    border.color: "#31505d"
                    Text {
                        anchors.centerIn: parent
                        text: stepImport.loaded ? "✓" : "CAD"
                        color: "#69d0c6"
                        font.pixelSize: stepImport.loaded ? 25 : 13
                        font.weight: Font.Bold
                    }
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: stepImport.loaded ? "Geometry intake complete" : "Your model workspace"
                    color: "#e7f0f6"
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.maximumWidth: 440
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: stepImport.loaded
                          ? "STEP topology has been read. Interactive 3D B-rep rendering is the next milestone."
                          : "Import a STEP model to run the native OpenCASCADE reader and feature-recognition pipeline."
                    color: "#8da1b3"
                    font.pixelSize: 11
                }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    visible: stepImport.loaded
                    text: stepImport.fileName
                    color: "#63cfc5"
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    elide: Text.ElideMiddle
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true
                Text {
                    text: "WORLD / MM"
                    color: "#667e90"
                    font.pixelSize: 8
                    font.letterSpacing: 1
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: "3D RENDERER · NEXT MILESTONE"
                    color: "#d9a66a"
                    font.pixelSize: 8
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.7
                }
            }
        }
    }

    component InspectorPanel: Rectangle {
        Layout.preferredWidth: 286
        Layout.fillWidth: false
        Layout.fillHeight: true
        Layout.minimumHeight: 250
        radius: 14
        color: "#111b26"
        border.color: "#263544"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 17
            spacing: 12

            Text {
                text: "MODEL INSPECTOR"
                color: "#91a6b8"
                font.pixelSize: 9
                font.weight: Font.DemiBold
                font.letterSpacing: 1.1
            }
            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: "#263544"
            }
            Text {
                text: "SOURCE FILE"
                color: "#71869a"
                font.pixelSize: 9
                font.weight: Font.DemiBold
                font.letterSpacing: 0.9
            }
            Text {
                text: stepImport.fileName.length > 0 ? stepImport.fileName : "No model selected"
                color: "#e6eef4"
                font.pixelSize: 11
                wrapMode: Text.WrapAnywhere
                Layout.fillWidth: true
            }
            Text {
                text: stepImport.status
                color: stepImport.loaded ? "#66cfc4" : (stepImport.busy ? "#d9a66a" : "#91a1b0")
                font.pixelSize: 9
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Rectangle {
                Layout.fillWidth: true
                height: 1
                color: "#263544"
            }
            Text {
                text: "RECOGNITION SUMMARY"
                color: "#91a6b8"
                font.pixelSize: 9
                font.weight: Font.DemiBold
                font.letterSpacing: 1
            }
            Repeater {
                model: [
                    { name: "Topology faces", value: stepImport.faceCount },
                    { name: "Hole segments", value: stepImport.holeCount },
                    { name: "Slots", value: stepImport.slotCount },
                    { name: "Pockets", value: stepImport.pocketCount },
                    { name: "Outer profiles", value: stepImport.outerProfileCount }
                ]
                delegate: RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: modelData.name
                        color: "#8ea2b5"
                        font.pixelSize: 10
                        Layout.fillWidth: true
                    }
                    Text {
                        text: String(modelData.value)
                        color: "#eaf2f7"
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                    }
                }
            }
            Item { Layout.fillHeight: true }
            Rectangle {
                Layout.fillWidth: true
                radius: 8
                color: "#18252f"
                border.color: "#2b3b49"
                implicitHeight: 44
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 9
                    Text {
                        text: "NC OUTPUT"
                        color: "#9babb8"
                        font.pixelSize: 9
                        font.weight: Font.DemiBold
                        Layout.fillWidth: true
                    }
                    Text {
                        text: "DISABLED"
                        color: "#e1ae72"
                        font.pixelSize: 8
                        font.weight: Font.Bold
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#0a1118"

        RowLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: window.compact ? 76 : 228
                visible: !window.narrow
                color: "#0e1721"
                border.color: "#1f2d39"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 13

                    ColumnLayout {
                        spacing: 3
                        Text {
                            text: "FORGE"
                            color: "#eaf2f7"
                            font.pixelSize: 17
                            font.weight: Font.Bold
                            font.letterSpacing: 1.2
                        }
                        Text {
                            text: "PILOT  /  CAM"
                            color: "#62cfc4"
                            font.pixelSize: 9
                            font.weight: Font.DemiBold
                            font.letterSpacing: 1
                        }
                        Text {
                            visible: !window.compact
                            text: "VMC ENGINEERING SYSTEM"
                            color: "#71869a"
                            font.pixelSize: 8
                            font.letterSpacing: 0.6
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: "#253441"
                    }

                    Text {
                        visible: !window.compact
                        text: "WORKBENCH"
                        color: "#61788b"
                        font.pixelSize: 9
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1.1
                    }

                    Repeater {
                        model: [
                            { label: "Workspace", short: "WS", state: "LIVE" },
                            { label: "CAD & Features", short: "CAD", state: "LIVE" },
                            { label: "Machine Setup", short: "MC", state: "NEXT" },
                            { label: "Tooling", short: "TL", state: "NEXT" },
                            { label: "Operations", short: "OP", state: "NEXT" },
                            { label: "Verification", short: "VF", state: "NEXT" },
                            { label: "Reports", short: "RP", state: "NEXT" }
                        ]
                        delegate: Rectangle {
                            Layout.fillWidth: true
                            height: 42
                            radius: 8
                            color: window.currentSection === modelData.label ? "#1b303b" : "transparent"
                            border.color: window.currentSection === modelData.label ? "#315763" : "transparent"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 9
                                spacing: 8
                                Text {
                                    text: window.compact ? modelData.short : modelData.label
                                    color: window.currentSection === modelData.label ? "#e6f3f4" : "#91a4b4"
                                    font.pixelSize: window.compact ? 10 : 11
                                    font.weight: window.currentSection === modelData.label ? Font.DemiBold : Font.Medium
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                                Text {
                                    visible: !window.compact
                                    text: modelData.state
                                    color: modelData.state === "LIVE" ? "#5fc8bd" : "#71869a"
                                    font.pixelSize: 8
                                    font.weight: Font.Bold
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                onClicked: window.currentSection = modelData.label
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }

                    Rectangle {
                        Layout.fillWidth: true
                        radius: 9
                        color: "#14222c"
                        border.color: "#263744"
                        implicitHeight: window.compact ? 48 : 70
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 9
                            spacing: 3
                            Text {
                                text: "LOCAL MODE"
                                color: "#72cfc5"
                                font.pixelSize: 9
                                font.weight: Font.Bold
                            }
                            Text {
                                visible: !window.compact
                                text: "No account or cloud service required."
                                color: "#8094a6"
                                font.pixelSize: 9
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    height: 64
                    color: "#0e1721"
                    border.color: "#1f2d39"
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 20
                        anchors.rightMargin: 20
                        ColumnLayout {
                            spacing: 2
                            Text {
                                text: "MANUFACTURING WORKSPACE"
                                color: "#e9f1f6"
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                font.letterSpacing: 0.6
                            }
                            Text {
                                text: "LOCAL ENGINEERING SESSION  /  DEVELOPMENT BUILD"
                                color: "#71869a"
                                font.pixelSize: 8
                                font.letterSpacing: 0.5
                            }
                        }
                        Item { Layout.fillWidth: true }
                        Rectangle {
                            radius: 7
                            color: "#17252f"
                            border.color: "#31424f"
                            implicitWidth: 148
                            implicitHeight: 29
                            Text {
                                anchors.centerIn: parent
                                text: stepImport.busy ? "ENGINE RUNNING" : "3-AXIS VMC · NOT SET"
                                color: stepImport.busy ? "#e2b16f" : "#91a5b5"
                                font.pixelSize: 8
                                font.weight: Font.DemiBold
                            }
                        }
                    }
                }

                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                    ColumnLayout {
                        x: 20
                        y: 18
                        width: parent.width - 40
                        spacing: 14

                        RowLayout {
                            Layout.fillWidth: true
                            ColumnLayout {
                                spacing: 4
                                Text {
                                    text: window.currentSection
                                    color: "#edf4f8"
                                    font.pixelSize: 22
                                    font.weight: Font.DemiBold
                                }
                                Text {
                                    text: window.currentSection === "Workspace"
                                          ? "Prepare a part, establish the machining context and review every engineering decision."
                                          : (window.currentSection === "CAD & Features"
                                             ? "STEP intake and native feature-recognition evidence."
                                             : "This workbench is staged but not connected to the engineering engine yet.")
                                    color: "#91a4b4"
                                    font.pixelSize: 10
                                    wrapMode: Text.WordWrap
                                }
                            }
                            Item { Layout.fillWidth: true }
                            Button {
                                text: stepImport.busy ? "ANALYZING…" : "IMPORT STEP"
                                enabled: !stepImport.busy
                                onClicked: stepFileDialog.open()
                                contentItem: Text {
                                    text: parent.text
                                    color: "#071b1e"
                                    font.pixelSize: 9
                                    font.weight: Font.Bold
                                    font.letterSpacing: 0.6
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 8
                                    color: parent.enabled ? (parent.down ? "#55bcb4" : "#69d8ce") : "#40515c"
                                }
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: window.narrow ? 1 : (window.compact ? 2 : 4)
                            columnSpacing: 9
                            rowSpacing: 9

                            MetricCard {
                                label: "MODEL INTAKE"
                                value: stepImport.loaded ? "IMPORTED" : (stepImport.busy ? "RUNNING" : "WAITING")
                                detail: stepImport.loaded ? stepImport.fileName : "STEP / STP · LOCAL FILE"
                                accent: stepImport.loaded ? "#64d0c5" : "#d4a267"
                            }
                            MetricCard {
                                label: "TOPOLOGY"
                                value: stepImport.loaded ? String(stepImport.faceCount) + " FACES" : "—"
                                detail: "OpenCASCADE / XCAF"
                                accent: "#e7eff5"
                            }
                            MetricCard {
                                label: "FEATURES"
                                value: stepImport.loaded
                                       ? String(stepImport.holeCount + stepImport.slotCount + stepImport.pocketCount)
                                       : "—"
                                detail: "Holes · slots · pockets"
                                accent: "#7ec3e5"
                            }
                            MetricCard {
                                label: "NC AUTHORIZATION"
                                value: "NOT AVAILABLE"
                                detail: "No postprocessor or machine approval"
                                accent: "#e2ae72"
                            }
                        }

                        Loader {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.minimumHeight: window.narrow ? 570 : 420
                            sourceComponent: window.narrow ? compactWorkspace : desktopWorkspace
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.min(220, 72 + stepImport.findings.length * 25)
                            Layout.minimumHeight: 120
                            radius: 14
                            color: "#111b26"
                            border.color: "#263544"

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 15
                                spacing: 8
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        text: "RECOGNIZED FEATURES"
                                        color: "#91a6b8"
                                        font.pixelSize: 9
                                        font.weight: Font.DemiBold
                                        font.letterSpacing: 1.1
                                    }
                                    Item { Layout.fillWidth: true }
                                    Text {
                                        text: stepImport.findings.length > 0
                                              ? String(stepImport.findings.length) + " RECORDS"
                                              : "AWAITING CAD"
                                        color: "#6ecdc4"
                                        font.pixelSize: 8
                                        font.weight: Font.DemiBold
                                    }
                                }
                                Text {
                                    visible: stepImport.findings.length === 0
                                    text: "Recognized geometry will be listed here with its source identity."
                                    color: "#73899b"
                                    font.pixelSize: 10
                                    wrapMode: Text.WordWrap
                                }
                                ScrollView {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    visible: stepImport.findings.length > 0
                                    clip: true
                                    ColumnLayout {
                                        width: parent.width
                                        spacing: 5
                                        Repeater {
                                            model: stepImport.findings
                                            delegate: Text {
                                                required property string modelData
                                                text: "•  " + modelData
                                                color: "#c4d2dc"
                                                font.pixelSize: 9
                                                wrapMode: Text.WordWrap
                                                Layout.fillWidth: true
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            visible: stepImport.errorMessage.length > 0
                            text: stepImport.errorMessage
                            color: "#e39a8c"
                            font.pixelSize: 9
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            height: 34
                            radius: 7
                            color: "#0e1721"
                            border.color: "#1f2e3b"
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 11
                                anchors.rightMargin: 11
                                Text {
                                    text: "ENGINE: " + (stepImport.loaded ? "STEP READER CONNECTED" : "READY")
                                    color: "#68cfc5"
                                    font.pixelSize: 8
                                    font.weight: Font.DemiBold
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: "3D VIEW: PENDING     ·     NC: DISABLED"
                                    color: "#d7a86f"
                                    font.pixelSize: 8
                                    font.weight: Font.DemiBold
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Component {
        id: desktopWorkspace
        RowLayout {
            spacing: 11
            WorkspaceViewport { }
            InspectorPanel { }
        }
    }

    Component {
        id: compactWorkspace
        ColumnLayout {
            spacing: 11
            WorkspaceViewport { small: true }
            InspectorPanel {
                Layout.fillWidth: true
                Layout.preferredWidth: -1
                Layout.fillHeight: false
                Layout.preferredHeight: 270
            }
        }
    }
}
