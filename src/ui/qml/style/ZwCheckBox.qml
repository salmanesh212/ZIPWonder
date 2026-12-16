// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Case à cocher Signal : carré de 18 px, coche blanche sur accent.
import QtQuick
import QtQuick.Controls.Basic

CheckBox {
    id: control
    font.family: Theme.sans
    font.pixelSize: Theme.body
    spacing: 10
    padding: 2
    hoverEnabled: true
    Accessible.name: text
    indicator: Rectangle {
        implicitWidth: 18
        implicitHeight: 18
        x: control.mirrored ? control.width - width - control.leftPadding : control.leftPadding
        y: control.topPadding + (control.availableHeight - height) / 2
        radius: Theme.rXs
        color: control.checked ? Theme.accent : Theme.surface
        border.width: control.checked ? 0 : 1.5
        border.color: control.hovered ? Theme.ink2 : Theme.controlBorder
        Icon { anchors.centerIn: parent; visible: control.checked; name: "check"; size: 14; stroke: 2.5; color: Theme.textOnAccent }
        FocusRing { target: control; baseRadius: Theme.rXs; anchors.fill: parent }
    }
    contentItem: Label {
        horizontalAlignment: Text.AlignLeft
        text: control.text
        font: control.font
        color: Theme.ink
        wrapMode: Text.Wrap
        verticalAlignment: Text.AlignVCenter
        leftPadding: control.mirrored ? 0 : control.indicator.width + control.spacing
        rightPadding: control.mirrored ? control.indicator.width + control.spacing : 0
    }
}
