// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Choix de la destination avant extraction. Par défaut : à côté de l'archive, dans un nouveau
// dossier qui porte son nom (jamais mélangé à des fichiers existants).
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

ZwDialog {
    id: dlg
    required property ArchiveDocument doc
    property string folder: ""
    property bool makeSubfolder: true
    readonly property string subfolderName: folder !== "" ? Desktop.freeFolderName(folder, Desktop.archiveBaseName(doc.path)) : ""
    readonly property string destination: folder === "" ? "" : makeSubfolder ? folder + "/" + subfolderName : folder
    readonly property int conflicts: visible && !makeSubfolder && folder !== "" ? doc.countConflicts(folder) : 0
    signal chooseFolder()
    signal confirmed(string destination, bool createdFolder, int conflicts)

    title: qsTr("Extraire %1").arg(Fmt.isolate(doc.fileName))
    dialogWidth: 560

    function prepare() {
        folder = Desktop.parentFolder(doc.path)
        makeSubfolder = true
    }

    Label {
        horizontalAlignment: Text.AlignLeft
        text: dlg.doc.unsafeCount > 0
              ? qsTr("%n fichier(s) seront extraits. Avant d'écrire, ZipWonder vous demandera quoi faire des %1 éléments à risque.", "", dlg.doc.safeFileCount).arg(Fmt.number(dlg.doc.unsafeCount))
              : qsTr("%n fichier(s), %1 une fois extraits.", "", dlg.doc.fileCount).arg(Fmt.size(dlg.doc.totalSize))
        font.family: Theme.sans
        font.pixelSize: Theme.body
        lineHeight: 1.15 * Theme.lineFactor
        color: Theme.ink2
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 6
        Label {
            horizontalAlignment: Text.AlignLeft
            text: qsTr("Extraire dans")
            font.family: Theme.sans
            font.pixelSize: Theme.caption
            font.weight: Font.DemiBold
            color: Theme.ink2
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: Math.max(44, Theme.px(44))
            radius: Theme.rMd
            color: Theme.surface
            border.width: 1
            border.color: Theme.controlBorder
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 4
                spacing: 10
                Icon { name: "folder"; size: 18; color: Theme.ink2 }
                Label {
                    horizontalAlignment: Text.AlignLeft
                    Layout.fillWidth: true
                    text: Fmt.isolate(Desktop.displayPath(dlg.folder))
                    font.family: Theme.sans
                    font.pixelSize: Theme.body
                    color: Theme.ink
                    elide: Text.ElideMiddle
                }
                ZwButton {
                    id: changeFolder
                    text: qsTr("Changer…")
                    size: "compact"
                    variant: "quiet"
                    background: Rectangle { radius: Theme.rSm; color: changeFolder.hovered ? Theme.line : Theme.sunken; FocusRing { target: changeFolder } }
                    onClicked: dlg.chooseFolder()
                }
            }
        }
    }

    ZwCheckBox {
        id: subfolder
        Layout.fillWidth: true
        checked: dlg.makeSubfolder
        onToggled: dlg.makeSubfolder = checked
        text: qsTr("Créer un dossier « %1 »").arg(Fmt.isolate(dlg.subfolderName))
    }

    Rectangle {
        visible: dlg.conflicts > 0
        Layout.fillWidth: true
        implicitHeight: conflictText.implicitHeight + 20
        radius: Theme.rMd
        color: Theme.sunken
        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            anchors.leftMargin: 12
            spacing: 10
            Icon { name: "info"; size: 18; color: Theme.ink2; Layout.alignment: Qt.AlignTop }
            Label {
                horizontalAlignment: Text.AlignLeft
                id: conflictText
                Layout.fillWidth: true
                text: qsTr("%n fichier(s) portent déjà le même nom dans ce dossier. Pour chacun, vous choisirez : garder les deux, remplacer ou ignorer.", "", dlg.conflicts)
                font.family: Theme.sans
                font.pixelSize: Theme.small
                lineHeight: 1.15 * Theme.lineFactor
                color: Theme.ink2
                wrapMode: Text.Wrap
            }
        }
    }

    footerStart: [
        Label {
            horizontalAlignment: Text.AlignLeft
            Layout.fillWidth: true
            text: Fmt.isolate(Desktop.displayPath(dlg.destination))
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
            text: qsTr("Extraire")
            variant: "accent"
            enabled: dlg.folder !== ""
            onClicked: {
                dlg.close()
                dlg.confirmed(dlg.destination, dlg.makeSubfolder, dlg.conflicts)
            }
        }
    ]
    onOpened: go.forceActiveFocus()
}
