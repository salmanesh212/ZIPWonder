// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Conflit de nom pendant l'extraction (SPEC D7) : les deux fichiers côte à côte, faits à l'appui,
// et l'aperçu du nom que prendrait la copie. « Garder les deux » est le choix par défaut.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

ZwDialog {
    id: dlg
    required property Operation op
    readonly property var c: op.conflict
    readonly property int remaining: Math.max(0, (c.expected || 0) - (c.number || 0))
    closable: false
    dialogWidth: 580
    eyebrow: qsTr("Conflit %1 sur %2").arg(Fmt.number(c.number || 0)).arg(Fmt.number(c.expected || 0))
    title: qsTr("« %1 » existe déjà dans ce dossier").arg(Fmt.isolate(c.name || ""))

    RowLayout {
        Layout.fillWidth: true
        spacing: 12
        FileFacts {
            title: qsTr("Déjà dans le dossier")
            size: dlg.c.existingSize
            when: dlg.c.existingModified
            newer: dlg.c.existingNewer === true
            bigger: dlg.c.existingBigger === true
        }
        FileFacts {
            title: qsTr("Dans l'archive")
            size: dlg.c.incomingSize
            when: dlg.c.incomingModified
            newer: dlg.c.incomingNewer === true
            bigger: dlg.c.incomingBigger === true
        }
    }

    ZwCheckBox {
        id: all
        visible: dlg.remaining > 0
        Layout.fillWidth: true
        text: qsTr("Faire de même pour les %n autre(s) conflit(s)", "", dlg.remaining)
    }

    footerStart: [
        ZwButton {
            variant: "link"
            text: qsTr("Arrêter l'extraction")
            onClicked: dlg.op.answerConflict("cancel", false)
        }
    ]
    footerItems: [
        ZwButton { text: qsTr("Ignorer"); onClicked: dlg.answer("skip") },
        ZwButton { text: qsTr("Remplacer"); variant: "danger"; onClicked: dlg.answer("replace") },
        ZwButton { id: keep; text: qsTr("Garder les deux"); variant: "accent"; onClicked: dlg.answer("keepBoth") }
    ]

    Label {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignRight
        textFormat: Text.StyledText
        text: qsTr("Avec « Garder les deux », le fichier de l'archive deviendra %1").arg("<tt>" + Fmt.isolate(dlg.c.keepBothName || "") + "</tt>")
        font.family: Theme.sans
        font.pixelSize: Theme.caption
        color: Theme.ink2
        wrapMode: Text.Wrap
    }

    function answer(choice) {
        op.answerConflict(choice, all.visible && all.checked)
        all.checked = false
    }
    onOpened: keep.forceActiveFocus()

    component FileFacts: Rectangle {
        id: facts
        property string title
        property var size
        property var when
        property bool newer
        property bool bigger
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        implicitHeight: factsCol.implicitHeight + 28
        radius: Theme.rLg
        color: Theme.surface
        border.width: 1
        border.color: Theme.line
        ColumnLayout {
            id: factsCol
            anchors.fill: parent
            anchors.margins: 14
            spacing: 6
            Label { horizontalAlignment: Text.AlignLeft; text: facts.title; font.family: Theme.sans; font.pixelSize: Theme.caption; font.weight: Font.DemiBold; color: Theme.ink2 }
            Label { horizontalAlignment: Text.AlignLeft; text: Fmt.size(facts.size); font.family: Theme.sans; font.pixelSize: Theme.title2; font.weight: Font.DemiBold; color: Theme.ink }
            Label { horizontalAlignment: Text.AlignLeft; text: facts.when ? Fmt.dateTime(facts.when) : "—"; font.family: Theme.sans; font.pixelSize: Theme.small; color: Theme.ink2 }
            Flow {
                Layout.fillWidth: true
                spacing: 6
                Badge { visible: facts.newer; text: qsTr("Plus récent"); tone: "safe" }
                Badge { visible: facts.bigger; text: qsTr("Plus lourd"); tone: "neutral" }
            }
        }
    }
}
