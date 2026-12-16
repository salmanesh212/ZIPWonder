// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Contrôle segmenté (choix du format) : segments sur fond creusé, le segment choisi est en relief.
// model : [{key, label, description}]. Flèches gauche et droite pour changer au clavier.
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Rectangle {
    id: root
    property var model: []
    property string current: ""
    signal picked(string key)
    readonly property bool hasDescriptions: model.length > 0 && model.some(m => !!m.description)

    implicitHeight: Math.max(hasDescriptions ? 60 : Theme.hLarge + 8, row.implicitHeight + 16)
    radius: Theme.rMd + 2
    color: Theme.sunken
    Accessible.role: Accessible.Grouping

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4
        Repeater {
            model: root.model
            AbstractButton {
                id: seg
                required property var modelData
                required property int index
                readonly property bool selected: modelData.key === root.current
                Layout.fillWidth: true
                Layout.preferredWidth: 1  // segments de même largeur
                Layout.fillHeight: true
                focusPolicy: Qt.StrongFocus
                hoverEnabled: true
                Accessible.role: Accessible.RadioButton
                Accessible.name: modelData.label
                Accessible.description: modelData.description || ""
                Accessible.checked: selected
                onClicked: root.picked(modelData.key)
                Keys.onRightPressed: root.step(LayoutMirroring.enabled ? -1 : 1)
                Keys.onLeftPressed: root.step(LayoutMirroring.enabled ? 1 : -1)
                HoverHandler { cursorShape: Qt.PointingHandCursor }
                background: Rectangle {
                    radius: Theme.rMd
                    color: seg.selected ? Theme.surface : seg.hovered ? Qt.alpha(Theme.surface, 0.5) : "transparent"
                    border.width: seg.selected && Theme.dark ? 1 : 0
                    border.color: Theme.line
                    Behavior on color { ColorAnimation { duration: Theme.fast } }
                    FocusRing { target: seg }
                }
                contentItem: ColumnLayout {
                    spacing: 1
                    Label {
                        Layout.fillWidth: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        text: seg.modelData.label
                        font.family: Theme.sans
                        font.pixelSize: Theme.small
                        font.weight: Font.DemiBold
                        color: seg.selected ? Theme.ink : Theme.ink2
                        elide: Text.ElideRight
                        horizontalAlignment: root.hasDescriptions ? Text.AlignLeft : Text.AlignHCenter
                    }
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        visible: root.hasDescriptions
                        Layout.fillWidth: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        text: seg.modelData.description || ""
                        font.family: Theme.sans
                        font.pixelSize: Theme.caption
                        color: seg.selected ? Theme.ink2 : Theme.muted
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    function step(delta) {
        for (let i = 0; i < model.length; ++i) {
            if (model[i].key === current) {
                const n = (i + delta + model.length) % model.length
                picked(model[n].key)
                return
            }
        }
    }
}
