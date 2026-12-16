// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Champ texte Signal : libellé au-dessus, suffixe facultatif (« .zip »), message d'erreur sous le
// champ. L'erreur est dite par le texte, jamais par la couleur seule.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: root
    property alias text: field.text
    property alias field: field
    property string label: ""
    property string suffix: ""
    property string error: ""
    property alias placeholder: field.placeholderText
    property alias readOnly: field.readOnly
    property Component trailing: null
    signal accepted()
    spacing: 6

    Label {
        horizontalAlignment: Text.AlignLeft
        visible: root.label !== ""
        text: root.label
        font.family: Theme.sans
        font.pixelSize: Theme.caption
        font.weight: Font.DemiBold
        color: Theme.ink2
    }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: Math.max(40, Theme.px(40))
        radius: Theme.rMd
        color: root.readOnly ? Theme.sunken : Theme.surface
        border.width: field.activeFocus || root.error !== "" ? 2 : 1
        border.color: root.error !== "" ? Theme.danger : field.activeFocus ? Theme.accent : Theme.controlBorder
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: root.trailing ? 4 : 14
            spacing: 6
            TextField {
                id: field
                Layout.fillWidth: true
                font.family: Theme.sans
                font.pixelSize: Theme.body
                color: Theme.ink
                placeholderTextColor: Theme.muted
                selectionColor: Theme.accentTint
                selectedTextColor: Theme.ink
                background: null
                padding: 0
                verticalAlignment: TextInput.AlignVCenter
                Accessible.name: root.label
                Accessible.description: root.error
                onAccepted: root.accepted()
            }
            Label {
                horizontalAlignment: Text.AlignLeft
                visible: root.suffix !== ""
                text: root.suffix
                font.family: Theme.sans
                font.pixelSize: Theme.body
                color: Theme.muted
            }
            Loader {
                active: root.trailing !== null
                sourceComponent: root.trailing
                Layout.alignment: Qt.AlignVCenter
            }
        }
    }
    Label {
        horizontalAlignment: Text.AlignLeft
        visible: root.error !== ""
        text: root.error
        color: Theme.danger
        font.family: Theme.sans
        font.pixelSize: Theme.caption
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
        Accessible.role: Accessible.AlertMessage
    }
}
