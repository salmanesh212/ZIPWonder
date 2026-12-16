// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Raccourci clavier affiché (« Ctrl K »), en Plex Mono.
import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: root
    property string keys: ""
    property bool inverted: false
    implicitWidth: t.implicitWidth + 12
    implicitHeight: t.implicitHeight + 4
    radius: Theme.rXs
    color: inverted ? "transparent" : Theme.surface
    border.width: 1
    border.color: inverted ? Qt.rgba(1, 1, 1, 0.28) : Theme.line
    LayoutMirroring.enabled: false
    Label {
        horizontalAlignment: Text.AlignLeft
        id: t
        anchors.centerIn: parent
        text: root.keys
        font.family: Theme.mono
        font.pixelSize: Theme.caption
        color: root.inverted ? Qt.rgba(1, 1, 1, 0.78) : Theme.muted
    }
}
