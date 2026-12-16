// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Bandeau d'alerte : cause en gras, puis ce qui va se passer, et une action. Bordure complète.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root
    property string tone: "warn"   // warn, danger, neutral
    property string title: ""
    property string text: ""
    property string actionText: ""
    signal action()

    implicitHeight: row.implicitHeight + 24
    radius: Theme.rMd
    color: tone === "warn" ? Theme.warnTint : tone === "danger" ? Theme.dangerTint : Theme.sunken
    border.width: 1
    border.color: tone === "warn" ? Theme.warnLine : Theme.line
    Accessible.role: Accessible.AlertMessage
    Accessible.name: title + " " + text

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 12
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 12
        Icon {
            name: root.tone === "neutral" ? "info" : "warning"
            size: 20
            color: root.tone === "warn" ? Theme.warnIcon : root.tone === "danger" ? Theme.danger : Theme.ink2
            Layout.alignment: Qt.AlignTop
        }
        Label {
            horizontalAlignment: Text.AlignLeft
            Layout.fillWidth: true
            textFormat: Text.StyledText
            text: "<b>" + root.title + "</b> " + root.text
            font.family: Theme.sans
            font.pixelSize: Theme.small
            lineHeight: 1.12 * Theme.lineFactor
            color: root.tone === "warn" ? Theme.warnInk : Theme.ink
            wrapMode: Text.Wrap
        }
        ZwButton {
            visible: root.actionText !== ""
            variant: "link"
            text: root.actionText
            size: "compact"
            Layout.alignment: Qt.AlignTop
            onClicked: root.action()
        }
    }
}
