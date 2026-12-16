// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Dialogue Signal : surface blanche, rayon 14, ombre douce, pied de dialogue sur fond creusé.
// Échap ferme le dialogue (sauf si closable vaut false), le focus reste piégé à l'intérieur.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

Popup {
    id: dlg
    default property alias content: body.data
    property alias footerItems: footerRow.data
    property alias footerStart: footerStartHolder.data
    property string eyebrow: ""
    property string title: ""
    property string iconName: ""
    property string iconTone: "neutral"  // neutral, warn, ok, danger
    property bool closable: true
    property bool showFooter: true
    property int dialogWidth: 520
    property bool topStripe: false       // liseré ambre « attention » en haut (fermeture éclair ouverte)
    property int bodySpacing: Theme.s4

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(dialogWidth, (parent ? parent.width : dialogWidth) - 48)
    height: Math.min(implicitHeight, (parent ? parent.height : implicitHeight) - 48)
    modal: true
    focus: true
    padding: 0
    closePolicy: closable ? Popup.CloseOnEscape : Popup.NoAutoClose

    Overlay.modal: Rectangle {
        color: Theme.scrim
        Behavior on opacity { NumberAnimation { duration: Theme.base } }
    }

    enter: Transition {
        ParallelAnimation {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.base; easing.type: Theme.easeOut }
            NumberAnimation { property: "scale"; from: Theme.reducedMotion ? 1 : 0.97; to: 1; duration: Theme.base; easing.type: Theme.easeOut }
        }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast }
    }

    background: Item {
        RectangularShadow {
            anchors.fill: card
            radius: card.radius
            offset.y: 16
            blur: 48
            spread: -4
            color: Theme.dark ? Qt.rgba(0, 0, 0, 0.55) : Qt.alpha(Theme.ink, 0.16)
        }
        Rectangle {
            id: card
            anchors.fill: parent
            radius: Theme.rXl
            color: Theme.surface
            border.width: Theme.dark ? 1 : 0
            border.color: Theme.line
        }
    }

    contentItem: ColumnLayout {
        spacing: 0
        clip: true
        Accessible.role: Accessible.Dialog
        Accessible.name: dlg.title

        // Liseré « dents ouvertes » : signale une alerte sans bande latérale.
        Rectangle {
            visible: dlg.topStripe
            Layout.fillWidth: true
            Layout.preferredHeight: 6
            topLeftRadius: Theme.rXl
            topRightRadius: Theme.rXl
            color: "transparent"
            clip: true
            Row {
                anchors.fill: parent
                anchors.leftMargin: 2
                spacing: 4
                Repeater {
                    model: Math.max(0, Math.ceil(dlg.width / 8))
                    Rectangle { width: 4; height: 6; color: Theme.warnIcon }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.s6
            Layout.rightMargin: Theme.s4
            Layout.topMargin: Theme.s6
            spacing: Theme.s4
            visible: dlg.title !== "" || dlg.eyebrow !== ""
            Rectangle {
                visible: dlg.iconName !== ""
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                Layout.alignment: Qt.AlignTop
                radius: Theme.rMd
                color: dlg.iconTone === "warn" ? Theme.warnTint : dlg.iconTone === "ok" ? Theme.accent
                     : dlg.iconTone === "danger" ? Theme.dangerTint : Theme.sunken
                Icon {
                    anchors.centerIn: parent
                    name: dlg.iconName
                    size: 20
                    color: dlg.iconTone === "warn" ? Theme.warnIcon : dlg.iconTone === "ok" ? Theme.textOnAccent
                         : dlg.iconTone === "danger" ? Theme.danger : Theme.ink2
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Label {
                    horizontalAlignment: Text.AlignLeft
                    visible: dlg.eyebrow !== ""
                    text: dlg.eyebrow
                    font.family: Theme.sans
                    font.pixelSize: Theme.caption
                    color: Theme.muted
                }
                Label {
                    horizontalAlignment: Text.AlignLeft
                    text: dlg.title
                    font.family: Theme.sans
                    font.pixelSize: Theme.title2
                    font.weight: Font.DemiBold
                    color: Theme.ink
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                    Accessible.role: Accessible.Heading
                }
            }
            IconButton {
                visible: dlg.closable
                iconName: "close"
                label: qsTr("Fermer")
                Layout.alignment: Qt.AlignTop
                onClicked: dlg.close()
            }
        }

        Flickable {
            id: scroller
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredHeight: body.implicitHeight + Theme.s5 * 2
            contentHeight: body.implicitHeight + Theme.s5 * 2
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            interactive: contentHeight > height
            ScrollBar.vertical: ScrollBar { policy: scroller.interactive ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff }
            ColumnLayout {
                id: body
                x: Theme.s6
                y: Theme.s5
                width: scroller.width - Theme.s6 * 2
                spacing: dlg.bodySpacing
            }
        }

        Rectangle {
            visible: dlg.showFooter
            Layout.fillWidth: true
            Layout.preferredHeight: Math.max(footerRow.implicitHeight, footerStartHolder.implicitHeight) + Theme.s4 * 2
            color: Theme.sunken
            bottomLeftRadius: Theme.rXl
            bottomRightRadius: Theme.rXl
            Rectangle { width: parent.width; height: 1; color: Theme.line }
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.s6
                anchors.rightMargin: Theme.s6
                spacing: Theme.s3
                RowLayout {
                    id: footerStartHolder
                    Layout.fillWidth: true
                    Layout.horizontalStretchFactor: 1000
                    spacing: Theme.s3
                }
                // Pousse les boutons à droite quand le début du pied ne s'étire pas.
                Item { Layout.fillWidth: true; Layout.horizontalStretchFactor: 1 }
                RowLayout {
                    id: footerRow
                    spacing: Theme.s2
                }
            }
        }
    }
}
