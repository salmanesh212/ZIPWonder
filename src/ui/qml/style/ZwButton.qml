// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Bouton Signal : primary (encre), accent (vert-bleu), secondary (bordé), quiet, link, danger.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Button {
    id: control
    property string variant: "secondary"
    property string size: "default"  // compact, default, large
    property string iconName: ""
    property bool busy: false
    property string hint: ""         // raccourci affiché à côté, par exemple « Ctrl E »

    readonly property bool _filled: variant === "primary" || variant === "accent"
    readonly property color _fg: !enabled ? Theme.muted
                               : variant === "primary" ? Theme.textOnPrimary
                               : variant === "accent" ? Theme.textOnAccent
                               : variant === "danger" ? Theme.danger
                               : variant === "link" ? Theme.accent
                               : Theme.ink

    implicitHeight: size === "large" ? Theme.hLarge : size === "compact" ? Theme.hCompact : Theme.hDefault
    implicitWidth: Math.max(variant === "link" ? 0 : 72, contentItem.implicitWidth + leftPadding + rightPadding)
    leftPadding: variant === "link" ? 0 : (size === "large" ? 20 : 16)
    rightPadding: leftPadding
    font.family: Theme.sans
    font.pixelSize: size === "compact" ? Theme.small : Theme.body
    font.weight: Font.DemiBold
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    opacity: enabled ? 1 : 0.45
    Accessible.role: Accessible.Button
    Accessible.name: text

    HoverHandler { cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor }

    contentItem: RowLayout {
        spacing: 8
        Icon {
            visible: control.iconName !== "" && !control.busy
            name: control.iconName
            size: control.size === "compact" ? 16 : 18
            color: control._fg
            Layout.alignment: Qt.AlignVCenter
        }
        Label {
            text: control.text
            font.family: control.font.family
            font.pixelSize: control.font.pixelSize
            font.weight: control.font.weight
            color: control._fg
            opacity: control.busy ? 0 : 1
            elide: Text.ElideRight
            font.underline: control.variant === "link"
            Layout.alignment: Qt.AlignVCenter
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            BusyDots {
                anchors.centerIn: parent
                visible: control.busy
                color: control._fg
            }
        }
    }

    background: Rectangle {
        radius: Theme.rMd
        visible: control.variant !== "link" && control.variant !== "quiet" || control.hovered || control.down
        color: {
            if (control.variant === "primary")
                return control.down ? Theme.muted : control.hovered ? Theme.ink2 : Theme.primary
            if (control.variant === "accent")
                return control.down ? Theme.accentPress : control.hovered ? Theme.accentHover : Theme.accent
            if (control.variant === "link")
                return "transparent"
            return control.down ? Theme.line : control.hovered ? Theme.sunken : (control.variant === "quiet" ? "transparent" : Theme.surface)
        }
        border.width: control._filled || control.variant === "quiet" || control.variant === "link" ? 0 : 1
        border.color: Theme.controlBorder
        Behavior on color { ColorAnimation { duration: Theme.fast } }
        FocusRing { target: control; baseRadius: Theme.rMd }
    }
}
