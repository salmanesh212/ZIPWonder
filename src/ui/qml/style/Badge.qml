// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Pastille : « Sûre » (accent), « À vérifier » (ambre), neutre. Le texte porte le sens.
import QtQuick
import QtQuick.Controls.Basic

Rectangle {
    id: root
    property string text: ""
    property string tone: "neutral"  // safe, warn, neutral, danger
    implicitWidth: label.implicitWidth + 16
    implicitHeight: Math.max(20, label.implicitHeight + 4)
    radius: height / 2
    color: tone === "safe" ? Theme.accentTint : tone === "warn" ? Theme.warnTint
         : tone === "danger" ? Theme.dangerTint : Theme.sunken
    border.width: tone === "warn" ? 1 : 0
    border.color: Theme.warnLine
    Accessible.role: Accessible.StaticText
    Accessible.name: text
    Label {
        horizontalAlignment: Text.AlignLeft
        id: label
        anchors.centerIn: parent
        text: root.text
        font.family: Theme.sans
        font.pixelSize: Theme.caption
        font.weight: Font.DemiBold
        color: root.tone === "safe" ? Theme.accentInk : root.tone === "warn" ? Theme.warnInk
             : root.tone === "danger" ? Theme.danger : Theme.ink2
    }
}
