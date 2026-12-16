// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Message bref en bas de la fenêtre (encre sur fond foncé). Annoncé aux lecteurs d'écran.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: toast
    property string message: ""
    property string tone: "neutral"  // neutral, warn
    function show(text, kind) {
        message = text
        tone = kind || "neutral"
        opacity = 1
        timer.restart()
    }
    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom
    anchors.bottomMargin: 24
    width: Math.min(label.implicitWidth + 56, parent.width - 48)
    height: Math.max(40, label.implicitHeight + 20)
    radius: Theme.rMd
    color: Theme.primary
    opacity: 0
    visible: opacity > 0
    z: 50
    Accessible.role: Accessible.AlertMessage
    Accessible.name: message
    Behavior on opacity { NumberAnimation { duration: Theme.base; easing.type: Theme.easeOut } }
    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 16
        spacing: 10
        Icon { name: toast.tone === "warn" ? "warning" : "info"; size: 18; color: toast.tone === "warn" ? Theme.warnLine : Theme.textOnPrimary }
        Label {
            horizontalAlignment: Text.AlignLeft
            id: label
            Layout.fillWidth: true
            text: toast.message
            color: Theme.textOnPrimary
            font.family: Theme.sans
            font.pixelSize: Theme.small
            wrapMode: Text.Wrap
        }
    }
    Timer { id: timer; interval: 4200; onTriggered: toast.opacity = 0 }
}
