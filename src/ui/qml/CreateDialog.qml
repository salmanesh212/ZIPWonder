// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Création d'une archive : contenu, nom, dossier, format et objectif. Seuls les formats et les
// objectifs réellement pris en charge sont proposés ; « Chiffré » n'apparaît pas tant que le
// chiffrement n'existe pas dans ZipWonder.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

ZwDialog {
    id: dlg
    required property CreateDraft draft
    property bool advanced: false
    signal addFiles()
    signal addFolder()
    signal chooseFolder()
    signal confirmed()

    title: qsTr("Créer une archive")
    dialogWidth: 680

    // Contenu.
    Section { text: qsTr("Contenu") }
    Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: -8
        implicitHeight: 52
        radius: Theme.rMd
        color: Theme.sunken
        border.width: 1
        border.color: Theme.line
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 8
            spacing: 12
            Icon { name: dlg.draft.contentKind === "file" ? "file" : "folder"; size: 20; color: Theme.ink2 }
            Label {
                horizontalAlignment: Text.AlignLeft
                Layout.fillWidth: true
                textFormat: Text.StyledText
                elide: Text.ElideRight
                text: "<b>" + Fmt.isolate(dlg.draft.contentTitle) + "</b>"
                      + (dlg.draft.contentKind === "folder" ? " · " + qsTr("dossier") : "")
                      + " · " + (dlg.draft.scanning ? qsTr("inventaire…")
                                                    : qsTr("%n fichier(s)", "", dlg.draft.fileCount) + " · " + Fmt.size(dlg.draft.totalSize))
                font.family: Theme.sans
                font.pixelSize: Theme.body
                color: Theme.ink2
            }
            ZwButton { text: qsTr("Ajouter des fichiers…"); size: "compact"; onClicked: dlg.addFiles() }
            ZwButton { text: qsTr("Un dossier…"); size: "compact"; onClicked: dlg.addFolder() }
        }
    }

    // Nom et dossier.
    GridLayout {
        Layout.fillWidth: true
        columns: dlg.width > 560 ? 2 : 1
        columnSpacing: 16
        rowSpacing: 16
        ZwTextField {
            id: nameField
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            label: qsTr("Nom de l'archive")
            suffix: "." + dlg.draft.extension
            text: dlg.draft.name
            error: dlg.draft.nameError
            field.onTextEdited: dlg.draft.name = field.text
            onAccepted: if (dlg.draft.ready) dlg.go()
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: 6
            Label { horizontalAlignment: Text.AlignLeft; text: qsTr("Enregistrer dans"); font.family: Theme.sans; font.pixelSize: Theme.caption; font.weight: Font.DemiBold; color: Theme.ink2 }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: Math.max(40, Theme.px(40))
                radius: Theme.rMd
                color: Theme.surface
                border.width: 1
                border.color: Theme.controlBorder
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 14
                    anchors.rightMargin: 4
                    Label {
                        horizontalAlignment: Text.AlignLeft
                        Layout.fillWidth: true
                        text: Fmt.isolate(Desktop.displayPath(dlg.draft.folder))
                        font.family: Theme.sans
                        font.pixelSize: Theme.body
                        color: Theme.ink
                        elide: Text.ElideMiddle
                    }
                    ZwButton {
                        id: changeButton
                        text: qsTr("Changer…")
                        size: "compact"
                        implicitHeight: 32
                        variant: "quiet"
                        background: Rectangle { radius: Theme.rSm; color: changeButton.hovered ? Theme.line : Theme.sunken; FocusRing { target: changeButton } }
                        onClicked: dlg.chooseFolder()
                    }
                }
            }
        }
    }

    // Format.
    Section { text: qsTr("Format") }
    Segmented {
        Layout.fillWidth: true
        Layout.topMargin: -8
        // Les étiquettes seules : la description du format choisi s'affiche dessous, en entier.
        model: Formats.creatable.map(f => ({ key: f.key, label: f.label }))
        current: dlg.draft.formatKey
        onPicked: (key) => dlg.draft.formatKey = key
    }
    Label {
        horizontalAlignment: Text.AlignLeft
        Layout.fillWidth: true
        Layout.topMargin: -6
        text: (Formats.creatable.find(f => f.key === dlg.draft.formatKey) || {}).description || ""
        visible: text !== ""
        font.family: Theme.sans
        font.pixelSize: Theme.caption
        color: Theme.ink2
        wrapMode: Text.Wrap
    }

    // Objectif : seulement pour les formats qui compressent.
    Section { text: qsTr("Objectif"); visible: dlg.draft.compresses }
    GridLayout {
        visible: dlg.draft.compresses
        Layout.fillWidth: true
        Layout.topMargin: -8
        columns: dlg.width > 560 ? 3 : 1
        columnSpacing: 10
        rowSpacing: 10
        OptionCard {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            title: qsTr("Plus petit")
            description: qsTr("Prend plus de temps")
            checked: dlg.draft.objective === "smallest"
            onClicked: dlg.draft.objective = "smallest"
        }
        OptionCard {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            title: qsTr("Plus rapide")
            description: qsTr("Archive un peu plus lourde")
            checked: dlg.draft.objective === "fastest"
            onClicked: dlg.draft.objective = "fastest"
        }
        OptionCard {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            title: qsTr("Partager")
            description: qsTr("ZIP, s'ouvre partout")
            checked: dlg.draft.objective === "share"
            onClicked: dlg.draft.objective = "share"
        }
    }
    Label {
        horizontalAlignment: Text.AlignLeft
        visible: dlg.draft.compresses
        Layout.topMargin: -6
        Layout.fillWidth: true
        text: qsTr("Le chiffrement par mot de passe n'est pas encore disponible : il sera proposé quand ZipWonder saura le faire de façon vérifiée.")
        font.family: Theme.sans
        font.pixelSize: Theme.caption
        color: Theme.ink2
        wrapMode: Text.Wrap
    }
    Label {
        horizontalAlignment: Text.AlignLeft
        visible: !dlg.draft.compresses
        Layout.topMargin: -6
        Layout.fillWidth: true
        text: qsTr("TAR regroupe les fichiers sans les compresser : l'archive fait à peu près la taille du contenu.")
        font.family: Theme.sans
        font.pixelSize: Theme.small
        color: Theme.ink2
        wrapMode: Text.Wrap
    }

    footerStart: [
        Label {
            horizontalAlignment: Text.AlignLeft
            Layout.fillWidth: true
            textFormat: Text.StyledText
            text: dlg.draft.outputPath !== ""
                  ? Fmt.isolate(Desktop.displayPath(dlg.draft.folder)) + (Language.rtl ? "" : "\\") + "<b>" + Fmt.isolate(dlg.draft.name.trim() + "." + dlg.draft.extension) + "</b>"
                  : ""
            font.family: Theme.sans
            font.pixelSize: Theme.caption
            color: Theme.ink2
            elide: Text.ElideMiddle
        }
    ]
    footerItems: [
        ZwButton { text: qsTr("Annuler"); onClicked: dlg.close() },
        ZwButton {
            id: go
            text: qsTr("Compresser")
            variant: "primary"
            enabled: dlg.draft.ready
            onClicked: dlg.go()
        }
    ]
    function go() {
        close()
        confirmed()
    }
    onOpened: nameField.field.forceActiveFocus()

    component Section: Label {
        horizontalAlignment: Text.AlignLeft
        font.family: Theme.sans
        font.pixelSize: Theme.caption
        font.weight: Font.DemiBold
        color: Theme.ink2
    }
}
