import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 760
    height: 680
    minimumWidth: 560
    minimumHeight: 480
    visible: true
    title: "Phone Finder"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft
    onActiveChanged: backend.setWindowActive(active)

    function statusText() {
        if (backend.state === "starting")
            return qsTr("Starting Bluetooth scan…")
        if (backend.state === "stopping")
            return qsTr("Stopping scan…")
        if (backend.state === "error")
            return qsTr("Could not start: %1").arg(backend.error)
        if (backend.scanning)
            return qsTr("Scanning nearby devices…")
        return qsTr("Ready to scan")
    }

    Shortcut { sequence: "F1"; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Ctrl+?"; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Space"; enabled: !filter.activeFocus && !help.opened; onActivated: backend.startStop() }
    Shortcut { sequence: "Ctrl+F"; onActivated: filter.forceActiveFocus() }
    Shortcut {
        sequence: "Escape"
        enabled: !help.opened
        onActivated: {
            filter.text = ""
            backend.clearSelection()
        }
    }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 14

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                Label {
                    text: "📱 Phone Finder"
                    font.pixelSize: 26
                    font.bold: true
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("Walk slowly nearby. A longer bar means a stronger Bluetooth signal.")
                    wrapMode: Text.Wrap
                    color: theme.colors.muted || theme.foreground
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Button {
                    id: scanButton
                    objectName: "scanButton"
                    enabled: !backend.busy
                    text: backend.scanning ? qsTr("Stop scanning") : qsTr("Start scanning")
                    highlighted: true
                    Material.roundedScale: theme.radius
                    onClicked: backend.startStop()
                    contentItem: Label {
                        text: scanButton.text
                        font: scanButton.font
                        color: theme.accentForeground
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
                TextField {
                    id: filter
                    objectName: "filter"
                    Layout.fillWidth: true
                    placeholderText: qsTr("Filter by name, address or manufacturer")
                    onTextChanged: backend.filter = text
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 16
                CheckBox {
                    objectName: "samsungOnlyFilter"
                    Layout.alignment: Qt.AlignTop
                    text: qsTr("Likely Samsung only")
                    checked: backend.samsungOnly
                    onToggled: backend.samsungOnly = checked
                }
                CheckBox {
                    objectName: "appleOnlyFilter"
                    Layout.alignment: Qt.AlignTop
                    text: qsTr("Likely Apple only")
                    checked: backend.appleOnly
                    onToggled: backend.appleOnly = checked
                }
                Label {
                    objectName: "status"
                    Layout.fillWidth: true
                    text: win.statusText()
                    color: backend.state === "error" ? (theme.colors.red || theme.accent) : theme.accent
                    wrapMode: Text.Wrap
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: theme.colors.lighter_background || theme.background
                border.color: theme.colors.selection || theme.background
                radius: Math.min(8, theme.radius)

                ListView {
                    id: deviceList
                    objectName: "deviceList"
                    anchors.fill: parent
                    anchors.margins: 10
                    clip: true
                    spacing: 8
                    model: backend.devices
                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        height: 76
                        radius: Math.min(8, theme.radius)
                        color: theme.background
                        border.width: backend.watchedId === modelData.id ? 2 : 0
                        border.color: theme.accent

                        MouseArea {
                            anchors.fill: parent
                            onClicked: backend.toggleWatched(modelData.id)
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.name
                                    font.bold: true
                                    elide: Text.ElideRight
                                }
                                Rectangle {
                                    objectName: modelData.id + "-samsungBadge"
                                    visible: modelData.samsung
                                    Layout.preferredWidth: samsungLabel.implicitWidth + 12
                                    Layout.preferredHeight: 22
                                    radius: Math.min(4, theme.radius)
                                    color: theme.colors.selection || theme.background
                                    Label {
                                        id: samsungLabel
                                        anchors.centerIn: parent
                                        text: qsTr("Likely Samsung")
                                        color: theme.accent
                                        font.pixelSize: 11
                                        font.bold: true
                                    }
                                }
                                Rectangle {
                                    objectName: modelData.id + "-appleBadge"
                                    visible: modelData.apple
                                    Layout.preferredWidth: appleLabel.implicitWidth + 12
                                    Layout.preferredHeight: 22
                                    radius: Math.min(4, theme.radius)
                                    color: theme.colors.selection || theme.background
                                    Label {
                                        id: appleLabel
                                        anchors.centerIn: parent
                                        text: qsTr("Likely Apple")
                                        color: theme.accent
                                        font.pixelSize: 11
                                        font.bold: true
                                    }
                                }
                                Label {
                                    text: qsTr("%1 dBm").arg(modelData.rssi)
                                    color: theme.colors.muted || theme.foreground
                                }
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 10
                                radius: 5
                                color: theme.colors.selection || theme.background
                                Rectangle {
                                    width: parent.width * modelData.strength / 100
                                    height: parent.height
                                    radius: 5
                                    gradient: Gradient {
                                        orientation: Gradient.Horizontal
                                        GradientStop { position: 0; color: "#3b82f6" }
                                        GradientStop { position: 0.5; color: "#22c55e" }
                                        GradientStop { position: 0.8; color: "#f59e0b" }
                                        GradientStop { position: 1; color: "#ef4444" }
                                    }
                                    Behavior on width { NumberAnimation { duration: 250 } }
                                }
                            }
                        }
                    }
                }

                Label {
                    objectName: "emptyState"
                    anchors.centerIn: parent
                    width: parent.width - 48
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    visible: deviceList.count === 0
                    text: backend.scanning ? qsTr("Nothing heard yet. Keep this window open and walk nearby.")
                                           : qsTr("Start a scan to see nearby Bluetooth Low Energy devices.")
                    color: theme.colors.muted || theme.foreground
                }
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("About −40: beside it · −60: same room · −80: through walls · −95: far")
                wrapMode: Text.Wrap
                color: theme.colors.muted || theme.foreground
                font.pixelSize: 12
            }
            Label {
                Layout.fillWidth: true
                text: qsTr("Only nearby Bluetooth Low Energy broadcasts are shown. No pairing, no tracking history.")
                wrapMode: Text.Wrap
                color: theme.colors.muted || theme.foreground
                font.pixelSize: 12
            }
        }
    }

    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection
            radius: theme.radius
        }
        ColumnLayout {
            spacing: 8
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true
            Repeater {
                model: [
                    { keys: "Space", action: qsTr("Start or stop scanning") },
                    { keys: "Ctrl+F", action: qsTr("Filter devices") },
                    { keys: "Esc", action: qsTr("Clear filters and pinned device") },
                    { keys: "F1", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Ctrl+Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24
                    Label {
                        Layout.preferredWidth: 72
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}
