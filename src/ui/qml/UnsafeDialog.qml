// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Avertissement avant toute écriture (SPEC D2) : des entrées veulent sortir du dossier choisi.
// Le bouton par défaut est « Annuler » ; les deux autres choix n'écrivent jamais hors du dossier.
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ZipWonder.Ui

ZwDialog {
    id: dlg
    required property ArchiveDocument doc
    property string destination: ""
    readonly property var entries: visible ? doc.unsafeEntries() : []
    signal decided(string policy)

    topStripe: true
    iconName: "shieldAlert"
    iconTone: "warn"
    title: qsTr("%n fichier(s) essaie(nt) de sortir du dossier choisi", "", doc.unsafeCount)
    dialogWidth: 580

    Label {
        horizontalAlignment: Text.AlignLeft
        textFormat: Text.StyledText
        text: qsTr("Ils veulent s'enregistrer en dehors de %1, par exemple pour remplacer vos fichiers ou des fichiers du système. C'est un signe typique d'archive piégée.")
              .arg("<b>" + Fmt.isolate(Desktop.displayPath(dlg.destination)) + "</b>")
        font.family: Theme.sans
        font.pixelSize: Theme.body
        lineHeight: 1.15 * Theme.lineFactor
        color: Theme.ink2
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }

    Rectangle {
        Layout.fillWidth: true
        implicitHeight: list.implicitHeight
        radius: Theme.rMd
        color: Theme.surface
        border.width: 1
        border.color: Theme.line
        clip: true
        ColumnLayout {
            id: list
            width: parent.width
            spacing: 0
            Repeater {
                model: dlg.entries.slice(0, 4)
                Item {
                    id: entry
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    implicitHeight: 36
                    Rectangle { visible: entry.index > 0; width: parent.width; height: 1; color: Theme.line }
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 12
                        Label {
                            Layout.fillWidth: true
                            text: entry.modelData.name
                            font.family: Theme.mono
                            font.pixelSize: Theme.monoSize
                            color: Theme.ink
                            elide: Text.ElideMiddle
                            LayoutMirroring.enabled: false
                            horizontalAlignment: Language.rtl ? Text.AlignRight : Text.AlignLeft
                        }
                        Label {
                            horizontalAlignment: Text.AlignLeft
                            text: entry.modelData.reason
                            font.family: Theme.sans
                            font.pixelSize: Theme.caption
                            color: Theme.ink2
                        }
                    }
                }
            }
            Label {
                horizontalAlignment: Text.AlignLeft
                visible: dlg.entries.length > 4
                Layout.margins: 10
                Layout.leftMargin: 12
                text: qsTr("et %n autre(s)", "", dlg.entries.length - 4)
                font.family: Theme.sans
                font.pixelSize: Theme.caption
                color: Theme.muted
            }
        }
    }

    OptionCard {
        id: safeOnly
        Layout.fillWidth: true
        selectable: false
        title: qsTr("Extraire seulement les fichiers sûrs")
        description: qsTr("%n fichier(s). Les fichiers à risque sont ignorés.", "", dlg.doc.safeFileCount)
        onClicked: { dlg.close(); dlg.decided("safeOnly") }
    }
    OptionCard {
        Layout.fillWidth: true
        selectable: false
        title: qsTr("Tout extraire, en gardant les fichiers à risque dans le dossier")
        description: qsTr("Ils sont renommés ; la liste vous sera montrée à la fin.")
        onClicked: { dlg.close(); dlg.decided("keepInside") }
    }

    footerStart: [
        Label {
            horizontalAlignment: Text.AlignLeft
            Layout.fillWidth: true
            text: qsTr("Quel que soit votre choix, rien n'est écrit hors du dossier choisi.")
            font.family: Theme.sans
            font.pixelSize: Theme.caption
            color: Theme.ink2
            wrapMode: Text.Wrap
        }
    ]
    footerItems: [
        ZwButton {
            id: cancel
            text: qsTr("Annuler")
            variant: "primary"
            onClicked: dlg.close()
        }
    ]
    onOpened: cancel.forceActiveFocus()
}
