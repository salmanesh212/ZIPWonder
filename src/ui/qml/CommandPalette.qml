// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Palette de commandes (Ctrl K) : actions disponibles et, si une archive est ouverte, fichiers
// qu'elle contient. Flèches pour choisir, Entrée pour lancer, Échap pour fermer.
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts
import ZipWonder.Ui

Popup {
    id: cmd
    required property var actions      // [{id, label, hint, icon, enabled}]
    required property ArchiveDocument doc
    signal run(string id)
    signal reveal(int key)

    parent: Overlay.overlay
    x: Math.round((parent.width - width) / 2)
    y: 72
    width: Math.min(620, parent.width - 48)
    height: Math.min(implicitHeight, parent.height - 120)
    modal: true
    focus: true
    padding: 0
    Overlay.modal: Rectangle { color: Theme.scrim }

    property var items: []
    property int current: 0

    function refresh() {
        const q = input.text.trim().toLowerCase()
        const out = []
        for (const a of actions)
            if (a.enabled !== false && (q === "" || a.label.toLowerCase().indexOf(q) >= 0))
                out.push({ kind: "action", id: a.id, label: a.label, hint: a.hint || "", icon: a.icon || "dot" })
        if (q !== "" && doc.state === "ready")
            for (const f of doc.search(q, 8))
                out.push({ kind: "file", key: f.key, label: f.name, hint: f.folder, icon: f.isDir ? "folder" : "file" })
        items = out
        current = 0
    }
    function activate(i) {
        const it = items[i]
        if (!it)
            return
        close()
        if (it.kind === "action")
            run(it.id)
        else
            reveal(it.key)
    }

    enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.base; easing.type: Theme.easeOut } }
    exit: Transition { NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast } }
    onOpened: { input.text = ""; refresh(); input.forceActiveFocus() }

    background: Item {
        RectangularShadow {
            anchors.fill: card
            radius: card.radius
            offset.y: 16
            blur: 48
            spread: -4
            color: Theme.dark ? Qt.rgba(0, 0, 0, 0.55) : Qt.alpha(Theme.ink, 0.18)
        }
        Rectangle { id: card; anchors.fill: parent; radius: Theme.rXl; color: Theme.surface; border.width: 1; border.color: Theme.line }
    }

    contentItem: ColumnLayout {
        spacing: 0
        Accessible.role: Accessible.Dialog
        Accessible.name: qsTr("Palette de commandes")
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            Layout.leftMargin: 18
            Layout.rightMargin: 14
            spacing: 12
            Icon { name: "search"; size: 18; color: Theme.muted }
            TextField {
                id: input
                objectName: "paletteInput"
                Layout.fillWidth: true
                placeholderText: cmd.doc.state === "ready" ? qsTr("Rechercher une action ou un fichier de %1…").arg(cmd.doc.fileName)
                                                               : qsTr("Rechercher une action…")
                placeholderTextColor: Theme.muted
                font.family: Theme.sans
                font.pixelSize: Theme.title3
                color: Theme.ink
                background: null
                selectionColor: Theme.accentTint
                selectedTextColor: Theme.ink
                Accessible.name: qsTr("Rechercher")
                onTextChanged: cmd.refresh()
                Keys.onDownPressed: cmd.current = Math.min(cmd.items.length - 1, cmd.current + 1)
                Keys.onUpPressed: cmd.current = Math.max(0, cmd.current - 1)
                Keys.onReturnPressed: cmd.activate(cmd.current)
                Keys.onEnterPressed: cmd.activate(cmd.current)
            }
            KeyHint { keys: qsTr("Échap") }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.line }
        ListView {
            id: results
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(contentHeight, 360)
            Layout.margins: 6
            clip: true
            model: cmd.items
            currentIndex: cmd.current
            boundsBehavior: Flickable.StopAtBounds
            Accessible.role: Accessible.List
            section.property: "kind"
            delegate: ItemDelegate {
                id: entry
                required property var modelData
                required property int index
                readonly property bool active: index === cmd.current
                width: results.width
                height: 40
                hoverEnabled: true
                Accessible.name: modelData.label
                Accessible.selected: active
                onClicked: cmd.activate(index)
                onHoveredChanged: if (hovered) cmd.current = index
                background: Rectangle { radius: Theme.rMd; color: entry.active ? Theme.sunken : "transparent" }
                contentItem: RowLayout {
                    spacing: 12
                    Icon { name: entry.modelData.icon; size: 18; color: entry.active ? Theme.ink : Theme.ink2; Layout.leftMargin: 6 }
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        Layout.fillWidth: true
                        text: entry.modelData.kind === "file" ? Fmt.isolate(entry.modelData.label) : entry.modelData.label
                        font.family: Theme.sans
                        font.pixelSize: Theme.body
                        color: Theme.ink
                        elide: Text.ElideMiddle
                    }
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        visible: entry.modelData.kind === "file" && entry.modelData.hint !== ""
                        text: Fmt.isolate(entry.modelData.hint)
                        font.family: Theme.sans
                        font.pixelSize: Theme.caption
                        color: Theme.muted
                        elide: Text.ElideLeft
                        Layout.maximumWidth: 200
                    }
                    KeyHint { visible: entry.modelData.kind === "action" && entry.modelData.hint !== ""; keys: entry.modelData.hint; Layout.rightMargin: 4 }
                }
            }
        }
        Label {
            visible: cmd.items.length === 0
            Layout.fillWidth: true
            Layout.margins: 20
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Aucun résultat pour « %1 »").arg(input.text)
            font.family: Theme.sans
            font.pixelSize: Theme.small
            color: Theme.muted
        }
    }
}
