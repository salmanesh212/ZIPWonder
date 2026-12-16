// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Progression : pourcentage en grand, fermeture éclair, fichiers traités. Vitesse et temps restant
// n'apparaissent que lorsqu'ils sont fiables (Operation les laisse vides sinon).
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

ZwDialog {
    id: dlg
    required property Operation op
    signal sendToBackground()
    closable: false
    dialogWidth: 540
    readonly property bool paused: op.state === "paused"
    readonly property string heading: op.kind === "create" ? (paused ? qsTr("Compression en pause") : qsTr("Compression en cours"))
                                    : op.kind === "test" ? (paused ? qsTr("Vérification en pause") : qsTr("Vérification en cours"))
                                    : (paused ? qsTr("Extraction en pause") : qsTr("Extraction en cours"))

    RowLayout {
        Layout.fillWidth: true
        spacing: 16
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            Label { horizontalAlignment: Text.AlignLeft; text: dlg.heading; font.family: Theme.sans; font.pixelSize: Theme.caption; color: Theme.muted }
            Label {
                horizontalAlignment: Text.AlignLeft
                text: dlg.op.subject
                font.family: Theme.sans
                font.pixelSize: Theme.title2
                font.weight: Font.DemiBold
                color: Theme.ink
                elide: Text.ElideMiddle
                Layout.fillWidth: true
            }
        }
        Label {
            horizontalAlignment: Text.AlignLeft
            visible: dlg.op.fraction >= 0
            textFormat: Text.StyledText
            text: Math.floor(dlg.op.fraction * 100) + "<font size='3' color='" + Theme.ink2 + "'> %</font>"
            font.family: Theme.sans
            font.pixelSize: Theme.numericXl
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
            color: Theme.ink
            LayoutMirroring.enabled: false
            Accessible.name: Fmt.percent(dlg.op.fraction)
        }
    }

    ZipperBar {
        Layout.fillWidth: true
        Layout.topMargin: 4
        value: dlg.op.fraction
        closing: dlg.op.kind === "create"
        paused: dlg.paused
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: 4
        spacing: 16
        Fact {
            label: qsTr("Fichiers")
            value: dlg.op.entriesTotal > 0 ? qsTr("%1 sur %2").arg(Fmt.number(dlg.op.entriesDone)).arg(Fmt.number(dlg.op.entriesTotal))
                                           : Fmt.number(dlg.op.entriesDone)
        }
        Fact { label: qsTr("Vitesse"); value: dlg.op.speedText; visible: dlg.op.speedText !== "" }
        Fact { label: qsTr("Temps restant"); value: dlg.op.etaText; visible: dlg.op.etaText !== "" }
        Item { Layout.fillWidth: true }
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: 36
        radius: Theme.rMd
        color: Theme.sunken
        visible: dlg.op.currentName !== ""
        Label {
            horizontalAlignment: Text.AlignLeft
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            verticalAlignment: Text.AlignVCenter
            textFormat: Text.StyledText
            text: qsTr("En cours : %1").arg("<tt>" + Fmt.isolate(dlg.op.currentName) + "</tt>")
            font.family: Theme.sans
            font.pixelSize: Theme.caption
            color: Theme.ink2
            elide: Text.ElideMiddle
        }
    }

    footerStart: [
        ZwButton {
            variant: "link"
            text: qsTr("Continuer en arrière-plan")
            onClicked: dlg.sendToBackground()
        }
    ]
    footerItems: [
        ZwButton {
            id: pauseButton
            text: dlg.paused ? qsTr("Reprendre") : qsTr("Pause")
            iconName: dlg.paused ? "play" : "pause"
            onClicked: dlg.paused ? dlg.op.resume() : dlg.op.pause()
        },
        ZwButton {
            text: qsTr("Annuler")
            onClicked: dlg.op.cancel()
        }
    ]
    onOpened: pauseButton.forceActiveFocus()

    component Fact: ColumnLayout {
        property string label
        property string value
        spacing: 2
        Layout.preferredWidth: 150
        Label { horizontalAlignment: Text.AlignLeft; text: parent.label; font.family: Theme.sans; font.pixelSize: Theme.caption; color: Theme.ink2 }
        Label { horizontalAlignment: Text.AlignLeft; text: parent.value; font.family: Theme.sans; font.pixelSize: Theme.body; font.weight: Font.DemiBold; font.features: { "tnum": 1 }; color: Theme.ink }
    }
}
