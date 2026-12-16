// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Bouton carré à icône seule. Le libellé est toujours fourni : infobulle et lecteur d'écran.
import QtQuick
import QtQuick.Controls.Basic

ToolButton {
    id: control
    property string iconName: "settings"
    property string label: ""
    property int box: Theme.hCompact
    property color iconColor: Theme.ink2
    property bool mirrorInRtl: false
    implicitWidth: box
    implicitHeight: box
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    Accessible.name: label
    ToolTip.visible: hovered && label !== ""
    ToolTip.delay: 500
    ToolTip.text: label
    contentItem: Item {
        Icon { anchors.centerIn: parent; name: control.iconName; size: 18; color: control.iconColor; mirrorInRtl: control.mirrorInRtl }
    }
    background: Rectangle {
        radius: Theme.rMd
        color: control.down ? Theme.line : control.hovered || control.checked ? Theme.sunken : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.fast } }
        FocusRing { target: control }
    }
}
