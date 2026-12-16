// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Carte de choix (objectif de compression, politique d'extraction) : titre et une ligne d'aide.
// Choisie : fond teinté et bordure accent de 2 px ; le choix est aussi annoncé au lecteur d'écran.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

AbstractButton {
    id: card
    property string title: ""
    property string description: ""
    property bool selectable: true
    checkable: selectable
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    implicitHeight: Math.max(Theme.hLarge, col.implicitHeight + 24)
    implicitWidth: col.implicitWidth + 28
    Accessible.role: selectable ? Accessible.RadioButton : Accessible.Button
    Accessible.name: title
    Accessible.description: description
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    background: Rectangle {
        radius: Theme.rMd
        color: card.checked ? Theme.accentTint : card.down ? Theme.sunken : card.hovered ? Theme.sunken : Theme.surface
        border.width: card.checked ? 2 : 1
        border.color: card.checked ? Theme.accent : card.hovered ? Theme.lineStrong : Theme.controlBorder
        Behavior on color { ColorAnimation { duration: Theme.fast } }
        FocusRing { target: card }
    }
    contentItem: ColumnLayout {
        id: col
        spacing: 2
        Label {
            horizontalAlignment: Text.AlignLeft
            text: card.title
            font.family: Theme.sans
            font.pixelSize: Theme.body
            font.weight: Font.DemiBold
            color: Theme.ink
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
        Label {
            horizontalAlignment: Text.AlignLeft
            visible: card.description !== ""
            text: card.description
            font.family: Theme.sans
            font.pixelSize: Theme.caption
            color: Theme.ink2
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }
    }
    leftPadding: 14
    rightPadding: 14
    topPadding: 11
    bottomPadding: 11
}
