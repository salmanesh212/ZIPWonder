// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Résultat d'une opération : ce qui s'est passé, puis « À savoir » (fichiers ignorés, renommés,
// gardés en double…) et le détail complet sur demande.
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

ZwDialog {
    id: dlg
    required property Operation op
    property bool showDetails: false
    dialogWidth: 580
    iconName: op.outcome === "success" ? "check" : op.outcome === "cancelled" ? "info" : "warning"
    iconTone: op.outcome === "success" ? "ok" : op.outcome === "cancelled" ? "neutral" : op.outcome === "partial" ? "warn" : "danger"
    title: op.resultTitle
    onClosed: showDetails = false

    Label {
        horizontalAlignment: Text.AlignLeft
        visible: dlg.op.resultSubtitle !== ""
        text: dlg.op.resultSubtitle
        font.family: Theme.sans
        font.pixelSize: Theme.body
        lineHeight: 1.15 * Theme.lineFactor
        color: Theme.ink2
        wrapMode: Text.Wrap
        Layout.fillWidth: true
        Layout.topMargin: -8
    }

    ColumnLayout {
        visible: dlg.op.notes.length > 0
        Layout.fillWidth: true
        spacing: 0
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.line }
        Label {
            horizontalAlignment: Text.AlignLeft
            text: qsTr("À savoir")
            font.family: Theme.sans
            font.pixelSize: Theme.small
            font.weight: Font.DemiBold
            color: Theme.ink
            Layout.topMargin: 14
            Layout.bottomMargin: 4
        }
        Repeater {
            model: dlg.op.notes
            Item {
                id: note
                required property var modelData
                required property int index
                Layout.fillWidth: true
                implicitHeight: noteRow.implicitHeight + 20
                Rectangle { visible: note.index > 0; width: parent.width; height: 1; color: Theme.line }
                RowLayout {
                    id: noteRow
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 12
                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        Layout.topMargin: 6
                        Layout.preferredWidth: 8
                        Layout.preferredHeight: 8
                        radius: 4
                        color: note.modelData.tone === "ok" ? Theme.accent : note.modelData.tone === "warn" ? Theme.warnIcon
                             : note.modelData.tone === "danger" ? Theme.danger : Theme.ink2
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            text: note.modelData.title
                            font.family: Theme.sans
                            font.pixelSize: Theme.small
                            font.weight: Font.Medium
                            color: Theme.ink
                            wrapMode: Text.Wrap
                            Layout.fillWidth: true
                        }
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            visible: note.modelData.detail !== ""
                            text: note.modelData.detail
                            font.family: Theme.mono
                            font.pixelSize: Theme.monoSize
                            color: Theme.ink2
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }
    }

    // Détail complet, élément par élément.
    ListView {
        visible: dlg.showDetails
        Layout.fillWidth: true
        Layout.preferredHeight: Math.min(contentHeight, 220)
        clip: true
        model: dlg.op.details
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Détail de l'opération")
        delegate: RowLayout {
            id: line
            required property var modelData
            width: ListView.view.width
            height: 28
            spacing: 12
            Label {
                horizontalAlignment: Text.AlignLeft
                Layout.fillWidth: true
                text: line.modelData.name
                font.family: Theme.mono
                font.pixelSize: Theme.monoSize
                color: Theme.ink
                elide: Text.ElideMiddle
            }
            Label {
                horizontalAlignment: Text.AlignLeft
                text: line.modelData.outcome
                font.family: Theme.sans
                font.pixelSize: Theme.caption
                color: Theme.ink2
            }
        }
    }

    footerStart: [
        ZwButton {
            visible: dlg.op.details.length > 0
            variant: "link"
            text: dlg.showDetails ? qsTr("Masquer le détail") : qsTr("Voir le détail")
            onClicked: dlg.showDetails = !dlg.showDetails
        }
    ]
    footerItems: [
        ZwButton { id: closeButton; text: qsTr("Fermer"); onClicked: dlg.close() },
        ZwButton {
            id: openButton
            visible: dlg.op.resultPath !== "" && dlg.op.outcome !== "failed" && dlg.op.outcome !== "cancelled"
                     || dlg.op.outcome === "cancelled" && dlg.op.kind === "extract" && Desktop.exists(dlg.op.resultPath)
            text: dlg.op.kind === "create" ? qsTr("Afficher l'archive") : qsTr("Ouvrir le dossier")
            variant: "accent"
            onClicked: {
                if (dlg.op.kind === "create")
                    Desktop.revealFile(dlg.op.resultPath)
                else
                    Desktop.openFolder(dlg.op.resultPath)
                dlg.close()
            }
        }
    ]
    onOpened: (openButton.visible ? openButton : closeButton).forceActiveFocus()
}
